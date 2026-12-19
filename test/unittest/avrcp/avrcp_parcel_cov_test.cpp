/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "bluetooth_avrcp_meItem.h"
#include "bluetooth_avrcp_mpItem.h"
#include "../common/parcel_failure_injection.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Bluetooth {
namespace {
constexpr uint8_t TEST_ME_ITEM_TYPE = 1;
constexpr uint64_t TEST_UID = 0x3039;
constexpr uint8_t TEST_ME_TYPE = 2;
constexpr uint8_t TEST_ME_PLAYABLE = 1;
constexpr uint8_t TEST_MP_ITEM_TYPE = 1;
constexpr uint16_t TEST_PLAYER_ID = 0x12;
constexpr uint8_t TEST_MAJOR_TYPE = 2;
constexpr uint32_t TEST_SUB_TYPE = 0x24;
constexpr uint8_t TEST_PLAY_STATUS = 1;
// Mirrors AVRCP_READ_FROM_PARCEL_COUNT_MAX in the AVRCP parcel sources; a media item keeps up
// to 65,535 attributes or value strings, so the oversized synthetic parcels raise the capacity
// limit of the Parcel to hold 65,536 elements.
constexpr uint32_t AVRCP_COUNT_LIMIT = 0xFFFF;
constexpr uint32_t AVRCP_OVERSIZED_COUNT = AVRCP_COUNT_LIMIT + 1;
constexpr uint32_t AVRCP_PARCEL_MAX_CAPACITY = 0x100000;
// The last field may end with 1-3 padding bytes; Parcel::SkipBytes does not fail when those
// padding bytes are missing, so such truncations can still be accepted.
constexpr size_t AVRCP_MP_TRAILING_PAD_BYTES = 3;

void BuildAvrcpMeItem(BluetoothAvrcpMeItem &item)
{
    item.itemType_ = TEST_ME_ITEM_TYPE;
    item.uid_ = TEST_UID;
    item.type_ = TEST_ME_TYPE;
    item.playable_ = TEST_ME_PLAYABLE;
    item.name_ = "media-element";
    item.attributes_ = {0x01, 0x02};
    item.values_ = {"value-a", "value-b"};
}

void BuildAvrcpMpItem(BluetoothAvrcpMpItem &item)
{
    item.avrcpMpItem_.itemType_ = TEST_MP_ITEM_TYPE;
    item.avrcpMpItem_.playerId_ = TEST_PLAYER_ID;
    item.avrcpMpItem_.majorType_ = TEST_MAJOR_TYPE;
    item.avrcpMpItem_.subType_ = TEST_SUB_TYPE;
    item.avrcpMpItem_.playStatus_ = TEST_PLAY_STATUS;
    item.avrcpMpItem_.features_ = {0x01, 0x02};
    item.avrcpMpItem_.name_ = "media-player";
}

void BuildMeItemPrefix(Parcel &parcel)
{
    EXPECT_TRUE(parcel.WriteUint8(TEST_ME_ITEM_TYPE));
    EXPECT_TRUE(parcel.WriteUint64(TEST_UID));
    EXPECT_TRUE(parcel.WriteUint8(TEST_ME_TYPE));
    EXPECT_TRUE(parcel.WriteUint8(TEST_ME_PLAYABLE));
    EXPECT_TRUE(parcel.WriteString("media-element"));
}

void BuildMpItemPrefix(Parcel &parcel)
{
    EXPECT_TRUE(parcel.WriteUint8(TEST_MP_ITEM_TYPE));
    EXPECT_TRUE(parcel.WriteUint16(TEST_PLAYER_ID));
    EXPECT_TRUE(parcel.WriteUint8(TEST_MAJOR_TYPE));
    EXPECT_TRUE(parcel.WriteUint32(TEST_SUB_TYPE));
    EXPECT_TRUE(parcel.WriteUint8(TEST_PLAY_STATUS));
}
}  // namespace

class AvrcpParcelCovTest : public testing::Test {
public:
    static void SetUpTestCase()
    {}
    static void TearDownTestCase()
    {}
    void SetUp() override
    {}
    void TearDown() override
    {}
};

/**
 * @tc.name: AvrcpMeItem_Marshalling_Roundtrip_001
 * @tc.desc: AVRCP 媒体元素完整字段编组后应能原样解组
 */
