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
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "bluetooth_hid_device_info.h"
#include "bluetooth_hid_device_qos_parcel.h"
#include "bluetooth_hid_device_sdp_parcel.h"
#include "hid_device_data.h"
#include "hid_device_utils.h"
#include "../common/parcel_failure_injection.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Bluetooth {
namespace {
constexpr int32_t TEST_SUBCLASS_MOUSE = static_cast<int32_t>(Subclass::SUBCLASS_MOUSE);
// Mirrors HID_DEVICE_SDPSETTING_SIZE in bluetooth_hid_device_sdp_parcel.cpp.
constexpr uint32_t HID_SDP_SETTINGS_LIMIT = 2048;
constexpr int32_t TEST_INVALID_ENUM_VALUE = -1;
constexpr int32_t TEST_TOKEN_RATE = 0x64;
constexpr int32_t TEST_TOKEN_BUCKET_SIZE = 0xC8;
constexpr int32_t TEST_PEAK_BANDWIDTH = 0x12C;
constexpr int32_t TEST_LATENCY = 0x0A;
constexpr int32_t TEST_DELAY_VARIATION = 0x05;

void BuildHidSdp(BluetoothHidDeviceSdp &sdp)
{
    bluetooth::SdpSetting setting;
    setting.name_ = "hid-keyboard";
    setting.description_ = "test-description";
    setting.provider_ = "test-provider";
    setting.subclass_ = TEST_SUBCLASS_MOUSE;
    setting.sdpSettings_ = {0x01, 0x02};
    sdp = setting;
}

void BuildHidQos(BluetoothHidDeviceQos &qos)
{
    bluetooth::QosSetting setting;
    setting.serviceType_ = static_cast<int32_t>(ServiceType::SERVICE_BEST_EFFORT);
    setting.tokenRate_ = TEST_TOKEN_RATE;
    setting.tokenBucketSize_ = TEST_TOKEN_BUCKET_SIZE;
    setting.peakBandwidth_ = TEST_PEAK_BANDWIDTH;
    setting.latency_ = TEST_LATENCY;
    setting.delayVariation_ = TEST_DELAY_VARIATION;
    qos = setting;
}

void BuildSdpPrefix(Parcel &parcel, const std::string &name, const std::string &description,
    const std::string &provider, int32_t subclass)
{
    EXPECT_TRUE(parcel.WriteString(name));
    EXPECT_TRUE(parcel.WriteString(description));
    EXPECT_TRUE(parcel.WriteString(provider));
    EXPECT_TRUE(parcel.WriteInt32(subclass));
}
}  // namespace

