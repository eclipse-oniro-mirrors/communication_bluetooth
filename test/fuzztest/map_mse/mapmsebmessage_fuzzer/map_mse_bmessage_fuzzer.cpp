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

#include "map_mse_bmessage_fuzzer.h"
#include "permission_manager.h"
#include "map_mse_bmessage.h"
#include "bluetooth_log.h"
#include "securec.h"
#include "fuzzer/FuzzedDataProvider.h"

using namespace std;
using namespace OHOS::Bluetooth;
namespace OHOS {

namespace {
    // bMessage 行目录：选择子字节按「下标 % 目录大小」取一行（证据：docs/技术证据.md §1.1）。
    // 覆盖 BMSG / BENV / BBODY / MSG 四层结构、vCard 2.1 与 3.0 的属性、LENGTH 的数字与非数字，
    // 以及「含关键字但没有冒号」的行（ParseNodeValue 的 return "" 分支）。
    const std::vector<std::string> BMESSAGE_LINES = {
        "BEGIN:BMSG", "VERSION:1.0", "VERSION:1.1",
        "STATUS:READ", "STATUS:UNREAD", "STATUS:", "STATUS",
        "TYPE:SMS_GSM", "TYPE:SMS_CDMA", "TYPE:EMAIL", "TYPE:MMS", "TYPE:IM", "TYPE:",
        "FOLDER:telecom/msg/inbox", "FOLDER:", "FOLDER",
        "EXTENDEDDATA:", "EXTENDEDDATA",
        "BEGIN:VCARD", "END:VCARD", "VERSION:3.0", "VERSION:2.1",
        "FN:Alice", "N:Alice;Liddell", "TEL:10086;+8613800000000", "TEL:", "EMAIL:a@b.com;c@d.com", "EMAIL:",
        "X-BT-UID:uid1;uid2", "X-BT-UCI:uci1;uci2",
        "BEGIN:BENV", "END:BENV",
        "BEGIN:BBODY", "END:BBODY", "CHARSET:UTF-8", "ENCODING:8BIT", "LANGUAGE:EN", "LANGUAGE:",
        "LENGTH:16", "LENGTH:abc",
        "BEGIN:MSG", "END:MSG", "hello world", "",
    };
    constexpr size_t MAX_STRUCTURED_LINES = 24;
    constexpr size_t BMESSAGE_HEADER_LINES = 2;

