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

#include "ble_parcel_data.h"
#include "bluetooth_ble_advertiser_data.h"
#include "bluetooth_ble_scan_filter.h"
#include "bluetooth_ble_scan_result.h"
#include "bluetooth_ble_scan_settings.h"
#include "bluetooth_oob_data_parcel.h"
#include "bluetooth_sensing_info.h"
#include "bluetooth_trust_pair_device.h"
#include "raw_address.h"
#include "bt_uuid.h"
#include "../common/parcel_failure_injection.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Bluetooth {
namespace {
constexpr int32_t TEST_ADDRESS_TYPE = 1;
constexpr int32_t TEST_RAW_ADDRESS_TYPE = 2;
constexpr uint16_t TEST_MANUFACTURER_ID = 0x12;
constexpr int32_t TEST_RSSI_THRESHOLD = -60;
constexpr uint8_t TEST_FILTER_INDEX = 3;
constexpr int32_t TEST_RSSI = -40;
constexpr int32_t TEST_TX_POWER_LEVEL = 5;
constexpr uint16_t TEST_EVENT_TYPE = 3;
constexpr uint8_t TEST_ADV_FLAG = 0x06;
constexpr uint8_t TEST_ADV_TYPE = 0x01;
constexpr uint8_t TEST_OOB_TYPE = bluetooth::P256;
constexpr uint8_t TEST_OOB_ROLE = bluetooth::DEVICE_ROLE_CENTRAL_ONLY;
constexpr int64_t TEST_ENHANCE_TIMEOUT = 0x1C2;
constexpr int64_t TEST_REPORT_DELAY = 0x78;
constexpr int32_t TEST_SCAN_MODE = 2;
constexpr int32_t TEST_REPORT_MODE = 1;
constexpr int32_t TEST_PHY = 1;
constexpr int32_t TEST_CALLBACK_TYPE = 2;
constexpr int32_t TEST_SENSITIVITY_MODE = 1;
constexpr int32_t TEST_MATCH_TRACK_ADV_TYPE = 0;
constexpr int32_t TEST_ENHANCE_MODE = 1;
constexpr uint32_t TEST_RESOURCE_ID = 0x12;
constexpr uint16_t TEST_INTERVAL = 0x20;
constexpr int32_t TEST_PAYLOAD_LEN = 0x30;
constexpr int32_t TEST_SENSING_SCAN_MODE = 1;
constexpr int32_t TEST_BLUETOOTH_CLASS = 0x12;
constexpr int32_t TEST_SENSING_ARRAY_COUNT = 2;
constexpr uint32_t TEST_SERVICE_DATA_UUID32 = 0x110A;
// Mirrors BLE_SCAN_READ_DATA_SIZE_MAX_LEN / BLE_ADV__SERVICE_READ_DATA_SIZE_MAX_LEN in the
// production parcel sources: container counts above this limit are rejected by the reader.
constexpr int32_t BLE_READ_DATA_SIZE_LIMIT = 0x400;
// The last field may end with 1-3 padding bytes; Parcel::SkipBytes does not fail when those
// padding bytes are missing, so such truncations can still be accepted.
constexpr size_t SCAN_RESULT_TRAILING_PAD_BYTES = 3;
constexpr size_t TRUST_PAIR_TRAILING_PAD_BYTES = 1;

void BuildScanFilter(BluetoothBleScanFilter &filter)
{
    bluetooth::Uuid uuid = bluetooth::Uuid::ConvertFromString("0000110A-0000-1000-8000-00805F9B34FB");
    bluetooth::Uuid mask = bluetooth::Uuid::ConvertFromString("FFFFFFFF-FFFF-FFFF-FFFF-FFFFFFFFFFFF");
    filter.SetDeviceId("11:22:33:44:55:66");
    filter.SetAddressType(TEST_ADDRESS_TYPE);
    filter.SetRawAddressType(TEST_RAW_ADDRESS_TYPE);
    filter.SetIrk({0x01, 0x02, 0x03});
    filter.SetName("scan-filter");
    filter.SetServiceUuid(uuid);
    filter.SetServiceUuidMask(mask);
    filter.SetServiceSolicitationUuid(uuid);
    filter.SetServiceSolicitationUuidMask(mask);
    filter.SetServiceData({0x0A, 0x0B});
    filter.SetServiceDataMask({0xFF, 0xFF});
    filter.SetManufacturerId(TEST_MANUFACTURER_ID);
    filter.SetManufactureData({0x0C, 0x0D});
    filter.SetManufactureDataMask({0xFF, 0xFF});
    filter.SetAdvIndReportFlag(true);
    filter.SetFilterIndex(TEST_FILTER_INDEX);
    filter.SetRssiThreshold(TEST_RSSI_THRESHOLD);
}

void BuildScanResult(BluetoothBleScanResult &result)
{
    bluetooth::Uuid uuid = bluetooth::Uuid::ConvertFromString("0000110A-0000-1000-8000-00805F9B34FB");
    result.SetPeripheralDevice(bluetooth::RawAddress("11:22:33:44:55:66"));
    result.AddServiceUuid(uuid);
    result.AddServiceData(bluetooth::Uuid::ConvertFrom32Bits(TEST_SERVICE_DATA_UUID32), "service-data");
    result.AddManufacturerData(TEST_MANUFACTURER_ID, "manufacturer-data");
    result.AddAdvertisingData(TEST_ADV_TYPE, "advertising-data");
    result.SetRssi(TEST_RSSI);
    result.SetTxPowerLevel(TEST_TX_POWER_LEVEL);
    result.SetConnectable(true);
    result.SetAdvertiseFlag(TEST_ADV_FLAG);
    result.SetPayload("scan-payload");
    result.SetName("scan-name");
    result.SetEventType(TEST_EVENT_TYPE);
    result.SetAddressType(TEST_ADDRESS_TYPE);
    result.SetRawAddressType(TEST_RAW_ADDRESS_TYPE);
}

void BuildAdvertiserData(BluetoothBleAdvertiserData &data)
{
    bluetooth::Uuid uuid = bluetooth::Uuid::ConvertFromString("0000110A-0000-1000-8000-00805F9B34FB");
    data.AddServiceUuid(uuid);
    data.AddServiceData(bluetooth::Uuid::ConvertFrom32Bits(TEST_SERVICE_DATA_UUID32), "advertiser-service-data");
    data.AddManufacturerData(TEST_MANUFACTURER_ID, "advertiser-manufacturer-data");
    data.SetAdvFlag(TEST_ADV_FLAG);
    data.SetPayload("advertiser-payload");
    data.SetIncludeDeviceName(true);
    data.SetAdvertiseName("advertiser-name");
    data.SetIncludeTxPower(true);
}

void BuildScanSettings(BluetoothBleScanSettings &settings)
{
    settings.SetReportDelay(TEST_REPORT_DELAY);
    settings.SetScanMode(TEST_SCAN_MODE);
    settings.SetReportMode(TEST_REPORT_MODE);
    settings.SetLegacy(true);
    settings.SetPhy(TEST_PHY);
    settings.SetCallbackType(TEST_CALLBACK_TYPE);
    settings.SetSensitivityMode(TEST_SENSITIVITY_MODE);
    settings.SetMatchTrackAdvType(TEST_MATCH_TRACK_ADV_TYPE);
    settings.SetEnhanceMode(TEST_ENHANCE_MODE, TEST_ENHANCE_TIMEOUT);
}

void BuildTrustPairDevice(BluetoothTrustPairDevice &device)
{
    device.SetMacAddress("11:22:33:44:55:66");
    device.SetDeviceName("trust-device");
    device.SetUuid({"uuid-a", "uuid-b"});
    device.SetBluetoothClass(TEST_BLUETOOTH_CLASS);
    device.SetToken({0x01, 0x02, 0x03});
    device.SetSecureAdvertisingInfo({0x04, 0x05});
    device.SetProductId("product-id");
}

void BuildOobData(BluetoothOobData &data)
{
    data.hasAddressWithType_ = true;
    data.addressWithType_ = {0x01, 0x02, 0x03};
    data.hasConfirmHash_ = true;
    data.confirmationHash_ = {0x04, 0x05};
    data.hasRandomHash_ = true;
    data.randomizerHash_ = {0x06, 0x07};
    data.hasDeviceName_ = true;
    data.deviceName_ = "oob-device";
    data.oobDataType_ = TEST_OOB_TYPE;
    data.deviceRole_ = TEST_OOB_ROLE;
}

void BuildSensingInfo(BluetoothSensingInfo &info)
{
    info.addr_ = "11:22:33:44:55:66";
    info.uuid_ = "0000110A-0000-1000-8000-00805F9B34FB";
    info.resourceId_ = TEST_RESOURCE_ID;
    info.pkgName_ = "sensing-package";
    info.isServer_ = true;
    info.interval_ = TEST_INTERVAL;
    info.connectable_ = true;
    info.payloadLen_ = TEST_PAYLOAD_LEN;
    info.bussinessType_ = "sensing-business";
    info.scanMode_ = TEST_SENSING_SCAN_MODE;
    info.sensingArray_ = {"sensing-a", "sensing-b"};
}

void BuildSensingPrefix(Parcel &parcel)
{
    EXPECT_TRUE(parcel.WriteString("11:22:33:44:55:66"));
    EXPECT_TRUE(parcel.WriteString("0000110A-0000-1000-8000-00805F9B34FB"));
    EXPECT_TRUE(parcel.WriteUint32(TEST_RESOURCE_ID));
    EXPECT_TRUE(parcel.WriteString("sensing-package"));
    EXPECT_TRUE(parcel.WriteBool(true));
    EXPECT_TRUE(parcel.WriteUint16(TEST_INTERVAL));
    EXPECT_TRUE(parcel.WriteBool(true));
    EXPECT_TRUE(parcel.WriteInt32(TEST_PAYLOAD_LEN));
    EXPECT_TRUE(parcel.WriteString("sensing-business"));
    EXPECT_TRUE(parcel.WriteInt32(TEST_SENSING_SCAN_MODE));
}

void BuildScanResultFixedTail(Parcel &parcel)
{
    EXPECT_TRUE(parcel.WriteString("11:22:33:44:55:66"));
    EXPECT_TRUE(parcel.WriteUint8(TEST_ADDRESS_TYPE));
    EXPECT_TRUE(parcel.WriteUint8(TEST_RAW_ADDRESS_TYPE));
    EXPECT_TRUE(parcel.WriteInt8(TEST_RSSI));
    EXPECT_TRUE(parcel.WriteBool(true));
    EXPECT_TRUE(parcel.WriteUint8(TEST_ADV_FLAG));
    EXPECT_TRUE(parcel.WriteString("scan-payload"));
    EXPECT_TRUE(parcel.WriteString("scan-name"));
    EXPECT_TRUE(parcel.WriteUint16(TEST_EVENT_TYPE));
    EXPECT_TRUE(parcel.WriteInt8(TEST_TX_POWER_LEVEL));
}

void BuildAdvertiserFixedTail(Parcel &parcel)
{
    EXPECT_TRUE(parcel.WriteUint8(TEST_ADV_FLAG));
    EXPECT_TRUE(parcel.WriteString("advertiser-payload"));
    EXPECT_TRUE(parcel.WriteBool(true));
    EXPECT_TRUE(parcel.WriteString("advertiser-name"));
    EXPECT_TRUE(parcel.WriteBool(true));
}

void WriteUuidBufferLoop(Parcel &parcel, int32_t count)
{
    uint8_t uuidBytes[bluetooth::Uuid::UUID128_BYTES_TYPE] = {0};
    for (int32_t index = 0; index < count; ++index) {
        EXPECT_TRUE(parcel.WriteBuffer(static_cast<void *>(uuidBytes), bluetooth::Uuid::UUID128_BYTES_TYPE));
    }
}

void BuildScanResultOversizedUuidParcel(Parcel &parcel)
{
    EXPECT_TRUE(parcel.WriteInt32(BLE_READ_DATA_SIZE_LIMIT + 1));
    WriteUuidBufferLoop(parcel, BLE_READ_DATA_SIZE_LIMIT + 1);
    EXPECT_TRUE(parcel.WriteInt32(0));
    EXPECT_TRUE(parcel.WriteInt32(0));
    BuildScanResultFixedTail(parcel);
    EXPECT_TRUE(parcel.WriteInt32(0));
}

void BuildScanResultOversizedManufacturerParcel(Parcel &parcel)
{
    EXPECT_TRUE(parcel.WriteInt32(0));
    EXPECT_TRUE(parcel.WriteInt32(BLE_READ_DATA_SIZE_LIMIT + 1));
    for (int32_t index = 0; index <= BLE_READ_DATA_SIZE_LIMIT; ++index) {
        EXPECT_TRUE(parcel.WriteUint16(TEST_MANUFACTURER_ID));
        EXPECT_TRUE(parcel.WriteString(""));
    }
    EXPECT_TRUE(parcel.WriteInt32(0));
    BuildScanResultFixedTail(parcel);
    EXPECT_TRUE(parcel.WriteInt32(0));
}

void BuildScanResultOversizedServiceDataParcel(Parcel &parcel)
{
    EXPECT_TRUE(parcel.WriteInt32(0));
    EXPECT_TRUE(parcel.WriteInt32(0));
    EXPECT_TRUE(parcel.WriteInt32(BLE_READ_DATA_SIZE_LIMIT + 1));
    for (int32_t index = 0; index <= BLE_READ_DATA_SIZE_LIMIT; ++index) {
        EXPECT_TRUE(parcel.WriteUint32(TEST_SERVICE_DATA_UUID32));
        EXPECT_TRUE(parcel.WriteString(""));
    }
    BuildScanResultFixedTail(parcel);
    EXPECT_TRUE(parcel.WriteInt32(0));
}

void BuildScanResultOversizedAdvertisingParcel(Parcel &parcel)
{
    EXPECT_TRUE(parcel.WriteInt32(0));
    EXPECT_TRUE(parcel.WriteInt32(0));
    EXPECT_TRUE(parcel.WriteInt32(0));
    BuildScanResultFixedTail(parcel);
    EXPECT_TRUE(parcel.WriteInt32(BLE_READ_DATA_SIZE_LIMIT + 1));
    for (int32_t index = 0; index <= BLE_READ_DATA_SIZE_LIMIT; ++index) {
        EXPECT_TRUE(parcel.WriteUint8(TEST_ADV_TYPE));
        EXPECT_TRUE(parcel.WriteString(""));
    }
}

void BuildAdvertiserOversizedUuidParcel(Parcel &parcel)
{
    EXPECT_TRUE(parcel.WriteInt32(BLE_READ_DATA_SIZE_LIMIT + 1));
    WriteUuidBufferLoop(parcel, BLE_READ_DATA_SIZE_LIMIT + 1);
    EXPECT_TRUE(parcel.WriteInt32(0));
    EXPECT_TRUE(parcel.WriteInt32(0));
    BuildAdvertiserFixedTail(parcel);
}

void BuildAdvertiserOversizedManufacturerParcel(Parcel &parcel)
{
    EXPECT_TRUE(parcel.WriteInt32(0));
    EXPECT_TRUE(parcel.WriteInt32(BLE_READ_DATA_SIZE_LIMIT + 1));
    for (int32_t index = 0; index <= BLE_READ_DATA_SIZE_LIMIT; ++index) {
        EXPECT_TRUE(parcel.WriteUint16(TEST_MANUFACTURER_ID));
        EXPECT_TRUE(parcel.WriteString(""));
    }
    EXPECT_TRUE(parcel.WriteInt32(0));
    BuildAdvertiserFixedTail(parcel);
}

void BuildAdvertiserOversizedServiceDataParcel(Parcel &parcel)
{
    EXPECT_TRUE(parcel.WriteInt32(0));
    EXPECT_TRUE(parcel.WriteInt32(0));
    EXPECT_TRUE(parcel.WriteInt32(BLE_READ_DATA_SIZE_LIMIT + 1));
    for (int32_t index = 0; index <= BLE_READ_DATA_SIZE_LIMIT; ++index) {
        EXPECT_TRUE(parcel.WriteUint32(TEST_SERVICE_DATA_UUID32));
        EXPECT_TRUE(parcel.WriteString(""));
    }
    BuildAdvertiserFixedTail(parcel);
}

void BuildTrustPairOversizedUuidParcel(Parcel &parcel)
{
    EXPECT_TRUE(parcel.WriteString("11:22:33:44:55:66"));
    EXPECT_TRUE(parcel.WriteString("trust-device"));
    EXPECT_TRUE(parcel.WriteInt32(TRUST_PAIR_DEVICE_SIZE_MAX + 1));
    for (int32_t index = 0; index <= TRUST_PAIR_DEVICE_SIZE_MAX; ++index) {
        EXPECT_TRUE(parcel.WriteString(""));
    }
    EXPECT_TRUE(parcel.WriteInt32(TEST_BLUETOOTH_CLASS));
    EXPECT_TRUE(parcel.WriteInt32(0));
    EXPECT_TRUE(parcel.WriteInt32(0));
    EXPECT_TRUE(parcel.WriteString("product-id"));
}

void BuildTrustPairOversizedTokenParcel(Parcel &parcel)
{
    EXPECT_TRUE(parcel.WriteString("11:22:33:44:55:66"));
    EXPECT_TRUE(parcel.WriteString("trust-device"));
    EXPECT_TRUE(parcel.WriteInt32(0));
    EXPECT_TRUE(parcel.WriteInt32(TEST_BLUETOOTH_CLASS));
    EXPECT_TRUE(parcel.WriteInt32(TRUST_PAIR_DEVICE_SIZE_MAX + 1));
    for (int32_t index = 0; index <= TRUST_PAIR_DEVICE_SIZE_MAX; ++index) {
        EXPECT_TRUE(parcel.WriteUint8(0));
    }
    EXPECT_TRUE(parcel.WriteInt32(0));
    EXPECT_TRUE(parcel.WriteString("product-id"));
}

void BuildTrustPairOversizedSecureAdvertisingParcel(Parcel &parcel)
{
    EXPECT_TRUE(parcel.WriteString("11:22:33:44:55:66"));
    EXPECT_TRUE(parcel.WriteString("trust-device"));
    EXPECT_TRUE(parcel.WriteInt32(0));
    EXPECT_TRUE(parcel.WriteInt32(TEST_BLUETOOTH_CLASS));
    EXPECT_TRUE(parcel.WriteInt32(0));
    EXPECT_TRUE(parcel.WriteInt32(TRUST_PAIR_DEVICE_SIZE_MAX + 1));
    for (int32_t index = 0; index <= TRUST_PAIR_DEVICE_SIZE_MAX; ++index) {
        EXPECT_TRUE(parcel.WriteUint8(0));
    }
    EXPECT_TRUE(parcel.WriteString("product-id"));
}
void BuildScanResultWithLegalCounts(BluetoothBleScanResult &result)
{
    result.SetPeripheralDevice(bluetooth::RawAddress("11:22:33:44:55:66"));
    for (int32_t index = 0; index < BLE_READ_DATA_SIZE_LIMIT; ++index) {
        result.AddServiceUuid(bluetooth::Uuid::ConvertFrom32Bits(static_cast<uint32_t>(index)));
        result.AddManufacturerData(static_cast<uint16_t>(index), "data");
        result.AddServiceData(bluetooth::Uuid::ConvertFrom32Bits(static_cast<uint32_t>(index)), "service");
    }
    result.SetRssi(TEST_RSSI);
    result.SetTxPowerLevel(TEST_TX_POWER_LEVEL);
    result.SetConnectable(true);
    result.SetAdvertiseFlag(TEST_ADV_FLAG);
    result.SetPayload("scan-payload");
    result.SetName("scan-name");
    result.SetEventType(TEST_EVENT_TYPE);
    result.SetAddressType(TEST_ADDRESS_TYPE);
    result.SetRawAddressType(TEST_RAW_ADDRESS_TYPE);
}

void BuildAdvertiserWithLegalCounts(BluetoothBleAdvertiserData &data)
{
    for (int32_t index = 0; index < BLE_READ_DATA_SIZE_LIMIT; ++index) {
        data.AddServiceUuid(bluetooth::Uuid::ConvertFrom32Bits(static_cast<uint32_t>(index)));
        data.AddManufacturerData(static_cast<uint16_t>(index), "data");
        data.AddServiceData(bluetooth::Uuid::ConvertFrom32Bits(static_cast<uint32_t>(index)), "service");
    }
    data.SetAdvFlag(TEST_ADV_FLAG);
    data.SetPayload("advertiser-payload");
    data.SetIncludeDeviceName(true);
    data.SetAdvertiseName("advertiser-name");
    data.SetIncludeTxPower(true);
}
}  // namespace

