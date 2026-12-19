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
#include <cstdint>
#include <string>
#include <vector>

#include "mapmsecontent_fuzzer.h"
#include "permission_manager.h"
#include "../../bt_utils/fuzztest_utils.h"
#include "bluetooth_log.h"
#include "map_mse_content.h"
#include "map_mse_message_element.h"
#include "bluetooth_map_mse_stub.h"
#include "bluetooth_map_mse_server.h"
#include "securec.h"
#include "raw_address.h"
#include "fuzzer/FuzzedDataProvider.h"

using namespace std;
using namespace OHOS::Bluetooth;
namespace OHOS {

namespace {
    constexpr size_t MESSAGE_TYPE_COUNT = 6;  // TYPE_NONE~TYPE_IM 共 6 个合法值
    constexpr size_t SUBJECT_TEXT_LENGTH = 60;  // 超过 16*3，配合小 subjectLength_ 走截断分支
    constexpr uint8_t SELECTOR_FLAG_MASK = 0x01;
    constexpr uint8_t BYTE_SHIFT = 8;
    // 设置方法的字符串取值：空串 / 短串 / 需要 XML 转义的字符 / 超长主题
    const std::vector<std::string> ELEMENT_TEXTS = {
        "", "a", "subject-16-chars", "name=\"quoted\"<tag>&amp", std::string(SUBJECT_TEXT_LENGTH, 'x'),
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
            return (Next() & SELECTOR_FLAG_MASK) != 0;
        }
        int64_t NextI64()
        {
            uint64_t value = 0;
            for (size_t i = 0; i < sizeof(int64_t); i++) {
                value |= static_cast<uint64_t>(Next()) << (i * BYTE_SHIFT);
            }
            return static_cast<int64_t>(value);
        }
    private:
        const uint8_t *data_;
        size_t size_;
        size_t pos_ = 0;
    };
}

// 驱动 MapMseContent：构造/查询接口 + AppParams 设置。
void CheckMapMseContent(FuzzedDataProvider &provider)
{
    bluetooth::MapMseContent content;
    std::shared_ptr<bluetooth::MapMseAppParams> appParams = std::make_shared<bluetooth::MapMseAppParams>();
    int64_t highData = provider.ConsumeIntegral<int64_t>();
    int64_t lowData = provider.ConsumeIntegral<int64_t>();
    appParams->SetConversationListingVersionCounter(highData, lowData);
    appParams->SetDatabaseIdentifier(highData, lowData);
    int32_t masInsanceId = provider.ConsumeIntegral<int32_t>();
    appParams->SetMasInsanceId(masInsanceId);

    int listSize = provider.ConsumeIntegral<int>();
    std::string folderName = "testFolderName";
    bool result = provider.ConsumeBool();
    content.GetMessageListing(folderName, appParams, folderName, listSize, result);
    content.GetMessageListingSize(folderName, appParams, result);
    content.GetMessage(folderName, appParams, folderName);
    content.GetConversationListing();
}

// Address/type 字段：subject 到 recipientAddressing，以及 MessageType。
void SetElementAddressFields(bluetooth::MseMessageElement &element, FuzzSelector &selector,
    const std::vector<std::string> &texts)
{
    auto pickText = [&texts, &selector]() { return texts[selector.Pick(texts.size())]; };
    if (selector.Flag()) {
        element.SetSubject(pickText());
    }
    if (selector.Flag()) {
        element.SetDateTime(selector.NextI64());
    }
    if (selector.Flag()) {
        element.SetSenderName(pickText());
    }
    if (selector.Flag()) {
        element.SetSenderAddressing(pickText());
    }
    if (selector.Flag()) {
        element.SetReplytoAddressing(pickText());
    }
    if (selector.Flag()) {
        element.SetRecipientName(pickText());
    }
    if (selector.Flag()) {
        element.SetRecipientAddressing(pickText());
    }
    bool typeSet = selector.Flag();
    if (typeSet) {
        element.SetType(static_cast<bluetooth::MessageType>(selector.Pick(MESSAGE_TYPE_COUNT)));
    }
    // 契约：msgTypeAppParamSet_ 为 true 时 GetEncodeData 读 type_（:47），只能在 SetType 之后置位
    if (typeSet && selector.Flag()) {
        element.SetMsgTypeAppParamSet(true);
    }
}