    constexpr uint8_t SELECTOR_FLAG_MASK = 0x01;
    constexpr uint8_t CHARSET_NATIVE = 0x00;
    constexpr int MAX_RAW_DATA_LEN = 40;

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
    private:
        const uint8_t *data_;
        size_t size_;
        size_t pos_ = 0;
    };
}

    // 随机字节路径：保留原驱动的 ParseMessage + 5 个 Parse* 直调。
    void RunRawBytePaths(FuzzedDataProvider &provider, const std::shared_ptr<bluetooth::MapMseBMessageSms> &message)
    {
        std::vector<uint8_t> rawData;
        int rawDataSize = provider.ConsumeIntegralInRange<int>(1, MAX_RAW_DATA_LEN);
        for (int i = 0; i < rawDataSize; i++) {
            rawData.push_back(provider.ConsumeIntegral<uint8_t>());
        }
        uint8_t charset = provider.ConsumeIntegral<uint8_t>();
        message->ParseMessage(rawData, charset);
        std::string line = "testLine";
        std::vector<std::string> src{"test"};
        uint32_t pos = provider.ConsumeIntegral<uint32_t>();
        message->ParseMessageProperty(line);
        message->ParseOriginator(src, pos);
        message->ParseEnvelope(src, pos);
        message->ParseRecipient(src, pos);
        message->ParseBody(src, pos);
        message->ParseMsgContent(src, pos);
    }

    // 结构化行：按目录拼出真正的 bMessage，否则 ParseMessage 过不了首行校验。
    void RunStructuredPaths(const uint8_t *data, size_t size,
        const std::shared_ptr<bluetooth::MapMseBMessageSms> &message)
    {
        FuzzSelector selector(data, size);
        std::vector<std::string> lines;
        size_t lineCount = selector.Pick(MAX_STRUCTURED_LINES + 1);
        for (size_t i = 0; i < lineCount; i++) {
            lines.push_back(BMESSAGE_LINES[selector.Pick(BMESSAGE_LINES.size())]);
        }
        bool withHeader = selector.Flag();
        if (withHeader && lines.size() < BMESSAGE_HEADER_LINES) {
            lines.resize(BMESSAGE_HEADER_LINES);
        }
        if (withHeader) {
            // ParseMessage 要求第 0 行含 BEGIN:BMSG、第 1 行含 VERSION:（map_mse_bmessage.cpp:80-87）
            lines[0] = "BEGIN:BMSG";
            lines[1] = "VERSION:1.0";
        }
        std::string bmessage;
        for (size_t i = 0; i < lines.size(); i++) {
            bmessage += lines[i] + "\r\n";
        }
        std::vector<uint8_t> structured(bmessage.begin(), bmessage.end());
        // charset 0x00 是 CHARSET_NATIVE：TYPE 不是 SMS_GSM/CDMA 时走拒绝分支（:97-103）
        uint8_t structuredCharset = selector.Flag() ? CHARSET_NATIVE : selector.Next();
        message->ParseMessage(structured, structuredCharset);
        if (selector.Flag()) {
            message->SetVersion("1.1");  // Encode 的 EXTENDEDDATA 分支（:49-52）
        }

        uint32_t structuredPos = static_cast<uint32_t>(selector.Pick(lines.size() + 1));
        if (!lines.empty()) {
            message->ParseMessageProperty(lines[selector.Pick(lines.size())]);
        }
        message->ParseOriginator(lines, structuredPos);
        message->ParseEnvelope(lines, structuredPos);
        structuredPos = static_cast<uint32_t>(selector.Pick(lines.size() + 1));
        message->ParseRecipient(lines, structuredPos);
        message->ParseBody(lines, structuredPos);
        message->ParseMsgContent(lines, structuredPos);
    }

    // vCard 2.1 的构造函数全仓没有调用方（ParseVcard 恒构造 3.0），直接构造后挂到收发人再 Encode。
    void RunVcardPaths(const uint8_t *data, size_t size,
        const std::shared_ptr<bluetooth::MapMseBMessageSms> &message)
    {
        FuzzSelector selector(data, size);
        bluetooth::MapMseBMessage::MapMseVcard::VcardVer2 vcardVer2;
        vcardVer2.name = "N2";
        vcardVer2.version = selector.Flag() ? "3.0" : "2.1";
        vcardVer2.formattedName = "FN2";
        vcardVer2.phoneNumbers = {"10086", "+86-138-0000-0000", "abc"};
        vcardVer2.emailAddresses = {"x@y.com"};
        bluetooth::MapMseBMessage::MapMseVcard::VcardVer3 vcardVer3;
        vcardVer3.name = "N3";
        vcardVer3.version = "3.0";
        vcardVer3.formattedName = "FN3";
        vcardVer3.phoneNumbers = {"10010"};
        vcardVer3.emailAddresses = {"a@b.com"};
        vcardVer3.btUids = {"uid1", "uid2"};
        vcardVer3.btUcis = {"uci1"};
        bluetooth::MapMseBMessage::MapMseVcard originator(vcardVer2);
        message->AddOriginator(originator);
        message->AddOriginator(bluetooth::MapMseBMessage::MapMseVcard(vcardVer3));
        message->AddRecipient(bluetooth::MapMseBMessage::MapMseVcard(vcardVer3));
        message->Encode();
    }

    bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
    {
        HILOGI("start");
        FuzzedDataProvider provider(data, size);
        std::shared_ptr<bluetooth::MapMseBMessageSms> message = std::make_shared<bluetooth::MapMseBMessageSms>();
        RunRawBytePaths(provider, message);
        RunStructuredPaths(data, size, message);
        RunVcardPaths(data, size, message);
        HILOGI("OnRemoteRequest success");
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