class BleParcelCovTest : public testing::Test {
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
 * @tc.name: BleScanFilter_Marshalling_Roundtrip_001
 * @tc.desc: 扫描过滤器完整字段编组后应能原样解组
 */
HWTEST_F(BleParcelCovTest, BleScanFilter_Marshalling_Roundtrip_001, TestSize.Level1)
{
    BluetoothBleScanFilter filter;
    BuildScanFilter(filter);
    Parcel parcel;
    ASSERT_TRUE(filter.Marshalling(parcel));
    std::unique_ptr<BluetoothBleScanFilter> restored(BluetoothBleScanFilter::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->GetDeviceId(), "11:22:33:44:55:66");
    EXPECT_EQ(restored->GetAddressType(), TEST_ADDRESS_TYPE);
    EXPECT_EQ(restored->GetRawAddressType(), TEST_RAW_ADDRESS_TYPE);
    EXPECT_EQ(restored->GetName(), "scan-filter");
    EXPECT_EQ(restored->GetIrk(), (std::vector<uint8_t>{0x01, 0x02, 0x03}));
    EXPECT_EQ(restored->GetServiceUuid(), filter.GetServiceUuid());
    EXPECT_EQ(restored->GetServiceUuidMask(), filter.GetServiceUuidMask());
    EXPECT_EQ(restored->GetServiceSolicitationUuid(), filter.GetServiceSolicitationUuid());
    EXPECT_EQ(restored->GetServiceSolicitationUuidMask(), filter.GetServiceSolicitationUuidMask());
    EXPECT_EQ(restored->GetServiceData(), (std::vector<uint8_t>{0x0A, 0x0B}));
    EXPECT_EQ(restored->GetServiceDataMask(), (std::vector<uint8_t>{0xFF, 0xFF}));
    EXPECT_EQ(restored->GetManufacturerId(), TEST_MANUFACTURER_ID);
    EXPECT_EQ(restored->GetManufactureData(), (std::vector<uint8_t>{0x0C, 0x0D}));
    EXPECT_EQ(restored->GetManufactureDataMask(), (std::vector<uint8_t>{0xFF, 0xFF}));
    EXPECT_TRUE(restored->GetAdvIndReportFlag());
    EXPECT_EQ(restored->GetFilterIndex(), TEST_FILTER_INDEX);
    EXPECT_EQ(restored->GetRssiThreshold(), TEST_RSSI_THRESHOLD);
    EXPECT_TRUE(*restored == filter);
}

/**
 * @tc.name: BleScanFilter_Marshalling_WriteFailure_001
 * @tc.desc: 任一字段写入失败时应立刻返回 false
 */
HWTEST_F(BleParcelCovTest, BleScanFilter_Marshalling_WriteFailure_001, TestSize.Level1)
{
    BluetoothBleScanFilter filter;
    BuildScanFilter(filter);
    ParcelFailureInjection::ExpectWriteFailureArms(filter);
}

/**
 * @tc.name: BleScanFilter_Unmarshalling_Truncated_001
 * @tc.desc: 任意长度截断的数据都应被拒绝
 */
HWTEST_F(BleParcelCovTest, BleScanFilter_Unmarshalling_Truncated_001, TestSize.Level1)
{
    BluetoothBleScanFilter filter;
    BuildScanFilter(filter);
    ParcelFailureInjection::ExpectReadFailureArms(filter);
}

/**
 * @tc.name: BleScanResult_Marshalling_Roundtrip_001
 * @tc.desc: 扫描结果完整字段编组后应能原样解组
 */
HWTEST_F(BleParcelCovTest, BleScanResult_Marshalling_Roundtrip_001, TestSize.Level1)
{
    BluetoothBleScanResult result;
    BuildScanResult(result);
    const bluetooth::Uuid uuid = bluetooth::Uuid::ConvertFromString("0000110A-0000-1000-8000-00805F9B34FB");
    Parcel parcel;
    ASSERT_TRUE(result.Marshalling(parcel));
    std::unique_ptr<BluetoothBleScanResult> restored(BluetoothBleScanResult::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->GetName(), "scan-name");
    EXPECT_EQ(restored->GetPayload(), "scan-payload");
    EXPECT_EQ(restored->GetAdvertiseFlag(), TEST_ADV_FLAG);
    EXPECT_EQ(restored->GetRssi(), TEST_RSSI);
    EXPECT_EQ(restored->GetTxPowerLevel(), TEST_TX_POWER_LEVEL);
    EXPECT_TRUE(restored->IsConnectable());
    EXPECT_EQ(restored->GetEventType(), TEST_EVENT_TYPE);
    EXPECT_EQ(restored->GetAddressType(), TEST_ADDRESS_TYPE);
    EXPECT_EQ(restored->GetRawAddressType(), TEST_RAW_ADDRESS_TYPE);
    EXPECT_EQ(restored->GetPeripheralDevice().GetAddress(), "11:22:33:44:55:66");
    ASSERT_EQ(restored->GetServiceUuids().size(), 1U);
    EXPECT_EQ(restored->GetServiceUuids().front(), uuid);
    ASSERT_EQ(restored->GetManufacturerData().size(), 1U);
    ASSERT_EQ(restored->GetServiceData().size(), 1U);
    ASSERT_EQ(restored->GetAdvertisingData().size(), 1U);
    EXPECT_EQ(restored->GetManufacturerData().begin()->first, TEST_MANUFACTURER_ID);
    EXPECT_EQ(restored->GetManufacturerData().begin()->second, "manufacturer-data");
    EXPECT_EQ(restored->GetServiceData().begin()->first,
        bluetooth::Uuid::ConvertFrom32Bits(TEST_SERVICE_DATA_UUID32));
    EXPECT_EQ(restored->GetServiceData().begin()->second, "service-data");
    EXPECT_EQ(restored->GetAdvertisingData().begin()->first, TEST_ADV_TYPE);
    EXPECT_EQ(restored->GetAdvertisingData().begin()->second, "advertising-data");
}

/**
 * @tc.name: BleScanResult_Marshalling_WriteFailure_001
 * @tc.desc: 任一字段写入失败时应立刻返回 false
 */
HWTEST_F(BleParcelCovTest, BleScanResult_Marshalling_WriteFailure_001, TestSize.Level1)
{
    BluetoothBleScanResult result;
    BuildScanResult(result);
    ParcelFailureInjection::ExpectWriteFailureArms(result);
}

/**
 * @tc.name: BleScanResult_Unmarshalling_Truncated_001
 * @tc.desc: 任意长度截断的数据都应被拒绝
 */
HWTEST_F(BleParcelCovTest, BleScanResult_Unmarshalling_Truncated_001, TestSize.Level1)
{
    BluetoothBleScanResult result;
    BuildScanResult(result);
    ParcelFailureInjection::ExpectReadFailureArms(result, SCAN_RESULT_TRAILING_PAD_BYTES);
}

/**
 * @tc.name: BleScanResult_Unmarshalling_OversizedCounts_001
 * @tc.desc: 容器长度超过上限时应拒绝整包
 */
HWTEST_F(BleParcelCovTest, BleScanResult_Unmarshalling_OversizedCounts_001, TestSize.Level1)
{
    Parcel uuidParcel;
    BuildScanResultOversizedUuidParcel(uuidParcel);
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothBleScanResult>(uuidParcel);
    Parcel manufacturerParcel;
    BuildScanResultOversizedManufacturerParcel(manufacturerParcel);
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothBleScanResult>(manufacturerParcel);
    Parcel serviceDataParcel;
    BuildScanResultOversizedServiceDataParcel(serviceDataParcel);
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothBleScanResult>(serviceDataParcel);
    Parcel advertisingParcel;
    BuildScanResultOversizedAdvertisingParcel(advertisingParcel);
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothBleScanResult>(advertisingParcel);
}

/**
 * @tc.name: BleScanResult_Boundary_LegalCounts_001
 * @tc.desc: 容器长度等于读取上限时应能正常解组
 */
HWTEST_F(BleParcelCovTest, BleScanResult_Boundary_LegalCounts_001, TestSize.Level1)
{
    BluetoothBleScanResult result;
    BuildScanResultWithLegalCounts(result);
    Parcel parcel;
    ASSERT_TRUE(result.Marshalling(parcel));
    std::unique_ptr<BluetoothBleScanResult> restored(BluetoothBleScanResult::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->GetServiceUuids().size(), static_cast<size_t>(BLE_READ_DATA_SIZE_LIMIT));
    EXPECT_EQ(restored->GetManufacturerData().size(), static_cast<size_t>(BLE_READ_DATA_SIZE_LIMIT));
    EXPECT_EQ(restored->GetServiceData().size(), static_cast<size_t>(BLE_READ_DATA_SIZE_LIMIT));

    Parcel advertisingParcel;
    EXPECT_TRUE(advertisingParcel.WriteInt32(0));
    EXPECT_TRUE(advertisingParcel.WriteInt32(0));
    EXPECT_TRUE(advertisingParcel.WriteInt32(0));
    BuildScanResultFixedTail(advertisingParcel);
    EXPECT_TRUE(advertisingParcel.WriteInt32(BLE_READ_DATA_SIZE_LIMIT));
    for (int32_t index = 0; index < BLE_READ_DATA_SIZE_LIMIT; ++index) {
        EXPECT_TRUE(advertisingParcel.WriteUint8(static_cast<uint8_t>(index)));
        EXPECT_TRUE(advertisingParcel.WriteString(""));
    }
    std::unique_ptr<BluetoothBleScanResult> advertisingRestored(
        BluetoothBleScanResult::Unmarshalling(advertisingParcel));
    ASSERT_NE(advertisingRestored.get(), nullptr);
    EXPECT_EQ(advertisingRestored->GetAdvertisingData().size(), 256U);
}

/**
 * @tc.name: BleAdvertiserData_Marshalling_Roundtrip_001
 * @tc.desc: 广播数据完整字段编组后应能原样解组
 */
HWTEST_F(BleParcelCovTest, BleAdvertiserData_Marshalling_Roundtrip_001, TestSize.Level1)
{
    BluetoothBleAdvertiserData data;
    BuildAdvertiserData(data);
    const bluetooth::Uuid uuid = bluetooth::Uuid::ConvertFromString("0000110A-0000-1000-8000-00805F9B34FB");
    Parcel parcel;
    ASSERT_TRUE(data.Marshalling(parcel));
    std::unique_ptr<BluetoothBleAdvertiserData> restored(BluetoothBleAdvertiserData::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->GetAdvFlag(), TEST_ADV_FLAG);
    EXPECT_EQ(restored->GetPayload(), "advertiser-payload");
    EXPECT_TRUE(restored->GetIncludeDeviceName());
    EXPECT_EQ(restored->GetAdvertiseName(), "advertiser-name");
    EXPECT_TRUE(restored->GetIncludeTxPower());
    ASSERT_EQ(restored->GetServiceUuids().size(), 1U);
    EXPECT_EQ(restored->GetServiceUuids().front(), uuid);
    ASSERT_EQ(restored->GetManufacturerData().size(), 1U);
    ASSERT_EQ(restored->GetServiceData().size(), 1U);
    EXPECT_EQ(restored->GetManufacturerData().begin()->first, TEST_MANUFACTURER_ID);
    EXPECT_EQ(restored->GetManufacturerData().begin()->second, "advertiser-manufacturer-data");
    EXPECT_EQ(restored->GetServiceData().begin()->first,
        bluetooth::Uuid::ConvertFrom32Bits(TEST_SERVICE_DATA_UUID32));
    EXPECT_EQ(restored->GetServiceData().begin()->second, "advertiser-service-data");
}

/**
 * @tc.name: BleAdvertiserData_Marshalling_WriteFailure_001
 * @tc.desc: 任一字段写入失败时应立刻返回 false
 */
HWTEST_F(BleParcelCovTest, BleAdvertiserData_Marshalling_WriteFailure_001, TestSize.Level1)
{
    BluetoothBleAdvertiserData data;
    BuildAdvertiserData(data);
    ParcelFailureInjection::ExpectWriteFailureArms(data);
}

/**
 * @tc.name: BleAdvertiserData_Unmarshalling_Truncated_001
 * @tc.desc: 任意长度截断的数据都应被拒绝
 */
HWTEST_F(BleParcelCovTest, BleAdvertiserData_Unmarshalling_Truncated_001, TestSize.Level1)
{
    BluetoothBleAdvertiserData data;
    BuildAdvertiserData(data);
    ParcelFailureInjection::ExpectReadFailureArms(data);
}

/**
 * @tc.name: BleAdvertiserData_Unmarshalling_OversizedCounts_001
 * @tc.desc: 容器长度超过上限时应拒绝整包
 */
HWTEST_F(BleParcelCovTest, BleAdvertiserData_Unmarshalling_OversizedCounts_001, TestSize.Level1)
{
    Parcel uuidParcel;
    BuildAdvertiserOversizedUuidParcel(uuidParcel);
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothBleAdvertiserData>(uuidParcel);
    Parcel manufacturerParcel;
    BuildAdvertiserOversizedManufacturerParcel(manufacturerParcel);
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothBleAdvertiserData>(manufacturerParcel);
    Parcel serviceDataParcel;
    BuildAdvertiserOversizedServiceDataParcel(serviceDataParcel);
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothBleAdvertiserData>(serviceDataParcel);
}

/**
 * @tc.name: BleAdvertiserData_Boundary_LegalCounts_001
 * @tc.desc: 容器长度等于读取上限时应能正常解组
 */
HWTEST_F(BleParcelCovTest, BleAdvertiserData_Boundary_LegalCounts_001, TestSize.Level1)
{
    BluetoothBleAdvertiserData data;
    BuildAdvertiserWithLegalCounts(data);
    Parcel parcel;
    ASSERT_TRUE(data.Marshalling(parcel));
    std::unique_ptr<BluetoothBleAdvertiserData> restored(BluetoothBleAdvertiserData::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->GetServiceUuids().size(), static_cast<size_t>(BLE_READ_DATA_SIZE_LIMIT));
    EXPECT_EQ(restored->GetManufacturerData().size(), static_cast<size_t>(BLE_READ_DATA_SIZE_LIMIT));
    EXPECT_EQ(restored->GetServiceData().size(), static_cast<size_t>(BLE_READ_DATA_SIZE_LIMIT));
}

/**
 * @tc.name: BleScanSettings_Marshalling_Roundtrip_001
 * @tc.desc: 扫描参数完整字段编组后应能原样解组
 */
HWTEST_F(BleParcelCovTest, BleScanSettings_Marshalling_Roundtrip_001, TestSize.Level1)
{
    BluetoothBleScanSettings settings;
    BuildScanSettings(settings);
    Parcel parcel;
    ASSERT_TRUE(settings.Marshalling(parcel));
    std::unique_ptr<BluetoothBleScanSettings> restored(BluetoothBleScanSettings::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->GetReportDelayMillisValue(), TEST_REPORT_DELAY);
    EXPECT_EQ(restored->GetScanMode(), TEST_SCAN_MODE);
    EXPECT_EQ(restored->GetReportMode(), TEST_REPORT_MODE);
    EXPECT_TRUE(restored->GetLegacy());
    EXPECT_EQ(restored->GetPhy(), TEST_PHY);
    EXPECT_EQ(restored->GetCallbackType(), TEST_CALLBACK_TYPE);
    EXPECT_EQ(restored->GetSensitivityMode(), TEST_SENSITIVITY_MODE);
    EXPECT_EQ(restored->GetMatchTrackAdvType(), TEST_MATCH_TRACK_ADV_TYPE);
    bluetooth::BleScanEnhanceMode enhanceMode = restored->GetEnhanceMode();
    EXPECT_EQ(enhanceMode.mode, TEST_ENHANCE_MODE);
    EXPECT_EQ(enhanceMode.timeout, TEST_ENHANCE_TIMEOUT);
}

/**
 * @tc.name: BleScanSettings_Marshalling_FailureArms_001
 * @tc.desc: 扫描参数读写失败时应返回 false
 */
HWTEST_F(BleParcelCovTest, BleScanSettings_Marshalling_FailureArms_001, TestSize.Level1)
{
    BluetoothBleScanSettings settings;
    BuildScanSettings(settings);
    ParcelFailureInjection::ExpectParcelFailureArms(settings);
}

/**
 * @tc.name: TrustPairDevice_Marshalling_Roundtrip_001
 * @tc.desc: 信任配对设备完整字段编组后应能原样解组
 */
HWTEST_F(BleParcelCovTest, TrustPairDevice_Marshalling_Roundtrip_001, TestSize.Level1)
{
    BluetoothTrustPairDevice device;
    BuildTrustPairDevice(device);
    Parcel parcel;
    ASSERT_TRUE(device.Marshalling(parcel));
    std::unique_ptr<BluetoothTrustPairDevice> restored(BluetoothTrustPairDevice::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->GetMacAddress(), "11:22:33:44:55:66");
    EXPECT_EQ(restored->GetDeviceName(), "trust-device");
    EXPECT_EQ(restored->GetUuid(), (std::vector<std::string>{"uuid-a", "uuid-b"}));
    EXPECT_EQ(restored->GetBluetoothClass(), TEST_BLUETOOTH_CLASS);
    EXPECT_EQ(restored->GetToken(), (std::vector<uint8_t>{0x01, 0x02, 0x03}));
    EXPECT_EQ(restored->GetSecureAdvertisingInfo(), (std::vector<uint8_t>{0x04, 0x05}));
    EXPECT_EQ(restored->GetProductId(), "product-id");
}

/**
 * @tc.name: TrustPairDevice_Marshalling_WriteFailure_001
 * @tc.desc: 任一字段写入失败时应立刻返回 false
 */
HWTEST_F(BleParcelCovTest, TrustPairDevice_Marshalling_WriteFailure_001, TestSize.Level1)
{
    BluetoothTrustPairDevice device;
    BuildTrustPairDevice(device);
    ParcelFailureInjection::ExpectWriteFailureArms(device);
}

/**
 * @tc.name: TrustPairDevice_Unmarshalling_Truncated_001
 * @tc.desc: 任意长度截断的数据都应被拒绝
 */
HWTEST_F(BleParcelCovTest, TrustPairDevice_Unmarshalling_Truncated_001, TestSize.Level1)
{
    BluetoothTrustPairDevice device;
    BuildTrustPairDevice(device);
    ParcelFailureInjection::ExpectReadFailureArms(device, TRUST_PAIR_TRAILING_PAD_BYTES);
}

/**
 * @tc.name: TrustPairDevice_Boundary_LegalSize_001
 * @tc.desc: 向量长度等于上限时应能正常往返
 */
HWTEST_F(BleParcelCovTest, TrustPairDevice_Boundary_LegalSize_001, TestSize.Level1)
{
    const std::vector<uint8_t> legalBytes(TRUST_PAIR_DEVICE_SIZE_MAX, 0x01);
    const std::vector<std::string> legalStrings(TRUST_PAIR_DEVICE_SIZE_MAX, "uuid");
    BluetoothTrustPairDevice device;
    BuildTrustPairDevice(device);
    device.SetUuid(legalStrings);
    device.SetToken(legalBytes);
    device.SetSecureAdvertisingInfo(legalBytes);
    Parcel parcel;
    ASSERT_TRUE(device.Marshalling(parcel));
    std::unique_ptr<BluetoothTrustPairDevice> restored(BluetoothTrustPairDevice::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->GetUuid().size(), TRUST_PAIR_DEVICE_SIZE_MAX);
    EXPECT_EQ(restored->GetToken().size(), TRUST_PAIR_DEVICE_SIZE_MAX);
    EXPECT_EQ(restored->GetSecureAdvertisingInfo().size(), TRUST_PAIR_DEVICE_SIZE_MAX);
}

/**
 * @tc.name: TrustPairDevice_Boundary_OversizedVectors_001
 * @tc.desc: 向量长度超过上限时编解码都应被拒绝
 */
HWTEST_F(BleParcelCovTest, TrustPairDevice_Boundary_OversizedVectors_001, TestSize.Level1)
{
    const std::vector<uint8_t> oversizedBytes(TRUST_PAIR_DEVICE_SIZE_MAX + 1, 0);
    const std::vector<std::string> oversizedStrings(TRUST_PAIR_DEVICE_SIZE_MAX + 1, "uuid");
    Parcel parcel;

    BluetoothTrustPairDevice oversizedToken;
    BuildTrustPairDevice(oversizedToken);
    oversizedToken.SetToken(oversizedBytes);
    EXPECT_FALSE(oversizedToken.Marshalling(parcel));

    BluetoothTrustPairDevice oversizedSecureAdvertising;
    BuildTrustPairDevice(oversizedSecureAdvertising);
    oversizedSecureAdvertising.SetSecureAdvertisingInfo(oversizedBytes);
    Parcel secureParcel;
    EXPECT_FALSE(oversizedSecureAdvertising.Marshalling(secureParcel));

    BluetoothTrustPairDevice oversizedUuid;
    BuildTrustPairDevice(oversizedUuid);
    oversizedUuid.SetUuid(oversizedStrings);
    Parcel uuidParcel;
    EXPECT_FALSE(oversizedUuid.Marshalling(uuidParcel));

    Parcel uuidReadParcel;
    BuildTrustPairOversizedUuidParcel(uuidReadParcel);
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothTrustPairDevice>(uuidReadParcel);
    Parcel tokenReadParcel;
    BuildTrustPairOversizedTokenParcel(tokenReadParcel);
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothTrustPairDevice>(tokenReadParcel);
    Parcel secureReadParcel;
    BuildTrustPairOversizedSecureAdvertisingParcel(secureReadParcel);
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothTrustPairDevice>(secureReadParcel);
}

/**
 * @tc.name: OobData_Marshalling_Roundtrip_001
 * @tc.desc: OOB 数据完整字段编组后应能原样解组
 */
HWTEST_F(BleParcelCovTest, OobData_Marshalling_Roundtrip_001, TestSize.Level1)
{
    BluetoothOobData data;
    BuildOobData(data);
    Parcel parcel;
    ASSERT_TRUE(data.Marshalling(parcel));
    std::unique_ptr<BluetoothOobData> restored(BluetoothOobData::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_TRUE(restored->hasAddressWithType_);
    EXPECT_EQ(restored->addressWithType_, (std::vector<uint8_t>{0x01, 0x02, 0x03}));
    EXPECT_TRUE(restored->hasConfirmHash_);
    EXPECT_EQ(restored->confirmationHash_, (std::vector<uint8_t>{0x04, 0x05}));
    EXPECT_TRUE(restored->hasRandomHash_);
    EXPECT_EQ(restored->randomizerHash_, (std::vector<uint8_t>{0x06, 0x07}));
    EXPECT_TRUE(restored->hasDeviceName_);
    EXPECT_EQ(restored->deviceName_, "oob-device");
    EXPECT_EQ(restored->oobDataType_, TEST_OOB_TYPE);
    EXPECT_EQ(restored->deviceRole_, TEST_OOB_ROLE);
}

/**
 * @tc.name: OobData_Marshalling_FailureArms_001
 * @tc.desc: OOB 数据读写失败时应返回 false
 */
HWTEST_F(BleParcelCovTest, OobData_Marshalling_FailureArms_001, TestSize.Level1)
{
    BluetoothOobData data;
    BuildOobData(data);
    ParcelFailureInjection::ExpectParcelFailureArms(data);
}

/**
 * @tc.name: SensingInfo_Marshalling_Roundtrip_001
 * @tc.desc: 感知信息完整字段编组后应能原样解组
 */
HWTEST_F(BleParcelCovTest, SensingInfo_Marshalling_Roundtrip_001, TestSize.Level1)
{
    BluetoothSensingInfo info;
    BuildSensingInfo(info);
    Parcel parcel;
    ASSERT_TRUE(info.Marshalling(parcel));
    std::unique_ptr<BluetoothSensingInfo> restored(BluetoothSensingInfo::Unmarshalling(parcel));
    ASSERT_NE(restored.get(), nullptr);
    EXPECT_EQ(restored->addr_, "11:22:33:44:55:66");
    EXPECT_EQ(restored->uuid_, "0000110A-0000-1000-8000-00805F9B34FB");
    EXPECT_EQ(restored->resourceId_, TEST_RESOURCE_ID);
    EXPECT_EQ(restored->pkgName_, "sensing-package");
    EXPECT_TRUE(restored->isServer_);
    EXPECT_EQ(restored->interval_, TEST_INTERVAL);
    EXPECT_TRUE(restored->connectable_);
    EXPECT_EQ(restored->payloadLen_, TEST_PAYLOAD_LEN);
    EXPECT_EQ(restored->bussinessType_, "sensing-business");
    EXPECT_EQ(restored->scanMode_, TEST_SENSING_SCAN_MODE);
    EXPECT_EQ(restored->sensingArray_, (std::vector<std::string>{"sensing-a", "sensing-b"}));
}

/**
 * @tc.name: SensingInfo_Marshalling_FailureArms_001
 * @tc.desc: 感知信息读写失败时应返回 false
 */
HWTEST_F(BleParcelCovTest, SensingInfo_Marshalling_FailureArms_001, TestSize.Level1)
{
    BluetoothSensingInfo info;
    BuildSensingInfo(info);
    ParcelFailureInjection::ExpectWriteFailureArms(info);
    // ReadStringVector is part of the tail of the object and accepts missing entries, so the
    // truncation sweep stays strict up to the array and lets the array bytes be dropped.
    BluetoothSensingInfo withoutArray;
    BuildSensingInfo(withoutArray);
    withoutArray.sensingArray_.clear();
    Parcel prefixParcel;
    ASSERT_TRUE(withoutArray.Marshalling(prefixParcel));
    Parcel fullParcel;
    ASSERT_TRUE(info.Marshalling(fullParcel));
    ASSERT_GT(fullParcel.GetDataSize(), prefixParcel.GetDataSize());
    // The array field is encoded as a 4-byte count followed by its entries; an empty array keeps
    // the count, so add it back to get the whole tail that may be dropped without a read failure.
    const size_t arrayTailBytes = fullParcel.GetDataSize() - prefixParcel.GetDataSize() + sizeof(int32_t);
    ParcelFailureInjection::ExpectReadFailureArms(info, arrayTailBytes);
}

/**
 * @tc.name: SensingInfo_Unmarshalling_InvalidArrayCount_001
 * @tc.desc: 数组长度非法或超过可读字节数时应拒绝整包
 */
HWTEST_F(BleParcelCovTest, SensingInfo_Unmarshalling_InvalidArrayCount_001, TestSize.Level1)
{
    Parcel negativeParcel;
    BuildSensingPrefix(negativeParcel);
    EXPECT_TRUE(negativeParcel.WriteInt32(-1));
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothSensingInfo>(negativeParcel);
    Parcel noDataParcel;
    BuildSensingPrefix(noDataParcel);
    EXPECT_TRUE(noDataParcel.WriteInt32(TEST_SENSING_ARRAY_COUNT));
    ParcelFailureInjection::ExpectUnmarshallingRejected<BluetoothSensingInfo>(noDataParcel);
}

}  // namespace Bluetooth
}  // namespace OHOS