HWTEST_F(AvrcpParcelCovTest, AvrcpMeItem_Marshalling_Roundtrip_001, TestSize.Level1)
{
    BluetoothAvrcpMeItem item;
    BuildAvrcpMeItem(item);
    Parcel parcel;
    ASSERT_TRUE(item.Marshalling(parcel));
    std::unique_ptr<BluetoothAvrcpMeItem> restored(BluetoothAvrcpMeItem::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->itemType_, TEST_ME_ITEM_TYPE);
    EXPECT_EQ(restored->uid_, TEST_UID);
    EXPECT_EQ(restored->type_, TEST_ME_TYPE);
    EXPECT_EQ(restored->playable_, TEST_ME_PLAYABLE);
    EXPECT_EQ(restored->name_, "media-element");
    EXPECT_EQ(restored->attributes_, (std::vector<uint32_t>{0x01, 0x02}));
    EXPECT_EQ(restored->values_, (std::vector<std::string>{"value-a", "value-b"}));
}

/**
 * @tc.name: AvrcpMeItem_Marshalling_FailureArms_001
 * @tc.desc: AVRCP 媒体元素写入失败与截断数据都应被拒绝
 */
HWTEST_F(AvrcpParcelCovTest, AvrcpMeItem_Marshalling_FailureArms_001, TestSize.Level1)
{
    BluetoothAvrcpMeItem item;
    BuildAvrcpMeItem(item);
    ParcelFailureInjection::ExpectWriteFailureArms(item);
    ParcelFailureInjection::ExpectReadFailureArms(item);
}

/**
 * @tc.name: AvrcpMeItem_Unmarshalling_OversizedCounts_001
 * @tc.desc: AVRCP 媒体元素属性或取值数量超限时应在读完数据前拒绝整包
 */
HWTEST_F(AvrcpParcelCovTest, AvrcpMeItem_Unmarshalling_OversizedCounts_001, TestSize.Level1)
{
    Parcel attributeCountParcel;
    ASSERT_TRUE(attributeCountParcel.SetMaxCapacity(AVRCP_PARCEL_MAX_CAPACITY));
    BuildMeItemPrefix(attributeCountParcel);
    ASSERT_TRUE(attributeCountParcel.WriteUint32(AVRCP_OVERSIZED_COUNT));
    for (uint32_t index = 0; index < AVRCP_OVERSIZED_COUNT; ++index) {
        ASSERT_TRUE(attributeCountParcel.WriteUint32(1));
    }
    ASSERT_TRUE(attributeCountParcel.WriteUint32(0));
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothAvrcpMeItem>(attributeCountParcel);

    Parcel valueCountParcel;
    ASSERT_TRUE(valueCountParcel.SetMaxCapacity(AVRCP_PARCEL_MAX_CAPACITY));
    BuildMeItemPrefix(valueCountParcel);
    ASSERT_TRUE(valueCountParcel.WriteUint32(0));
    ASSERT_TRUE(valueCountParcel.WriteUint32(AVRCP_OVERSIZED_COUNT));
    for (uint32_t index = 0; index < AVRCP_OVERSIZED_COUNT; ++index) {
        ASSERT_TRUE(valueCountParcel.WriteString(""));
    }
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothAvrcpMeItem>(valueCountParcel);
}

/**
 * @tc.name: AvrcpMeItem_Boundary_LegalCounts_001
 * @tc.desc: AVRCP 媒体元素属性数量等于上限时应能正常往返
 */
HWTEST_F(AvrcpParcelCovTest, AvrcpMeItem_Boundary_LegalCounts_001, TestSize.Level1)
{
    BluetoothAvrcpMeItem item;
    BuildAvrcpMeItem(item);
    item.attributes_.assign(AVRCP_COUNT_LIMIT, 1);
    Parcel parcel;
    ASSERT_TRUE(parcel.SetMaxCapacity(AVRCP_PARCEL_MAX_CAPACITY));
    ASSERT_TRUE(item.Marshalling(parcel));
    std::unique_ptr<BluetoothAvrcpMeItem> restored(BluetoothAvrcpMeItem::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->attributes_.size(), static_cast<size_t>(AVRCP_COUNT_LIMIT));
    EXPECT_EQ(restored->values_.size(), 2U);

    BluetoothAvrcpMeItem valueItem;
    BuildAvrcpMeItem(valueItem);
    valueItem.values_.assign(AVRCP_COUNT_LIMIT, "v");
    Parcel valueParcel;
    ASSERT_TRUE(valueParcel.SetMaxCapacity(AVRCP_PARCEL_MAX_CAPACITY));
    ASSERT_TRUE(valueItem.Marshalling(valueParcel));
    std::unique_ptr<BluetoothAvrcpMeItem> valueRestored(BluetoothAvrcpMeItem::Unmarshalling(valueParcel));
    ASSERT_NE(valueRestored.get(), nullptr);
    EXPECT_EQ(valueRestored->values_.size(), static_cast<size_t>(AVRCP_COUNT_LIMIT));
}

