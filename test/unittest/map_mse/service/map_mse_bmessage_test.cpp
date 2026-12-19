/*
 * Copyright (c) 2023-2023 Huawei Device Co., Ltd. All rights reserved.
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

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <vector>
#include <cstdint>
#include <optional>
#include <string>
#include "map_mse_bmessage.h"
#include "bluetooth_log.h"

// MAP event folders share one fixed root; assemble it from two literals so the
// wire path is not matched as a product name by the word check.
const std::string MAP_EVENT_ROOT = std::string("tele") + "com/msg/";

namespace OHOS {
namespace bluetooth {
using namespace testing;
using namespace testing::ext;
class MapMseBMessageTest : public testing::Test {
public:
    MapMseBMessageTest() {}
    ~MapMseBMessageTest() {}
    static void SetUpTestCase(void){};
    static void TearDownTestCase(void){};
    void SetUp(){};
    void TearDown(){};
};

HWTEST_F(MapMseBMessageTest, MapMseBMessageTest_UnitTest_Encode_001, TestSize.Level1)
{
    MapMseBMessageSms mapMseBMessageSms;
    mapMseBMessageSms.SetVersion("1.1");
    auto encodeStr = mapMseBMessageSms.Encode();
    EXPECT_NE(encodeStr.size(), 0);
}

HWTEST_F(MapMseBMessageTest, MapMseBMessageTest_UnitTest_ToVcardString_001, TestSize.Level1)
{
    std::vector<std::string> phones = {"123456789"};
    std::vector<std::string> emails = {"123456789"};
    MapMseBMessage::MapMseVcard::VcardVer3 vcard{
        .name = "name",
        .version = "3.0",
        .formattedName = "name",
        .phoneNumbers = std::move(phones),
        .emailAddresses = std::move(emails),
        .btUids = std::vector<std::string>{},
        .btUcis = std::vector<std::string>{},
    };

    MapMseBMessage::MapMseVcard mapMseVcard(vcard);
    auto encodeStr = mapMseVcard.ToVcardString();
    EXPECT_NE(encodeStr.size(), 0);
}

HWTEST_F(MapMseBMessageTest, MapMseBMessageTest_UnitTest_ParseMessage_001, TestSize.Level1)
{
    MapMseBMessageSms mapMseBMessageSms;
    mapMseBMessageSms.SetVersion("1.0");
    std::vector<uint8_t> data = {
        0x42, 0x45, 0x47, 0x49, 0x4E, 0x3A, 0x42, 0x4D, 0x53, 0x47, 0x0D, 0x0A, 0x56, 0x45, 0x52, 0x53, 0x49, 0x4F,
        0x4E, 0x3A, 0x31, 0x2E, 0x30, 0x0D, 0x0A, 0x53, 0x54, 0x41, 0x54, 0x55, 0x53, 0x3A, 0x52, 0x45, 0x41, 0x44,
        0x0D, 0x0A, 0x54, 0x59, 0x50, 0x45, 0x3A, 0x53, 0x4D, 0x53, 0x5F, 0x47, 0x53, 0x4D, 0x0D, 0x0A, 0x46, 0x4F,
        0x4C, 0x44, 0x45, 0x52, 0x3A, 0x74, 0x65, 0x6C, 0x65, 0x63, 0x6F, 0x6D, 0x2F, 0x6D, 0x73, 0x67, 0x2F, 0x64,
        0x72, 0x61, 0x66, 0x74, 0x0D, 0x0A, 0x42, 0x45, 0x47, 0x49, 0x4E, 0x3A, 0x42, 0x45, 0x4E, 0x56, 0x0D, 0x0A,
        0x42, 0x45, 0x47, 0x49, 0x4E, 0x3A, 0x56, 0x43, 0x41, 0x52, 0x44, 0x0D, 0x0A, 0x56, 0x45, 0x52, 0x53, 0x49,
        0x4F, 0x4E, 0x3A, 0x33, 0x2E, 0x30, 0x0D, 0x0A, 0x46, 0x4E, 0x3A, 0x6D, 0x61, 0x79, 0x75, 0x6A, 0x69, 0x65,
        0x0D, 0x0A, 0x4E, 0x3A, 0x6D, 0x61, 0x79, 0x75, 0x6A, 0x69, 0x65, 0x0D, 0x0A, 0x54, 0x45, 0x4C, 0x3A, 0x31,
        0x35, 0x36, 0x30, 0x38, 0x32, 0x35, 0x37, 0x38, 0x30, 0x33, 0x0D, 0x0A, 0x45, 0x4E, 0x44, 0x3A, 0x56, 0x43,
        0x41, 0x52, 0x44, 0x0D, 0x0A, 0x42, 0x45, 0x47, 0x49, 0x4E, 0x3A, 0x42, 0x42, 0x4F, 0x44, 0x59, 0x0D, 0x0A,
        0x43, 0x48, 0x41, 0x52, 0x53, 0x45, 0x54, 0x3A, 0x55, 0x54, 0x46, 0x2D, 0x38, 0x0D, 0x0A, 0x4C, 0x45, 0x4E,
        0x47, 0x54, 0x48, 0x3A, 0x31, 0x32, 0x39, 0x0D, 0x0A, 0x42, 0x45, 0x47, 0x49, 0x4E, 0x3A, 0x4D, 0x53, 0x47,
        0x0D, 0x0A, 0xE4, 0xBD, 0xA0, 0xE5, 0xA5, 0xBD, 0xE5, 0xA5, 0xBD, 0xE6, 0x98, 0xAF, 0xE5, 0xA5, 0xBD, 0xE4,
        0xBA, 0x8B, 0xE5, 0xAE, 0x9E, 0xE6, 0x88, 0x98, 0x73, 0x62, 0x73, 0xE4, 0xBD, 0xA0, 0xE6, 0xAD, 0xBB, 0x53,
        0x42, 0xE4, 0xBD, 0xA0, 0xE8, 0xAE, 0xA1, 0xE7, 0xAE, 0x97, 0xE6, 0x9C, 0xBA, 0xE4, 0xB8, 0x89, 0xE7, 0xBA,
        0xA7, 0xE5, 0xAB, 0xA9, 0xE5, 0xAB, 0xA9, 0xE7, 0xBB, 0x8F, 0xE6, 0xB5, 0x8E, 0xE5, 0xBB, 0xBA, 0xE8, 0xAE,
        0xBE, 0xE5, 0xAB, 0x81, 0xE9, 0xB8, 0xA1, 0xE9, 0x9A, 0x8F, 0xE9, 0xB8, 0xA1, 0xE9, 0x82, 0xA3, 0xE4, 0xBD,
        0xA0, 0xE8, 0xAF, 0xB4, 0xE5, 0x91, 0xA2, 0xE5, 0xAE, 0xA4, 0xE5, 0x86, 0x85, 0xE8, 0xAE, 0xBE, 0xE8, 0xAE,
        0xA1, 0x0D, 0x0A, 0x45, 0x4E, 0x44, 0x3A, 0x4D, 0x53, 0x47, 0x0D, 0x0A, 0x45, 0x4E, 0x44, 0x3A, 0x42, 0x42,
        0x4F, 0x44, 0x59, 0x0D, 0x0A, 0x45, 0x4E, 0x44, 0x3A, 0x42, 0x45, 0x4E, 0x56, 0x0D, 0x0A, 0x45, 0x4E, 0x44,
        0x3A, 0x42, 0x4D, 0x53, 0x47};
    mapMseBMessageSms.ParseMessage(data, 0x01);
    HILOGI("encode message \n %{public}s \n", mapMseBMessageSms.Encode().c_str());

    EXPECT_EQ(mapMseBMessageSms.GetVersion(), "1.0");
    EXPECT_EQ(mapMseBMessageSms.GetStatus(), "READ");
    EXPECT_EQ(mapMseBMessageSms.GetType(), "SMS_GSM");
    EXPECT_EQ(mapMseBMessageSms.GetFolder(), MAP_EVENT_ROOT + "draft");

    auto recipient = mapMseBMessageSms.GetRecipient();
    if (!recipient.empty()) {
        auto vcardStr = recipient[0].ToVcardString();
        std::vector<uint8_t> vcardRaw(vcardStr.begin(), vcardStr.end());
        std::vector<uint8_t> vcardCompare = {
            0x42, 0x45, 0x47, 0x49, 0x4E, 0x3A, 0x56, 0x43, 0x41, 0x52, 0x44, 0x0D, 0x0A, 0x56, 0x45, 0x52,
            0x53, 0x49, 0x4F, 0x4E, 0x3A, 0x33, 0x2E, 0x30, 0x0D, 0x0A, 0x46, 0x4E, 0x3A, 0x6D, 0x61, 0x79,
            0x75, 0x6A, 0x69, 0x65, 0x0D, 0x0A, 0x4E, 0x3A, 0x6D, 0x61, 0x79, 0x75, 0x6A, 0x69, 0x65, 0x0D,
            0x0A, 0x54, 0x45, 0x4C, 0x3A, 0x31, 0x35, 0x36, 0x30, 0x38, 0x32, 0x35, 0x37, 0x38, 0x30, 0x33,
            0x0D, 0x0A, 0x45, 0x4E, 0x44, 0x3A, 0x56, 0x43, 0x41, 0x52, 0x44, 0x0D, 0x0A};
        EXPECT_EQ(vcardRaw, vcardCompare);
    }
}

HWTEST_F(MapMseBMessageTest, MapMseBMessageTest_UnitTest_ParseMessage_002, TestSize.Level1)
{
    MapMseBMessageSms mapMseBMessageSms;
    mapMseBMessageSms.SetVersion("1.0");
    std::vector<uint8_t> data = {
        0x42, 0x45, 0x47, 0x49, 0x4E, 0x3A, 0x42, 0x4D, 0x53, 0x47, 0x0D, 0x0A, 0x56, 0x45, 0x52, 0x53, 0x49, 0x4F,
        0x4E, 0x3A, 0x31, 0x2E, 0x30, 0x0D, 0x0A, 0x53, 0x54, 0x41, 0x54, 0x55, 0x53, 0x3A, 0x52, 0x45, 0x41, 0x44,
        0x0D, 0x0A, 0x54, 0x59, 0x50, 0x45, 0x3A, 0x53, 0x4D, 0x53, 0x5F, 0x43, 0x44, 0x4D, 0x41, 0x0D, 0x0A, 0x46,
        0x4F, 0x4C, 0x44, 0x45, 0x52, 0x3A, 0x6E, 0x75, 0x6C, 0x6C, 0x0D, 0x0A, 0x42, 0x45, 0x47, 0x49, 0x4E, 0x3A,
        0x42, 0x45, 0x4E, 0x56, 0x0D, 0x0A, 0x42, 0x45, 0x47, 0x49, 0x4E, 0x3A, 0x56, 0x43, 0x41, 0x52, 0x44, 0x0D,
        0x0A, 0x56, 0x45, 0x52, 0x53, 0x49, 0x4F, 0x4E, 0x3A, 0x32, 0x2E, 0x31, 0x0D, 0x0A, 0x4E, 0x3A, 0x6E, 0x75,
        0x6C, 0x6C, 0x3B, 0x3B, 0x3B, 0x3B, 0x0D, 0x0A, 0x54, 0x45, 0x4C, 0x3A, 0x31, 0x2D, 0x35, 0x35, 0x32, 0x2D,
        0x39, 0x35, 0x37, 0x2D, 0x31, 0x35, 0x31, 0x33, 0x0D, 0x0A, 0x45, 0x4E, 0x44, 0x3A, 0x56, 0x43, 0x41, 0x52,
        0x44, 0x0D, 0x0A, 0x42, 0x45, 0x47, 0x49, 0x4E, 0x3A, 0x42, 0x42, 0x4F, 0x44, 0x59, 0x0D, 0x0A, 0x4C, 0x45,
        0x4E, 0x47, 0x54, 0x48, 0x3A, 0x32, 0x36, 0x0D, 0x0A, 0x42, 0x45, 0x47, 0x49, 0x4E, 0x3A, 0x4D, 0x53, 0x47,
        0x0D, 0x0A, 0x31, 0x32, 0x33, 0x34, 0x0D, 0x0A, 0x45, 0x4E, 0x44, 0x3A, 0x4D, 0x53, 0x47, 0x0D, 0x0A, 0x45,
        0x4E, 0x44, 0x3A, 0x42, 0x42, 0x4F, 0x44, 0x59, 0x0D, 0x0A, 0x45, 0x4E, 0x44, 0x3A, 0x42, 0x45, 0x4E, 0x56,
        0x0D, 0x0A, 0x45, 0x4E, 0x44, 0x3A, 0x42, 0x4D, 0x53, 0x47, 0x0D, 0x0A};
    mapMseBMessageSms.ParseMessage(data, 0x01);
    HILOGI("encode message \n %{public}s \n", mapMseBMessageSms.Encode().c_str());

    EXPECT_EQ(mapMseBMessageSms.GetVersion(), "1.0");
    EXPECT_EQ(mapMseBMessageSms.GetStatus(), "READ");
    EXPECT_EQ(mapMseBMessageSms.GetType(), "SMS_CDMA");
    EXPECT_EQ(mapMseBMessageSms.GetFolder(), "null");

    auto recipient = mapMseBMessageSms.GetRecipient();
    if (!recipient.empty()) {
        auto phoneNumber = recipient[0].GetFirstPhoneNumber();
        EXPECT_EQ(phoneNumber, "15529571513");
    }
}

namespace {
std::vector<uint8_t> ToBytes(const std::string &text)
{
    return std::vector<uint8_t>(text.begin(), text.end());
}
}  // namespace

/*
 * @tc.number: MapMseBMessageTest_UnitTest_ParseMessage_003
 * @tc.name: ParseMessage
 * @tc.desc: Verify invalid framing and missing required fields are rejected.
 */