// 内容/状态字段：size 到 reportRead。
void SetElementContentFields(bluetooth::MseMessageElement &element, FuzzSelector &selector,
    const std::vector<std::string> &texts)
{
    auto pickText = [&texts, &selector]() { return texts[selector.Pick(texts.size())]; };
    if (selector.Flag()) {
        element.SetSize(static_cast<int32_t>(selector.NextI64()));
    }
    if (selector.Flag()) {
        element.SetText(pickText());
    }
    if (selector.Flag()) {
        element.SetReceptionStatus(pickText());
    }
    if (selector.Flag()) {
        element.SetDeliveryStatus(pickText());
    }
    if (selector.Flag()) {
        element.SetAttachmentSize(static_cast<int32_t>(selector.NextI64()));
    }
    if (selector.Flag()) {
        element.SetPriority(pickText());
    }
    if (selector.Flag()) {
        element.SetRead(selector.Flag());
    }
    if (selector.Flag()) {
        element.SetSent(pickText());
    }
    if (selector.Flag()) {
        element.SetProtect(pickText());
    }
    if (selector.Flag()) {
        element.SetFolderType(pickText());
    }
    if (selector.Flag()) {
        element.SetThreadId(pickText());
    }
    if (selector.Flag()) {
        element.SetThreadName(pickText());
    }
    if (selector.Flag()) {
        element.SetAttachmentMimeTypes(pickText());
    }
    if (selector.Flag()) {
        element.SetReportRead(selector.Flag());
    }
}

// 静态工具函数：0~5 是合法枚举值，6 落到 default 分支。
void CheckElementStatics(FuzzSelector &selector)
{
    for (size_t type = 0; type <= MESSAGE_TYPE_COUNT; type++) {
        auto messageType = static_cast<bluetooth::MessageType>(type);
        bluetooth::MseMessageElement::GetMessageTypeStr(messageType);
        bluetooth::MseMessageElement::GenerateStringHandle(selector.NextI64(), messageType);
    }
    bluetooth::MseMessageElement::GetMessageTypeFromHandle(selector.NextI64());
    bluetooth::MseMessageElement::GetParsedMessageHandle(static_cast<uint64_t>(selector.NextI64()));
}

// 直驱 MseMessageElement（证据：docs/技术证据.md §1.2）：它是全公开的纯内存类，
// 但上面的 MapMseContent 在入口就返回，这个类此前从未被构造过。
void FuzzMseMessageElement(const uint8_t *data, size_t size)
{
    FuzzSelector selector(data, size);
    std::shared_ptr<bluetooth::MapMseAppParams> elementParams = std::make_shared<bluetooth::MapMseAppParams>();
    if (selector.Flag()) {
        elementParams->parameterMask_ = static_cast<int32_t>(selector.NextI64());
    }
    if (selector.Flag()) {
        elementParams->subjectLength_ = static_cast<uint8_t>(selector.Pick(SUBJECT_TEXT_LENGTH));
    }
    bluetooth::MseMessageElement element(elementParams, selector.Flag());
    // 契约：GetEncodeData 无条件读 handle_（map_mse_message_element.cpp:31、33），必须先 SetHandle
    element.SetHandle(selector.NextI64());
    SetElementAddressFields(element, selector, ELEMENT_TEXTS);
    SetElementContentFields(element, selector, ELEMENT_TEXTS);
    std::string xml;
    element.GetEncodeData(xml);
    CheckElementStatics(selector);
}

bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
{
    HILOGI("start");
    FuzzedDataProvider provider(data, size);
    CheckMapMseContent(provider);
    FuzzMseMessageElement(data, size);
    return true;
}
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (data == nullptr) {
        return 0;
    }
    /* Run your code on data */
    PermissionManager::SetAllGranted();
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}