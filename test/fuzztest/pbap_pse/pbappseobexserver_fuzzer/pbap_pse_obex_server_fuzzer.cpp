/*
 * Copyright (c) 2024 Huawei Device Co., Ltd. All rights reserved.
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
#include <cstdint>
#include <string>
#include <vector>

#undef private
#define private public

#include "pbap_pse_obex_server_fuzzer.h"
#include "permission_manager.h"
#include "pbap_pse_obex_server.h"
#include "bluetooth_log.h"
#include "securec.h"
#include "btcommon/timer_manager.h"

using namespace std;
using namespace OHOS::bluetooth;
const int FUZZ_DATA_LEN = 10;
const int OTHER_BRANCHES = 3;
namespace OHOS {

namespace bluetooth {
// 产品内的免费函数（pbap_pse_obex_server.cpp:317，没有头文件声明）：联系人列表恒空时它不会被执行。
// 这里声明同名原型后直调，覆盖 5 个 XML 转义分支。
void WriteVcardXmlData(int32_t index, const std::string &name, std::string &xml);
}

namespace {
    constexpr size_t MAX_SETPATH_STEPS = 6;
    constexpr size_t MAX_LIST_ENTRIES = 4;
    constexpr size_t CALLLOG_BOUND = 50;  // CalcCallLogParam 的起点/终点/总数取值上界

    // OnSetPath 用的名字目录：空名回到根，telecom/pb 是合法路径，其余落到「非法路径」分支
    const std::vector<std::string> SETPATH_NAME_CATALOG = {"", "telecom", "pb", "ich", "fav", "SIM1", "xxx", "pb.vcf"};
    // 7 条合法路径 + 1 条非法路径：GetContentTypeForNoNameOrVcard 此前只测过 PB_PATH
    const std::vector<std::string> PATH_CATALOG = {
        PB_PATH, FAV_PATH, ICH_PATH, OCH_PATH, MCH_PATH, CCH_PATH, TELECOM_PATH, "/invalid",
    };
    // vCard 名字：覆盖空、过短、数字句柄、各内容类型、「有点但不是 vcf」与带路径的写法
    const std::vector<std::string> VCARD_NAME_CATALOG = {
        "", "a", "abcd", "a.vcf", "0.vcf", "1.vcf", "12.vcf", ".vcf", "pb.vcf", "fav.vcf", "ich.vcf", "och.vcf",
        "mch.vcf", "cch.vcf", "telecom/pb.vcf", "telecom/ich/pb.vcf", "pb", "x.txt", "SIM1/telecom/pb.vcf",
    };
    const std::vector<std::string> CONTENT_TARGET_CATALOG = {PB, FAV, ICH, OCH, MCH, CCH};
    const std::vector<std::string> TYPE_CATALOG = {TYPE_LISTING, TYPE_VCARD, TYPE_PB, "x-bt/unknown"};
    // 搜索值与名单条目共用：CreateOtherSearchType 要求两者完全相等才进入命中分支
    const std::vector<std::string> LIST_ENTRY_CATALOG = {
        "a", "a,b", "a,1", "testname", "testname,123", "x,<y>\"'&",
    };
    const std::vector<std::string> XML_NAME_CATALOG = {"Alice", "<b>&\"'", "a,b", ""};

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
        int64_t NextI64()
        {
            uint64_t value = 0;
            for (size_t i = 0; i < sizeof(int64_t); i++) {
                value |= static_cast<uint64_t>(Next()) << (i * 8);
            }
            return static_cast<int64_t>(value);
        }
    private:
        const uint8_t *data_;
        size_t size_;
        size_t pos_ = 0;
    };

    // OBEX 的 NAME 头是 UTF-16BE：ObexHeader::GetName 每 2 字节解一个字符，长度为奇数直接判空。
    std::vector<uint8_t> Utf16Be(const std::string &name)
    {
        std::vector<uint8_t> encoded;
        for (char ch : name) {
            encoded.push_back(0x00);
            encoded.push_back(static_cast<uint8_t>(ch));
        }
        return encoded;
    }

    std::vector<std::string> BuildStringList(FuzzSelector &selector)
    {
        std::vector<std::string> list;
        size_t count = selector.Pick(MAX_LIST_ENTRIES + 1);
        for (size_t i = 0; i < count; i++) {
            list.push_back(LIST_ENTRY_CATALOG[selector.Pick(LIST_ENTRY_CATALOG.size())]);
        }
        return list;
    }
}

    void PbapPseObexServerFuzzTest(std::shared_ptr<PbapPseObexServer> pbapPseObexServer, ObexHeader& reply,
        const uint8_t* data, std::vector<uint8_t> output, bool sendBodyHeader)
    {
        PbapPseAppParam appParam;
        appParam.searchAttribute_ = SEARCH_ATTR_SOUND;
        pbapPseObexServer->PullVcardListing(appParam, reply, output, sendBodyHeader);
        appParam.searchAttribute_ = OTHER_BRANCHES;
        pbapPseObexServer->PullVcardListing(appParam, reply, output, sendBodyHeader);
        appParam.searchAttribute_ = SEARCH_ATTR_NUMBER;
        pbapPseObexServer->PullVcardListing(appParam, reply, output, sendBodyHeader);
        appParam.order_ = ORDER_BY_PHONETIC;
        pbapPseObexServer->PullVcardListing(appParam, reply, output, sendBodyHeader);
        appParam.order_ = OTHER_BRANCHES;
        pbapPseObexServer->PullVcardListing(appParam, reply, output, sendBodyHeader);
        appParam.order_ = ORDER_BY_ALPHANUMERIC;
        pbapPseObexServer->PullVcardListing(appParam, reply, output, sendBodyHeader);
        appParam.contentType_ = PbapContentType::PHONEBOOK;
        pbapPseObexServer->SendVcardListingXml(reply, appParam, output);
        appParam.searchAttribute_ = SEARCH_ATTR_NUMBER;
        std::string xml = "testXml";
        pbapPseObexServer->CreatePhoneBookList(appParam, xml);
        std::vector<std::string> nameList = {"testName"};
        std::vector<std::string> selectNameList;
        std::vector<uint32_t> selectNameListPos;
        pbapPseObexServer->CreateNumSearchType(nameList, nameList, selectNameList, selectNameListPos);
        appParam.searchValue_ = "testValue";
        pbapPseObexServer->CreateOtherSearchType(appParam, nameList, selectNameList, selectNameListPos);
        pbapPseObexServer->CreateCallHistoryList(appParam, xml);
        std::string nameStr = "testName";
        pbapPseObexServer->PullVcardEntry(appParam, reply, nameStr, output, sendBodyHeader);
        int32_t index = static_cast<int32_t>(data[0]);
        pbapPseObexServer->GetVcardEntryIndex(nameStr, index);
        pbapPseObexServer->PullPhonebook(appParam, reply, nameStr, output, sendBodyHeader);
        CallLogSelectParam param;
        appParam.contentType_ = PbapContentType::PHONEBOOK;
        pbapPseObexServer->CalcCallLogParam(appParam, param);
        pbapPseObexServer->CheckNameIncludeVcf(nameStr);
        int32_t size = static_cast<int32_t>(data[1]);
        pbapPseObexServer->HandleAppParaForResponse(size, reply);
        pbapPseObexServer->GetContentTypeAndCounter(nameStr, appParam);
    }

    void PbapPseObexServerFuzzTest2(std::shared_ptr<PbapPseObexServer> pbapPseObexServer,
        ObexHeader& reply, std::string listingStr)
    {
        bool validName = true;
        int contentType = PbapContentType::PHONEBOOK;
        pbapPseObexServer->currentPath_ = PB_PATH;
        pbapPseObexServer->GetContentTypeForNoNameOrVcard(validName, listingStr, contentType);
        pbapPseObexServer->currentPath_ = PB_PATH;
        pbapPseObexServer->GetContentTypeForNoNameOrVcard(validName, listingStr, contentType);
        pbapPseObexServer->currentPath_ = PB_PATH;
        pbapPseObexServer->GetContentTypeForNoNameOrVcard(validName, listingStr, contentType);
        pbapPseObexServer->currentPath_ = PB_PATH;
        pbapPseObexServer->GetContentTypeForNoNameOrVcard(validName, listingStr, contentType);
        pbapPseObexServer->currentPath_ = PB_PATH;
        pbapPseObexServer->GetContentTypeForNoNameOrVcard(validName, listingStr, contentType);
        pbapPseObexServer->currentPath_ = PB_PATH;
        pbapPseObexServer->GetContentTypeForNoNameOrVcard(validName, listingStr, contentType);
        pbapPseObexServer->currentPath_ = PB_PATH;
        pbapPseObexServer->GetContentTypeForNoNameOrVcard(validName, listingStr, contentType);
        pbapPseObexServer->needPhonebookSize_ = true;
        pbapPseObexServer->needNewMissedCallsNum_ = true;
        pbapPseObexServer->needNewMissedCallsNum_ = true;
        std::vector<uint8_t> retValue = {1, 2};
        pbapPseObexServer->AppendNewMissdCallData(retValue);
        uint8_t tag = TRIPLET_TAGID_PHONEBOOKSIZE;
        uint8_t length = TRIPLET_LENGTH_PHONEBOOKSIZE;
        std::vector<uint8_t> headerData = {1, 2};
        pbapPseObexServer->AppendAppHeaderData(tag, length, headerData, retValue);
        pbapPseObexServer->CheckAccessAuthorization();
    }

    bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
    {
        HILOGI("start");
        if ((data == nullptr) || (size < FUZZ_DATA_LEN)) {
            return false;
        }
        FuzzSelector selector(data, size);
        std::string device = "11:22:33:44:55:66";
        std::shared_ptr<PbapPseObexServer> pbapPseObexServer = std::make_shared<PbapPseObexServer>(device, nullptr);
        ObexHeader request;
        ObexHeader reply;
        const std::vector<uint8_t> targetHeaderUuid = {0x79, 0x61, 0x35, 0xf0, 0xf0, 0xc5, 0x11, 0xd8,
            0x09, 0x66, 0x08, 0x00, 0x20, 0x0c, 0x9a, 0x66};
        // 连接矩阵：此前只连过「全对」这一次，其余分支从未进入（pbap_pse_obex_server.cpp:56-81）
        pbapPseObexServer->OnConnect(request, reply);  // 没有 TARGET
        std::vector<uint8_t> shortTarget(targetHeaderUuid.begin(), targetHeaderUuid.begin() + 3);
        request.SetHeader(TARGET, shortTarget);  // 长度不是 16
        pbapPseObexServer->OnConnect(request, reply);
        std::vector<uint8_t> wrongTarget(targetHeaderUuid);
        wrongTarget[7] ^= 0xFF;
        request.SetHeader(TARGET, wrongTarget);  // 内容不匹配
        pbapPseObexServer->OnConnect(request, reply);
        request.SetHeader(TARGET, targetHeaderUuid);  // 全对
        pbapPseObexServer->OnConnect(request, reply);
        std::vector<uint8_t> who{0x01, 0x02, 0x03, 0x04};
        request.SetHeader(WHO, who);  // 带 WHO：应答里回填 TARGET
        pbapPseObexServer->OnConnect(request, reply);
        std::vector<uint8_t> unknownTagAppParam{0x7F};  // 未知 tag：应用参数解析失败
        request.SetHeader(APPLICATION_PARAMETER, unknownTagAppParam);
        pbapPseObexServer->OnConnect(request, reply);
        std::vector<uint8_t> validAppParam{TRIPLET_TAGID_MAXLISTCOUNT, TRIPLET_LENGTH_MAXLISTCOUNT, 0x00, 0x00};
        request.SetHeader(APPLICATION_PARAMETER, validAppParam);  // MaxListCount=0：只要数量
        pbapPseObexServer->OnConnect(request, reply);
        std::vector<uint8_t> output = {1, 2};
        bool sendBodyHeader = true;
        std::string vcardStr = "x-bt/vcard";
        std::vector<uint8_t> vcard(vcardStr.begin(), vcardStr.end());
        request.SetHeader(TYPE, vcard);
        pbapPseObexServer->OnGet(request, reply, output, sendBodyHeader);
        std::string listingStr = "x-bt/vcard-listing";
        std::vector<uint8_t> listing(listingStr.begin(), listingStr.end());
        request.SetHeader(TYPE, listing);
        std::vector<uint8_t> name;
        for (size_t i = 0; i < size; i++) {
            name.push_back(data[i]);
        }
        request.SetHeader(NAME, name);
        pbapPseObexServer->OnGet(request, reply, output, sendBodyHeader);
        pbapPseObexServer->IsLegalPath("");
        pbapPseObexServer->IsLegalPath("/telecom/pb");
        pbapPseObexServer->IsNameMatchTarget("", "pb");
        pbapPseObexServer->IsNameMatchTarget(".vcf", "pb");
        pbapPseObexServer->IsNameMatchTarget("pb.vcf", "pb");
        PbapPseObexServerFuzzTest(pbapPseObexServer, reply, data, output, sendBodyHeader);
        PbapPseObexServerFuzzTest2(pbapPseObexServer, reply, listingStr);

        // 路径跳转：OnSetPath 整函数此前从未调用（pbap_pse_obex_server.cpp:86-117）
        size_t setPathSteps = selector.Pick(MAX_SETPATH_STEPS + 1);
        for (size_t i = 0; i < setPathSteps; i++) {
            bool backup = selector.Flag();
            bool create = selector.Flag();
            request.SetHeader(NAME, Utf16Be(SETPATH_NAME_CATALOG[selector.Pick(SETPATH_NAME_CATALOG.size())]));
            pbapPseObexServer->OnSetPath(request, reply, backup, create);
        }

        // 当前路径 → 内容类型：此前只测过 PB_PATH；TELECOM_PATH 下「无名字的 listing 请求」会被拒绝
        int contentType = 0;
        for (size_t i = 0; i < PATH_CATALOG.size(); i++) {
            pbapPseObexServer->currentPath_ = PATH_CATALOG[i];
            std::string pathType = TYPE_CATALOG[selector.Pick(2)];  // listing / vcard
            contentType = 0;
            pbapPseObexServer->GetContentTypeForNoNameOrVcard(selector.Flag(), pathType, contentType);
            pbapPseObexServer->IsLegalPath(PATH_CATALOG[i]);
        }

        // 名字 → 内容类型、句柄下标、.vcf 校验：此前的名字固定且从不匹配
        PbapPseAppParam appParam;
        int32_t vcardIndex = 0;
        for (size_t i = 0; i < VCARD_NAME_CATALOG.size(); i++) {
            std::string vcardName = VCARD_NAME_CATALOG[i];
            pbapPseObexServer->GetContentTypeAndCounter(vcardName, appParam);
            pbapPseObexServer->GetVcardEntryIndex(vcardName, vcardIndex);
            pbapPseObexServer->CheckNameIncludeVcf(vcardName);
            pbapPseObexServer->IsNameMatchTarget(vcardName,
                CONTENT_TARGET_CATALOG[selector.Pick(CONTENT_TARGET_CATALOG.size())]);
        }

        appParam.searchAttribute_ = static_cast<uint8_t>(selector.Pick(4));  // 含 SOUND 与非法值
        appParam.order_ = static_cast<uint8_t>(selector.Pick(4));
        appParam.contentType_ = static_cast<int32_t>(selector.Pick(8));  // 0 非法、1~6 合法、7 越界
        appParam.searchValue_ = LIST_ENTRY_CATALOG[selector.Pick(LIST_ENTRY_CATALOG.size())];
        appParam.maxListCount_ = static_cast<uint16_t>(selector.Next());
        appParam.listStartOffset_ = static_cast<uint16_t>(selector.Next());
        // 「只要数量」的开关要在处理函数之前打开；原驱动是在处理函数之后才打开的
        pbapPseObexServer->needPhonebookSize_ = selector.Flag();
        pbapPseObexServer->needNewMissedCallsNum_ = selector.Flag();
        output.clear();
        sendBodyHeader = true;
        pbapPseObexServer->PullVcardListing(appParam, reply, output, sendBodyHeader);
        std::string entryName = VCARD_NAME_CATALOG[selector.Pick(VCARD_NAME_CATALOG.size())];
        pbapPseObexServer->PullVcardEntry(appParam, reply, entryName, output, sendBodyHeader);
        pbapPseObexServer->PullPhonebook(appParam, reply, entryName, output, sendBodyHeader);
        pbapPseObexServer->HandleAppParaForResponse(static_cast<int32_t>(selector.NextI64()), reply);

        // 搜索：按号码走 CreateNumSearchType，其它走 CreateOtherSearchType；原驱动只走了前者
        std::vector<std::string> nameList = BuildStringList(selector);
        std::vector<std::string> numberNames = BuildStringList(selector);
        std::vector<std::string> selectNameList;
        std::vector<uint32_t> selectNameListPos;
        pbapPseObexServer->CreateNumSearchType(nameList, numberNames, selectNameList, selectNameListPos);
        pbapPseObexServer->CreateOtherSearchType(appParam, nameList, selectNameList, selectNameListPos);
        std::string xml;
        pbapPseObexServer->CreatePhoneBookList(appParam, xml);
        pbapPseObexServer->CreateCallHistoryList(appParam, xml);
        pbapPseObexServer->SendVcardListingXml(reply, appParam, output);
        pbapPseObexServer->GetRawContactIdByNameIndex(static_cast<int32_t>(selector.NextI64()), appParam.order_);

        // 通话记录取数范围：原驱动的 pbSize 恒为 0，函数在第一处判断就返回了
        CallLogSelectParam param{
            static_cast<int32_t>(selector.Pick(CALLLOG_BOUND)), static_cast<int32_t>(selector.Pick(CALLLOG_BOUND)),
            selector.Flag() ? 1 : 0, static_cast<int32_t>(selector.Pick(CALLLOG_BOUND)) + 1};
        pbapPseObexServer->CalcCallLogParam(appParam, param);

        // XML 转义：联系人列表恒空时 WriteVcardXmlData 不会被执行，这里直调并喂齐 5 个特殊字符
        std::string vcardXml;
        bluetooth::WriteVcardXmlData(static_cast<int32_t>(selector.Next()),
            XML_NAME_CATALOG[selector.Pick(XML_NAME_CATALOG.size())], vcardXml);
        bluetooth::WriteVcardXmlData(1, "<b>&\"'", vcardXml);

        pbapPseObexServer->OnDelete(request, reply);
        pbapPseObexServer->OnDisconnect(request, reply);
        pbapPseObexServer->OnAbort(request, reply);
        pbapPseObexServer->OnPut(request, reply, output, sendBodyHeader);
        pbapPseObexServer->SetConnectionId(selector.Next());
        pbapPseObexServer->GetConnectionId();
        pbapPseObexServer->OnClose(true);
        return true;
    }
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    /* Run your code on data */
    OHOS::Bluetooth::PermissionManager::SetAllGranted();
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    utility::CloseAllTimer();
    return 0;
}