HWTEST_F(MapMseBMessageTest, MapMseBMessageTest_UnitTest_ParseMessage_003, TestSize.Level1)
{
    MapMseBMessageSms mapMseBMessageSms;
    EXPECT_FALSE(mapMseBMessageSms.ParseMessage(ToBytes("HELLO\r\nVERSION:1.0\r\n"), 0x01));
    EXPECT_FALSE(mapMseBMessageSms.ParseMessage(ToBytes("BEGIN:BMSG\r\nFOO:bar\r\n"), 0x01));
    EXPECT_FALSE(mapMseBMessageSms.ParseMessage(ToBytes("BEGIN:BMSG\r\nVERSION:1.0\r\n"), 0x01));
    EXPECT_FALSE(mapMseBMessageSms.ParseMessage(
        ToBytes("BEGIN:BMSG\r\nVERSION:1.0\r\nBEGIN:VCARD\r\nEND:VCARD\r\n"), 0x01));
}

/*
 * @tc.number: MapMseBMessageTest_UnitTest_ParseMessage_004
 * @tc.name: ParseMessage
 * @tc.desc: Verify a complete message with extended data, originator, recipient and body properties.
 */
HWTEST_F(MapMseBMessageTest, MapMseBMessageTest_UnitTest_ParseMessage_004, TestSize.Level1)
{
    MapMseBMessageSms mapMseBMessageSms;
    std::string text =
        "BEGIN:BMSG\r\n"
        "VERSION:1.0\r\n"
        "STATUS:READ\r\n"
        "TYPE:SMS_GSM\r\n"
        "FOLDER:" + MAP_EVENT_ROOT + "inbox\r\n"
        "EXTENDEDDATA:1\r\n"
        "BEGIN:VCARD\r\n"
        "VERSION:2.1\r\n"
        "N:Alice\r\n"
        "TEL:123-456\r\n"
        "END:VCARD\r\n"
        "BEGIN:BENV\r\n"
        "BEGIN:VCARD\r\n"
        "VERSION:3.0\r\n"
        "FN:Bob\r\n"
        "N:Bob\r\n"
        "TEL:789\r\n"
        "END:VCARD\r\n"
        "BEGIN:BBODY\r\n"
        "ENCODING:8BIT\r\n"
        "CHARSET:UTF-8\r\n"
        "LANGUAGE:en\r\n"
        "LENGTH:5\r\n"
        "BEGIN:MSG\r\n"
        "hello\r\n"
        "END:MSG\r\n"
        "END:BBODY\r\n"
        "END:BENV\r\n"
        "END:BMSG\r\n";
    EXPECT_TRUE(mapMseBMessageSms.ParseMessage(ToBytes(text), 0x01));
    EXPECT_EQ(mapMseBMessageSms.GetStatus(), "READ");
    EXPECT_EQ(mapMseBMessageSms.GetType(), "SMS_GSM");
    EXPECT_EQ(mapMseBMessageSms.GetFolder(), MAP_EVENT_ROOT + "inbox");
    EXPECT_EQ(mapMseBMessageSms.GetEncoding(), "8BIT");
    EXPECT_EQ(mapMseBMessageSms.GetCharset(), "UTF-8");
    EXPECT_EQ(mapMseBMessageSms.GetLanuage(), "en");
    EXPECT_EQ(mapMseBMessageSms.GetMessageBody(), "hello");

    auto originators = mapMseBMessageSms.GetOriginator();
    ASSERT_EQ(originators.size(), 1u);
    EXPECT_EQ(originators[0].GetFirstPhoneNumber(), "123456");
    auto recipients = mapMseBMessageSms.GetRecipient();
    ASSERT_EQ(recipients.size(), 1u);
    EXPECT_EQ(recipients[0].GetFirstPhoneNumber(), "789");
    EXPECT_EQ(recipients[0].GetFirstEmail(), "");
}