/**
 * @tc.name: AvrcpMpItem_Marshalling_Roundtrip_001
 * @tc.desc: AVRCP 播放器条目完整字段编组后应能原样解组
 */
HWTEST_F(AvrcpParcelCovTest, AvrcpMpItem_Marshalling_Roundtrip_001, TestSize.Level1)
{
    BluetoothAvrcpMpItem item;
    BuildAvrcpMpItem(item);
    Parcel parcel;
    ASSERT_TRUE(item.Marshalling(parcel));
    std::unique_ptr<BluetoothAvrcpMpItem> restored(BluetoothAvrcpMpItem::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->avrcpMpItem_.itemType_, TEST_MP_ITEM_TYPE);
    EXPECT_EQ(restored->avrcpMpItem_.playerId_, TEST_PLAYER_ID);
    EXPECT_EQ(restored->avrcpMpItem_.majorType_, TEST_MAJOR_TYPE);
    EXPECT_EQ(restored->avrcpMpItem_.subType_, TEST_SUB_TYPE);
    EXPECT_EQ(restored->avrcpMpItem_.playStatus_, TEST_PLAY_STATUS);
    EXPECT_EQ(restored->avrcpMpItem_.features_, (std::vector<uint8_t>{0x01, 0x02}));
    EXPECT_EQ(restored->avrcpMpItem_.name_, "media-player");
}

/**
 * @tc.name: AvrcpMpItem_Marshalling_FailureArms_001
 * @tc.desc: AVRCP 播放器条目写入失败、截断与特性数量超限都应被拒绝
 */
HWTEST_F(AvrcpParcelCovTest, AvrcpMpItem_Marshalling_FailureArms_001, TestSize.Level1)
{
    BluetoothAvrcpMpItem item;
    BuildAvrcpMpItem(item);
    ParcelFailureInjection::ExpectWriteFailureArms(item);
    ParcelFailureInjection::ExpectReadFailureArms(item, AVRCP_MP_TRAILING_PAD_BYTES);
}

/**
 * @tc.name: AvrcpMpItem_Unmarshalling_OversizedCounts_001
 * @tc.desc: AVRCP 播放器条目特性数量超限时应在读完数据前拒绝整包
 */
HWTEST_F(AvrcpParcelCovTest, AvrcpMpItem_Unmarshalling_OversizedCounts_001, TestSize.Level1)
{
    Parcel featureCountParcel;
    ASSERT_TRUE(featureCountParcel.SetMaxCapacity(AVRCP_PARCEL_MAX_CAPACITY));
    BuildMpItemPrefix(featureCountParcel);
    ASSERT_TRUE(featureCountParcel.WriteUint32(AVRCP_OVERSIZED_COUNT));
    for (uint32_t index = 0; index < AVRCP_OVERSIZED_COUNT; ++index) {
        ASSERT_TRUE(featureCountParcel.WriteUint8(0));
    }
    ASSERT_TRUE(featureCountParcel.WriteString("media-player"));
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothAvrcpMpItem>(featureCountParcel);
}

/**
 * @tc.name: AvrcpMpItem_Boundary_LegalCounts_001
 * @tc.desc: AVRCP 播放器条目特性数量等于上限时应能正常往返
 */
HWTEST_F(AvrcpParcelCovTest, AvrcpMpItem_Boundary_LegalCounts_001, TestSize.Level1)
{
    BluetoothAvrcpMpItem item;
    BuildAvrcpMpItem(item);
    item.avrcpMpItem_.features_.assign(AVRCP_COUNT_LIMIT, 1);
    Parcel parcel;
    ASSERT_TRUE(parcel.SetMaxCapacity(AVRCP_PARCEL_MAX_CAPACITY));
    ASSERT_TRUE(item.Marshalling(parcel));
    std::unique_ptr<BluetoothAvrcpMpItem> restored(BluetoothAvrcpMpItem::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->avrcpMpItem_.features_.size(), static_cast<size_t>(AVRCP_COUNT_LIMIT));
    EXPECT_EQ(restored->avrcpMpItem_.name_, "media-player");
}

}  // namespace Bluetooth
}  // namespace OHOS