class HidParcelCovTest : public testing::Test {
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
 * @tc.name: HidSdp_Marshalling_Roundtrip_001
 * @tc.desc: HID SDP 设置完整字段编组后应能原样解组，自赋值保持原值
 */
HWTEST_F(HidParcelCovTest, HidSdp_Marshalling_Roundtrip_001, TestSize.Level1)
{
    BluetoothHidDeviceSdp sdp;
    BuildHidSdp(sdp);
    bluetooth::SdpSetting &baseSelf = sdp;
    sdp = baseSelf;
    Parcel parcel;
    ASSERT_TRUE(sdp.Marshalling(parcel));
    std::unique_ptr<BluetoothHidDeviceSdp> restored(BluetoothHidDeviceSdp::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->name_, "hid-keyboard");
    EXPECT_EQ(restored->description_, "test-description");
    EXPECT_EQ(restored->provider_, "test-provider");
    EXPECT_EQ(restored->subclass_, TEST_SUBCLASS_MOUSE);
    EXPECT_EQ(restored->sdpSettings_, (std::vector<uint8_t>{0x01, 0x02}));
}

/**
 * @tc.name: HidSdp_Marshalling_WriteFailure_001
 * @tc.desc: HID SDP 任一字段写入失败时应立刻返回 false
 */
HWTEST_F(HidParcelCovTest, HidSdp_Marshalling_WriteFailure_001, TestSize.Level1)
{
    BluetoothHidDeviceSdp sdp;
    BuildHidSdp(sdp);
    ParcelFailureInjection::ExpectWriteFailureArms(sdp);
}

/**
 * @tc.name: HidSdp_Unmarshalling_FailureArms_001
 * @tc.desc: 截断、空字段、超长字段、非法子类与超限设置数都应被拒绝
 */
HWTEST_F(HidParcelCovTest, HidSdp_Unmarshalling_FailureArms_001, TestSize.Level1)
{
    BluetoothHidDeviceSdp sdp;
    BuildHidSdp(sdp);
    ParcelFailureInjection::ExpectReadFailureArms(sdp);

    const std::string validName = "name";
    const std::string validDescription = "description";
    const std::string validProvider = "provider";
    const std::string tooLong = std::string(MAX_NAME_SIZE + 1, 'a');
    Parcel emptyNameParcel;
    BuildSdpPrefix(emptyNameParcel, "", validDescription, validProvider, TEST_SUBCLASS_MOUSE);
    EXPECT_TRUE(emptyNameParcel.WriteUint32(0));
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothHidDeviceSdp>(emptyNameParcel);
    Parcel longNameParcel;
    BuildSdpPrefix(longNameParcel, tooLong, validDescription, validProvider, TEST_SUBCLASS_MOUSE);
    EXPECT_TRUE(longNameParcel.WriteUint32(0));
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothHidDeviceSdp>(longNameParcel);
    Parcel emptyDescriptionParcel;
    BuildSdpPrefix(emptyDescriptionParcel, validName, "", validProvider, TEST_SUBCLASS_MOUSE);
    EXPECT_TRUE(emptyDescriptionParcel.WriteUint32(0));
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothHidDeviceSdp>(emptyDescriptionParcel);
    Parcel longDescriptionParcel;
    BuildSdpPrefix(longDescriptionParcel, validName, tooLong, validProvider, TEST_SUBCLASS_MOUSE);
    EXPECT_TRUE(longDescriptionParcel.WriteUint32(0));
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothHidDeviceSdp>(longDescriptionParcel);
    Parcel emptyProviderParcel;
    BuildSdpPrefix(emptyProviderParcel, validName, validDescription, "", TEST_SUBCLASS_MOUSE);
    EXPECT_TRUE(emptyProviderParcel.WriteUint32(0));
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothHidDeviceSdp>(emptyProviderParcel);
    Parcel longProviderParcel;
    BuildSdpPrefix(longProviderParcel, validName, validDescription, tooLong, TEST_SUBCLASS_MOUSE);
    EXPECT_TRUE(longProviderParcel.WriteUint32(0));
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothHidDeviceSdp>(longProviderParcel);
    Parcel invalidSubclassParcel;
    BuildSdpPrefix(invalidSubclassParcel, validName, validDescription, validProvider, TEST_INVALID_ENUM_VALUE);
    EXPECT_TRUE(invalidSubclassParcel.WriteUint32(0));
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothHidDeviceSdp>(invalidSubclassParcel);
    BluetoothHidDeviceSdp oversizedSettings;
    BuildHidSdp(oversizedSettings);
    oversizedSettings.sdpSettings_.assign(HID_SDP_SETTINGS_LIMIT + 1, 0x01);
    Parcel oversizedSettingsParcel;
    ASSERT_TRUE(oversizedSettings.Marshalling(oversizedSettingsParcel));
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothHidDeviceSdp>(oversizedSettingsParcel);
}

/**
 * @tc.name: HidSdp_Boundary_LegalSettings_001
 * @tc.desc: SDP 设置数量等于上限时应能正常往返
 */
HWTEST_F(HidParcelCovTest, HidSdp_Boundary_LegalSettings_001, TestSize.Level1)
{
    BluetoothHidDeviceSdp sdp;
    BuildHidSdp(sdp);
    sdp.sdpSettings_.assign(HID_SDP_SETTINGS_LIMIT, 0x01);
    Parcel parcel;
    ASSERT_TRUE(sdp.Marshalling(parcel));
    std::unique_ptr<BluetoothHidDeviceSdp> restored(BluetoothHidDeviceSdp::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->sdpSettings_.size(), static_cast<size_t>(HID_SDP_SETTINGS_LIMIT));
}

/**
 * @tc.name: HidQos_Marshalling_Roundtrip_001
 * @tc.desc: HID QoS 设置完整字段编组后应能原样解组，自赋值保持原值
 */
HWTEST_F(HidParcelCovTest, HidQos_Marshalling_Roundtrip_001, TestSize.Level1)
{
    BluetoothHidDeviceQos qos;
    BuildHidQos(qos);
    bluetooth::QosSetting &baseSelf = qos;
    qos = baseSelf;
    Parcel parcel;
    ASSERT_TRUE(qos.Marshalling(parcel));
    std::unique_ptr<BluetoothHidDeviceQos> restored(BluetoothHidDeviceQos::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->serviceType_, static_cast<int32_t>(ServiceType::SERVICE_BEST_EFFORT));
    EXPECT_EQ(restored->tokenRate_, TEST_TOKEN_RATE);
    EXPECT_EQ(restored->tokenBucketSize_, TEST_TOKEN_BUCKET_SIZE);
    EXPECT_EQ(restored->peakBandwidth_, TEST_PEAK_BANDWIDTH);
    EXPECT_EQ(restored->latency_, TEST_LATENCY);
    EXPECT_EQ(restored->delayVariation_, TEST_DELAY_VARIATION);
}

/**
 * @tc.name: HidQos_Marshalling_FailureArms_001
 * @tc.desc: HID QoS 读写失败与非法服务类型都应被拒绝
 */
HWTEST_F(HidParcelCovTest, HidQos_Marshalling_FailureArms_001, TestSize.Level1)
{
    BluetoothHidDeviceQos qos;
    BuildHidQos(qos);
    ParcelFailureInjection::ExpectParcelFailureArms(qos);
    Parcel invalidServiceTypeParcel;
    EXPECT_TRUE(invalidServiceTypeParcel.WriteInt32(TEST_INVALID_ENUM_VALUE));
    EXPECT_TRUE(invalidServiceTypeParcel.WriteInt32(TEST_TOKEN_RATE));
    EXPECT_TRUE(invalidServiceTypeParcel.WriteInt32(TEST_TOKEN_BUCKET_SIZE));
    EXPECT_TRUE(invalidServiceTypeParcel.WriteInt32(TEST_PEAK_BANDWIDTH));
    EXPECT_TRUE(invalidServiceTypeParcel.WriteInt32(TEST_LATENCY));
    EXPECT_TRUE(invalidServiceTypeParcel.WriteInt32(TEST_DELAY_VARIATION));
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothHidDeviceQos>(invalidServiceTypeParcel);
}

/**
 * @tc.name: HidDeviceUtils_Validators_001
 * @tc.desc: HID 参数校验函数应接受合法枚举并拒绝未知取值
 */
HWTEST_F(HidParcelCovTest, HidDeviceUtils_Validators_001, TestSize.Level1)
{
    EXPECT_TRUE(IsValidSDPSettingParam("name", MAX_NAME_SIZE));
    EXPECT_TRUE(IsValidSDPSettingParam(std::string(MAX_NAME_SIZE, 'a'), MAX_NAME_SIZE));
    EXPECT_FALSE(IsValidSDPSettingParam("", MAX_NAME_SIZE));
    EXPECT_FALSE(IsValidSDPSettingParam(std::string(MAX_NAME_SIZE + 1, 'a'), MAX_NAME_SIZE));

    EXPECT_TRUE(IsValidServiceType(static_cast<int>(ServiceType::SERVICE_NO_TRAFFIC)));
    EXPECT_TRUE(IsValidServiceType(static_cast<int>(ServiceType::SERVICE_BEST_EFFORT)));
    EXPECT_TRUE(IsValidServiceType(static_cast<int>(ServiceType::SERVICE_GUARANTEED)));
    EXPECT_FALSE(IsValidServiceType(TEST_INVALID_ENUM_VALUE));

    EXPECT_TRUE(IsValidSubclass(static_cast<int>(Subclass::SUBCLASS_UNCATEGORIZED)));
    EXPECT_TRUE(IsValidSubclass(static_cast<int>(Subclass::SUBCLASS_JOYSTICK)));
    EXPECT_TRUE(IsValidSubclass(static_cast<int>(Subclass::SUBCLASS_GAMEPAD)));
    EXPECT_TRUE(IsValidSubclass(static_cast<int>(Subclass::SUBCLASS_REMOTE_CONTROL)));
    EXPECT_TRUE(IsValidSubclass(static_cast<int>(Subclass::SUBCLASS_SENSING_DEVICE)));
    EXPECT_TRUE(IsValidSubclass(static_cast<int>(Subclass::SUBCLASS_DIGITIZER_TABLET)));
    EXPECT_TRUE(IsValidSubclass(static_cast<int>(Subclass::SUBCLASS_CARD_READER)));
    EXPECT_TRUE(IsValidSubclass(static_cast<int>(Subclass::SUBCLASS_KEYBOARD)));
    EXPECT_TRUE(IsValidSubclass(static_cast<int>(Subclass::SUBCLASS_MOUSE)));
    EXPECT_TRUE(IsValidSubclass(static_cast<int>(Subclass::SUBCLASS_COMBO)));
    EXPECT_FALSE(IsValidSubclass(TEST_INVALID_ENUM_VALUE));

    EXPECT_TRUE(IsValidReportType(static_cast<int>(ReportType::REPORT_TYPE_INPUT)));
    EXPECT_TRUE(IsValidReportType(static_cast<int>(ReportType::REPORT_TYPE_OUTPUT)));
    EXPECT_TRUE(IsValidReportType(static_cast<int>(ReportType::REPORT_TYPE_FEATURE)));
    EXPECT_FALSE(IsValidReportType(TEST_INVALID_ENUM_VALUE));

    EXPECT_TRUE(IsValidErrorReason(static_cast<int>(ErrorReason::RSP_SUCCESS)));
    EXPECT_TRUE(IsValidErrorReason(static_cast<int>(ErrorReason::RSP_NOT_READY)));
    EXPECT_TRUE(IsValidErrorReason(static_cast<int>(ErrorReason::RSP_INVALID_REP_ID)));
    EXPECT_TRUE(IsValidErrorReason(static_cast<int>(ErrorReason::RSP_UNSUPPORTED_REQ)));
    EXPECT_TRUE(IsValidErrorReason(static_cast<int>(ErrorReason::INVALID_PARAM)));
    EXPECT_TRUE(IsValidErrorReason(static_cast<int>(ErrorReason::RSP_UNKNOWN)));
    EXPECT_FALSE(IsValidErrorReason(TEST_INVALID_ENUM_VALUE));
}

}  // namespace Bluetooth
}  // namespace OHOS