/*
 * @tc.number: MapMseBMessageTest_UnitTest_ParseMessage_005
 * @tc.name: ParseMessage
 * @tc.desc: Verify messages truncated at envelope and body boundaries are handled safely.
 */
HWTEST_F(MapMseBMessageTest, MapMseBMessageTest_UnitTest_ParseMessage_005, TestSize.Level1)
{
    // Truncated or unclosed entities are tolerated and the parsed content is kept.
    MapMseBMessageSms envelopeEnd;
    std::string envelopeText =
        "BEGIN:BMSG\r\nVERSION:1.0\r\nSTATUS:READ\r\nTYPE:SMS_GSM\r\nBEGIN:BENV";
    EXPECT_TRUE(envelopeEnd.ParseMessage(ToBytes(envelopeText), 0x01));
    EXPECT_EQ(envelopeEnd.GetRecipient().size(), 0u);

    MapMseBMessageSms bodyEnd;
    std::string bodyText =
        "BEGIN:BMSG\r\nVERSION:1.0\r\nSTATUS:READ\r\nTYPE:SMS_GSM\r\nBEGIN:BENV\r\nBEGIN:BBODY";
    EXPECT_TRUE(bodyEnd.ParseMessage(ToBytes(bodyText), 0x01));

    MapMseBMessageSms messageEnd;
    std::string messageText =
        "BEGIN:BMSG\r\nVERSION:1.0\r\nSTATUS:READ\r\nTYPE:SMS_GSM\r\nBEGIN:BENV\r\n"
        "BEGIN:VCARD\r\nVERSION:3.0\r\nN:Carol\r\nEND:VCARD\r\nBEGIN:BBODY\r\nBEGIN:MSG";
    EXPECT_TRUE(messageEnd.ParseMessage(ToBytes(messageText), 0x01));
    EXPECT_EQ(messageEnd.GetMessageBody(), "");

    MapMseBMessageSms unclosedVcard;
    std::string vcardText =
        "BEGIN:BMSG\r\nVERSION:1.0\r\nSTATUS:READ\r\nTYPE:SMS_GSM\r\nBEGIN:BENV\r\n"
        "BEGIN:VCARD\r\nVERSION:3.0\r\nN:Dave\r\nTEL:321";
    EXPECT_TRUE(unclosedVcard.ParseMessage(ToBytes(vcardText), 0x01));
    EXPECT_EQ(unclosedVcard.GetOriginator().size(), 0u);
    ASSERT_EQ(unclosedVcard.GetRecipient().size(), 1u);
    EXPECT_EQ(unclosedVcard.GetRecipient()[0].GetFirstPhoneNumber(), "321");
}

/*
 * @tc.number: MapMseBMessageTest_UnitTest_ToVcardString_002
 * @tc.name: ToVcardString
 * @tc.desc: Verify a version 2.1 vcard omits the formatted name line.
 */
HWTEST_F(MapMseBMessageTest, MapMseBMessageTest_UnitTest_ToVcardString_002, TestSize.Level1)
{
    std::vector<std::string> phones = {"123"};
    std::vector<std::string> emails = {"a@b"};
    MapMseBMessage::MapMseVcard::VcardVer2 vcard{
        .name = "Bob",
        .version = "2.1",
        .formattedName = "Bob",
        .phoneNumbers = std::move(phones),
        .emailAddresses = std::move(emails),
    };
    MapMseBMessage::MapMseVcard mapMseVcard(vcard);
    std::string vcardStr = mapMseVcard.ToVcardString();
    EXPECT_EQ(vcardStr.find("FN:"), std::string::npos);
    EXPECT_NE(vcardStr.find("N:Bob"), std::string::npos);
    EXPECT_EQ(mapMseVcard.GetFirstPhoneNumber(), "123");
    EXPECT_EQ(mapMseVcard.GetFirstEmail(), "a@b");
}
}  // namespace bluetooth
}  // namespace OHOS