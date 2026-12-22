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

#include <gtest/gtest.h>

#include "bluetooth_opp_transfer_information.h"
#include "../common/parcel_failure_injection.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Bluetooth {
namespace {
constexpr int32_t TEST_TRANSFER_ID = 7;
constexpr int32_t TEST_DIRECTION = 1;
constexpr int32_t TEST_STATUS = 2;
constexpr int32_t TEST_RESULT = 3;
constexpr int32_t TEST_CURRENT_COUNT = 4;
constexpr int32_t TEST_TOTAL_COUNT = 5;
constexpr int32_t TEST_FILE_FD = 7;
constexpr uint64_t TEST_TIME_STAMP = 0x3039;
constexpr uint64_t TEST_CURRENT_BYTES = 0x100;
constexpr uint64_t TEST_TOTAL_BYTES = 0x1000;
constexpr int64_t TEST_FILE_SIZE = 0x2000;
constexpr const char *TEST_FILE_NAME = "transfer.txt";
constexpr const char *TEST_FILE_PATH = "/data/transfer.txt";
constexpr const char *TEST_FILE_TYPE = "text/plain";
constexpr const char *TEST_DEVICE_NAME = "peer-device";
constexpr const char *TEST_DEVICE_ADDRESS = "11:22:33:44:55:66";

void BuildTransferInformation(BluetoothIOppTransferInformation &info)
{
    info.SetId(TEST_TRANSFER_ID);
    info.SetFileName(TEST_FILE_NAME);
    info.SetFilePath(TEST_FILE_PATH);
    info.SetFileType(TEST_FILE_TYPE);
    info.SetDeviceName(TEST_DEVICE_NAME);
    info.SetDeviceAddress(TEST_DEVICE_ADDRESS);
    info.SetDirection(TEST_DIRECTION);
    info.SetStatus(TEST_STATUS);
    info.SetResult(TEST_RESULT);
    info.SetTimeStamp(TEST_TIME_STAMP);
    info.SetCurrentBytes(TEST_CURRENT_BYTES);
    info.SetTotalBytes(TEST_TOTAL_BYTES);
    info.SetCurrentCount(TEST_CURRENT_COUNT);
    info.SetTotalCount(TEST_TOTAL_COUNT);
}
}  // namespace

class OppTransferParcelCovTest : public testing::Test {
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
 * @tc.name: OppTransferInformation_Marshalling_Roundtrip_001
 * @tc.desc: OPP 传输信息完整字段编组后应能原样解组
 */
HWTEST_F(OppTransferParcelCovTest, OppTransferInformation_Marshalling_Roundtrip_001, TestSize.Level1)
{
    BluetoothIOppTransferInformation info;
    BuildTransferInformation(info);
    Parcel parcel;
    ASSERT_TRUE(info.Marshalling(parcel));
    std::unique_ptr<BluetoothIOppTransferInformation> restored(
        BluetoothIOppTransferInformation::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->GetId(), TEST_TRANSFER_ID);
    EXPECT_EQ(restored->GetFileName(), TEST_FILE_NAME);
    EXPECT_EQ(restored->GetFilePath(), TEST_FILE_PATH);
    EXPECT_EQ(restored->GetFileType(), TEST_FILE_TYPE);
    EXPECT_EQ(restored->GetDeviceName(), TEST_DEVICE_NAME);
    EXPECT_EQ(restored->GetDeviceAddress(), TEST_DEVICE_ADDRESS);
    EXPECT_EQ(restored->GetDirection(), TEST_DIRECTION);
    EXPECT_EQ(restored->GetStatus(), TEST_STATUS);
    EXPECT_EQ(restored->GetResult(), TEST_RESULT);
    EXPECT_EQ(restored->GetTimeStamp(), TEST_TIME_STAMP);
    EXPECT_EQ(restored->GetCurrentBytes(), TEST_CURRENT_BYTES);
    EXPECT_EQ(restored->GetTotalBytes(), TEST_TOTAL_BYTES);
    EXPECT_EQ(restored->GetCurrentCount(), TEST_CURRENT_COUNT);
    EXPECT_EQ(restored->GetTotalCount(), TEST_TOTAL_COUNT);
}

/**
 * @tc.name: OppTransferInformation_Marshalling_FailureArms_001
 * @tc.desc: OPP 传输信息读写任一字段失败时应返回 false
 */
HWTEST_F(OppTransferParcelCovTest, OppTransferInformation_Marshalling_FailureArms_001, TestSize.Level1)
{
    BluetoothIOppTransferInformation info;
    BuildTransferInformation(info);
    ParcelFailureInjection::ExpectParcelFailureArms(info);
}

/**
 * @tc.name: OppTransferFileHolder_Marshalling_RoundtripAndFailure_001
 * @tc.desc: OPP 文件句柄信息应能原样解组，读写失败时返回 false
 */
HWTEST_F(OppTransferParcelCovTest, OppTransferFileHolder_Marshalling_RoundtripAndFailure_001, TestSize.Level1)
{
    BluetoothIOppTransferFileHolder holder(TEST_FILE_PATH, TEST_FILE_SIZE, TEST_FILE_FD);
    Parcel parcel;
    ASSERT_TRUE(holder.Marshalling(parcel));
    std::unique_ptr<BluetoothIOppTransferFileHolder> restored(
        BluetoothIOppTransferFileHolder::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->GetFilePath(), TEST_FILE_PATH);
    EXPECT_EQ(restored->GetFileSize(), TEST_FILE_SIZE);
    EXPECT_EQ(restored->GetFileFd(), TEST_FILE_FD);
    ParcelFailureInjection::ExpectParcelFailureArms(holder);
}

}  // namespace Bluetooth
}  // namespace OHOS
