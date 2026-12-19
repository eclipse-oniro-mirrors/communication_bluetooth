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

#include <memory>

#include <gtest/gtest.h>

#include "bluetooth_hfp_hf_call.h"
#include "bt_uuid.h"
#include "hands_free_unit_calls.h"
#include "../common/parcel_failure_injection.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Bluetooth {
namespace {
constexpr int32_t TEST_CALL_ID = 7;
constexpr long TEST_CREATION_TIME = 0x3039;
constexpr const char *TEST_DEVICE_ADDRESS = "11:22:33:44:55:66";
constexpr const char *TEST_CALL_NUMBER = "10086";
constexpr const char *TEST_CALL_UUID = "0000111E-0000-1000-8000-00805F9B34FB";

bluetooth::HandsFreeUnitCalls BuildCallSource()
{
    bluetooth::Uuid uuid = bluetooth::Uuid::ConvertFromString(TEST_CALL_UUID);
    return bluetooth::HandsFreeUnitCalls(TEST_DEVICE_ADDRESS, TEST_CALL_ID,
        bluetooth::HFP_CALL_STATE_ACTIVE, TEST_CALL_NUMBER, uuid, true, true, false, TEST_CREATION_TIME);
}
}  // namespace

class HfpHfParcelCovTest : public testing::Test {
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
 * @tc.name: HfpHfCall_Marshalling_Roundtrip_001
 * @tc.desc: HFP HF 通话信息完整字段编组后应能原样解组
 */
HWTEST_F(HfpHfParcelCovTest, HfpHfCall_Marshalling_Roundtrip_001, TestSize.Level1)
{
    bluetooth::HandsFreeUnitCalls source = BuildCallSource();
    BluetoothHfpHfCall call(source);
    Parcel parcel;
    ASSERT_TRUE(call.Marshalling(parcel));
    std::unique_ptr<BluetoothHfpHfCall> restored(BluetoothHfpHfCall::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->GetRemoteDevice(), TEST_DEVICE_ADDRESS);
    EXPECT_EQ(restored->GetId(), TEST_CALL_ID);
    EXPECT_EQ(restored->GetState(), bluetooth::HFP_CALL_STATE_ACTIVE);
    EXPECT_EQ(restored->GetNumber(), TEST_CALL_NUMBER);
    EXPECT_EQ(restored->GetUuid(), bluetooth::Uuid::ConvertFromString(TEST_CALL_UUID));
    EXPECT_TRUE(restored->IsMultiParty());
    EXPECT_TRUE(restored->IsOutgoing());
    EXPECT_FALSE(restored->IsInBandRing());
    EXPECT_EQ(restored->GetCreationTime(), TEST_CREATION_TIME);
}

/**
 * @tc.name: HfpHfCall_Marshalling_FailureArms_001
 * @tc.desc: HFP HF 通话信息读写任一字段失败时应返回 false
 */
HWTEST_F(HfpHfParcelCovTest, HfpHfCall_Marshalling_FailureArms_001, TestSize.Level1)
{
    bluetooth::HandsFreeUnitCalls source = BuildCallSource();
    BluetoothHfpHfCall call(source);
    ParcelFailureInjection::ExpectParcelFailureArms(call);
}

}  // namespace Bluetooth
}  // namespace OHOS
