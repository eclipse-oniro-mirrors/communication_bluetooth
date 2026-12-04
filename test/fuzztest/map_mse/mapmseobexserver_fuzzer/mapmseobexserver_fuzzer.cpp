/*
 * Copyright (C) 2024 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include <atomic>
#include <cstdint>
#include <future>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#undef private
#define private public

#include "mapmseobexserver_fuzzer.h"
#include "permission_manager.h"
#include "../../bt_utils/fuzztest_utils.h"
#include "bluetooth_log.h"
#include "obex_header.h"
#include "map_mse_obex_server.h"
#include "map_mse_masinstance.h"
#include "securec.h"

using namespace std;
using namespace OHOS::bluetooth;
const int FUZZ_MAX_NAME_LEN = 10;
const std::vector<uint8_t> MAP_TARGET = {
    0xBB, 0x58, 0x2B, 0x40, 0x42, 0x0C, 0x11, 0xDB, 0xB0, 0xDE, 0x08, 0x00, 0x20, 0x0C, 0x9A, 0x66};
const std::string TYPE_GET_FOLDER_LISTING = "x-obex/folder-listing";
const std::string TYPE_GET_MESSAGE_LISTING = "x-bt/MAP-msg-listing";
const std::string TYPE_GET_CONVO_LISTING = "x-bt/MAP-convo-listing";
const std::string TYPE_MESSAGE = "x-bt/message";
const std::string TYPE_SET_MESSAGE_STATUS = "x-bt/messageStatus";
const std::string TYPE_SET_NOTIFICATION_REGISTRATION = "x-bt/MAP-NotificationRegistration";
const std::string TYPE_MESSAGE_UPDATE = "x-bt/MAP-messageUpdate";
const std::string TYPE_GET_MAS_INSTANCE_INFORMATION = "x-bt/MASInstanceInformation";
const std::string TYPE_SET_OWNER_STATUS = "x-bt/participant";
const std::string TYPE_SET_NOTIFICATION_FILTER = "x-bt/MAP-notification-filter";
namespace OHOS {

namespace {
    constexpr size_t MAX_SETPATH_STEPS = 6;
    constexpr size_t MAX_REQUEST_ROUNDS = 8;
    constexpr size_t MAX_BODY_SIZE = 64;

    // 应用参数的取值方式：全 0（如 MaxListCount=0 只要数量、MasInstanceId=0）/ 全 0xFF / 选择子字节
    enum ValueMode {
        VALUE_ZERO = 0,
        VALUE_MAX,
        VALUE_SELECTOR,
        VALUE_MODE_COUNT,
    };

    // 路径导航与请求共用的文件夹名目录。注意：这里故意没有 outbox，原因见 FinishAllowed。
    const std::vector<std::string> FOLDER_NAME_CATALOG = {
        "", "telecom", "msg", "inbox", "sent", "deleted", "draft", "0123", "40000001", "40000001FFFF",
    };
    const std::vector<std::string> TYPE_CATALOG = {
        TYPE_GET_FOLDER_LISTING, TYPE_GET_MESSAGE_LISTING, TYPE_GET_CONVO_LISTING,
        TYPE_GET_MAS_INSTANCE_INFORMATION, TYPE_MESSAGE, TYPE_MESSAGE_UPDATE,
        TYPE_SET_NOTIFICATION_REGISTRATION, TYPE_SET_MESSAGE_STATUS, TYPE_SET_OWNER_STATUS,
        TYPE_SET_NOTIFICATION_FILTER, "x-bt/unknown-type",
    };
    // 应用参数目录 {tag, 正确长度}，长度扰动由 mapmseappparams_fuzzer 负责，这里保持合法 TLV。
    const std::vector<std::pair<uint8_t, uint8_t>> APP_PARAM_CATALOG = {
        {bluetooth::PARAM_MAX_LIST_COUNT, bluetooth::TAG_LEN_MAX_LIST_COUNT},
        {bluetooth::PARAM_LIST_START_OFF_SET, bluetooth::TAG_LEN_LIST_START_OFF_SET},
        {bluetooth::PARAM_NOTIFICATION_STATUS, bluetooth::TAG_LEN_NOTIFICATION_STATUS},
        {bluetooth::PARAM_MAS_INSTANCEID, bluetooth::TAG_LEN_MAS_INSTANCEID},
        {bluetooth::PARAM_PARAMETER_MASK, bluetooth::TAG_LEN_PARAMETER_MASK},
        {bluetooth::PARAM_SUBJECT_LENGTH, bluetooth::TAG_LEN_SUBJECT_LENGTH},
        {bluetooth::PARAM_CHARSET, bluetooth::TAG_LEN_CHARSET},
        {bluetooth::PARAM_FRACTION_REQUEST, bluetooth::TAG_LEN_FRACTION_REQUEST},
        {bluetooth::PARAM_STATUS_INDICATOR, bluetooth::TAG_LEN_STATUS_INDICATOR},
        {bluetooth::PARAM_STATUS_VALUE, bluetooth::TAG_LEN_STATUS_VALUE},
        {bluetooth::PARAM_FILTER_MESSAGE_HANDLE, bluetooth::TAG_LEN_FILTER_MESSAGE_HANDLE},
        {bluetooth::PARAM_MAP_SUPPORTED_FEATURES, bluetooth::TAG_LEN_MAP_SUPPORTED_FEATURES},
    };

    // 前向选择子：按下标读输入字节，越界返回 0——种子文件就是一段可读的选择子串。
    class FuzzSelector {
    public:
        FuzzSelector(const uint8_t *data, size_t size) : data_(data), size_(size) {}
        uint8_t Next()
        {
            return pos_ < size_ ? data_[pos_++] : 0;
        }
        size_t Pick(size_t count)
        {
            return count == 0 ? 0 : static_cast<size_t>(Next()) % count;
        }
        bool Flag()
        {
            return (Next() & 0x01) != 0;
        }
    private:
        const uint8_t *data_;
        size_t size_;
        size_t pos_ = 0;
    };

    // OBEX 的 NAME 头是 UTF-16BE：ObexHeader::GetName 每 2 字节解一个字符，长度为奇数直接判空。
    // 原驱动写的 {'0','1','2','3'} 会被解成 2 个汉字，所以从来对不上任何文件夹。
    std::vector<uint8_t> Utf16Be(const std::string &name)
    {
        std::vector<uint8_t> encoded;
        for (char ch : name) {
            encoded.push_back(0x00);
            encoded.push_back(static_cast<uint8_t>(ch));
        }
        return encoded;
    }

    std::vector<uint8_t> BuildAppParams(FuzzSelector &selector)
    {
        std::vector<uint8_t> tlv;
        size_t count = selector.Pick(APP_PARAM_CATALOG.size() + 1);
        for (size_t i = 0; i < count; i++) {
            const auto &entry = APP_PARAM_CATALOG[selector.Pick(APP_PARAM_CATALOG.size())];
            int valueMode = static_cast<int>(selector.Pick(VALUE_MODE_COUNT));
            tlv.push_back(entry.first);
            tlv.push_back(entry.second);
            for (uint8_t k = 0; k < entry.second; k++) {
                uint8_t value = valueMode == VALUE_ZERO ? 0x00 : valueMode == VALUE_MAX ? 0xFF : selector.Next();
                tlv.push_back(value);
            }
        }
        return tlv;
    }

    // 红线：requestFinished 为 true 时，目标文件夹绝不能是 outbox。
    // PushMessage → MapMseContentObserver::SendNewMessage（map_mse_content_observer.cpp:154-173）
    // 在 outbox 下会真实调用短信接口发送；其它文件夹（含 draft）在 :149-151 直接返回，不触碰电话业务。
    // 目录里本来就没有 outbox，这里再用产品自己的解析函数按当前路径复核一次。
    bool FinishAllowed(const std::shared_ptr<MapMseObexServer> &obexServer, const std::string &folderName, bool wanted)
    {
        std::shared_ptr<MapMseFolder> folder = obexServer->GetFolderElementFromName(folderName);
        if (wanted && folder != nullptr && folder->GetName() == MAP_MSE_FOLDER_NAME_OUTBOX) {
            return false;
        }
        return wanted;
    }
}

void TestMapMseObexServer(std::shared_ptr<MapMseObexServer> obexServer,
    ObexHeader &request, ObexHeader &reply, const uint8_t* data, size_t size)
{
    std::vector<uint8_t> put;
    for (size_t i = 0; i < size; i++) {
        put.push_back(data[i]);
    }
    bool sendBodyHeader = true;
    std::string typeStr = TYPE_GET_FOLDER_LISTING;
    std::vector<uint8_t> type = std::vector<uint8_t>(typeStr.begin(), typeStr.end());
    request.SetHeader(TYPE, type);
    obexServer->OnGet(request, reply, put, sendBodyHeader);
    typeStr = TYPE_GET_FOLDER_LISTING;
    type = std::vector<uint8_t>(typeStr.begin(), typeStr.end());
    request.SetHeader(TYPE, type);
    obexServer->OnGet(request, reply, put, sendBodyHeader);
    typeStr = TYPE_GET_MESSAGE_LISTING;
    type = std::vector<uint8_t>(typeStr.begin(), typeStr.end());
    request.SetHeader(TYPE, type);
    obexServer->OnGet(request, reply, put, sendBodyHeader);
    typeStr = TYPE_GET_CONVO_LISTING;
    type = std::vector<uint8_t>(typeStr.begin(), typeStr.end());
    request.SetHeader(TYPE, type);
    obexServer->OnGet(request, reply, put, sendBodyHeader);
    typeStr = TYPE_GET_MAS_INSTANCE_INFORMATION;
    type = std::vector<uint8_t>(typeStr.begin(), typeStr.end());
    request.SetHeader(TYPE, type);
    obexServer->OnGet(request, reply, put, sendBodyHeader);
    typeStr = TYPE_MESSAGE;
    type = std::vector<uint8_t>(typeStr.begin(), typeStr.end());
    request.SetHeader(TYPE, type);
    bool requestFinished = FinishAllowed(obexServer, request.GetName(), true);
    obexServer->OnPut(request, reply, put, requestFinished);
    obexServer->OnGet(request, reply, put, sendBodyHeader);
    typeStr = TYPE_SET_NOTIFICATION_REGISTRATION;
    type = std::vector<uint8_t>(typeStr.begin(), typeStr.end());
    request.SetHeader(TYPE, type);
    obexServer->OnPut(request, reply, put, sendBodyHeader);
    typeStr = TYPE_SET_MESSAGE_STATUS;
    type = std::vector<uint8_t>(typeStr.begin(), typeStr.end());
    request.SetHeader(TYPE, type);
    obexServer->OnPut(request, reply, put, sendBodyHeader);
    std::string folderName = "testFolderName";
    obexServer->GetFolderElementFromName(folderName);
}

bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
{
    HILOGI("start");
    if ((data == nullptr) || (size < FUZZ_MAX_NAME_LEN)) {
        return false;
    }
    FuzzSelector selector(data, size);
    std::shared_ptr<MapMseMnsClient> mnsClient = nullptr;
    // MapMseMasInstance 的构造只有一行日志，OnClose/GetMasId 不依赖服务实现。
    // masId 取 0：应用参数里的 MasInstanceId 也为 0 时，才能进 SendMasInstanceInfoRsp 的成功分支。
    std::shared_ptr<MapMseMasInstance> masInstance = nullptr;
    if (selector.Flag()) {
        masInstance = std::make_shared<MapMseMasInstance>(0, nullptr);
    }
    std::shared_ptr<MapMseObexServer> obexServer = std::make_shared<MapMseObexServer>(masInstance, mnsClient, nullptr);
    // 对端特性位：默认 0x1F 不含 bit8/9/11/12，OnConnect 与列表应答里的特性分支因此从不进入。
    if (selector.Flag()) {
        obexServer->remoteFeatureMask_ |= static_cast<int32_t>(selector.Next()) << 8;
    }
    ObexHeader request;
    ObexHeader reply;
    std::vector<uint8_t> name{'0', '1', '2', '3'};
    request.SetHeader(NAME, name);
    std::vector<uint8_t> output;
    bool sendBodyHeader = true;
    bool requestFinished = false;
    // 还没设置 TYPE 时先各来一次 GET/PUT：覆盖「空 TYPE」分支（map_mse_obex_server.cpp:143-144、171-172）
    obexServer->OnGet(request, reply, output, sendBodyHeader);
    obexServer->OnPut(request, reply, output, requestFinished);
    obexServer->OnConnect(request, reply);
    std::vector<uint8_t> invalidTarget(MAP_TARGET.begin(), MAP_TARGET.end() - 2);
    request.SetHeader(TARGET, invalidTarget);
    obexServer->OnConnect(request, reply);
    std::vector<uint8_t> wrongTarget(MAP_TARGET.begin(), MAP_TARGET.end());
    wrongTarget[7] = 0xFF;
    request.SetHeader(TARGET, wrongTarget);  // 原先误设 invalidTarget，"Wrong UUID" 分支从未命中
    obexServer->OnConnect(request, reply);
    request.SetHeader(TARGET, MAP_TARGET);
    obexServer->OnConnect(request, reply);
    std::vector<uint8_t> threadedMailKeyVec{0x01, 0x01, 0x01};
    request.SetHeader(THREADED_MAIL_HEADER_ID, threadedMailKeyVec);
    obexServer->OnConnect(request, reply);
    threadedMailKeyVec.push_back(0x01);
    threadedMailKeyVec.push_back(0x01);
    request.SetHeader(THREADED_MAIL_HEADER_ID, threadedMailKeyVec);
    obexServer->OnConnect(request, reply);
    if (selector.Flag()) {
        // 恰好 4 字节且等于 THREAD_MAIL_KEY(0x534c5349) 的小端表示，才进线程邮件密钥分支（:114-121）
        request.SetHeader(THREADED_MAIL_HEADER_ID, std::vector<uint8_t>{0x49, 0x53, 0x4C, 0x53});
        obexServer->OnConnect(request, reply);
    }
    std::vector<uint8_t> who{0x01, 0x02};
    request.SetHeader(WHO, who);
    obexServer->OnConnect(request, reply);

    // 路径导航：OnSetPath 整函数此前从未调用。目录里故意没有 outbox（见 FinishAllowed）。
    size_t setPathSteps = selector.Pick(MAX_SETPATH_STEPS + 1);
    for (size_t i = 0; i < setPathSteps; i++) {
        bool backup = selector.Flag();
        bool create = selector.Flag();
        request.SetHeader(NAME, Utf16Be(FOLDER_NAME_CATALOG[selector.Pick(FOLDER_NAME_CATALOG.size())]));
        obexServer->OnSetPath(request, reply, backup, create);
    }

    // 请求矩阵：TYPE × NAME × 应用参数。此前 NAME 恒为 "0123"、不带应用参数，深层分支进不去。
    size_t rounds = selector.Pick(MAX_REQUEST_ROUNDS + 1);
    for (size_t round = 0; round < rounds; round++) {
        const std::string &type = TYPE_CATALOG[selector.Pick(TYPE_CATALOG.size())];
        const std::string &folderName = FOLDER_NAME_CATALOG[selector.Pick(FOLDER_NAME_CATALOG.size())];
        request.SetHeader(TYPE, std::vector<uint8_t>(type.begin(), type.end()));
        request.SetHeader(NAME, Utf16Be(folderName));
        request.SetHeader(APPLICATION_PARAMETER, BuildAppParams(selector));
        std::vector<uint8_t> body;
        size_t bodySize = selector.Pick(MAX_BODY_SIZE + 1);
        for (size_t i = 0; i < bodySize; i++) {
            body.push_back(selector.Next());
        }
        output.clear();
        sendBodyHeader = true;
        obexServer->OnGet(request, reply, output, sendBodyHeader);
        requestFinished = FinishAllowed(obexServer, folderName, selector.Flag());
        obexServer->OnPut(request, reply, body, requestFinished);
    }

    TestMapMseObexServer(obexServer, request, reply, data, size);
    obexServer->OnDelete(request, reply);
    obexServer->OnDisconnect(request, reply);
    obexServer->OnAbort(request, reply);
    obexServer->OnClose(true);
    obexServer->SetConnectionId(selector.Next());
    obexServer->GetConnectionId();
    obexServer->UpdateMnsClient(mnsClient);
    return true;
}
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    /* Run your code on data */
    OHOS::Bluetooth::PermissionManager::SetAllGranted();
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}

