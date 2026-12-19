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

#include "ble_parcel_fuzzer.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "bluetooth_ble_advertiser_data.h"
#include "bluetooth_ble_advertiser_settings.h"
#include "bluetooth_ble_scan_filter.h"
#include "bluetooth_ble_scan_result.h"
#include "bluetooth_ble_scan_settings.h"
#include "bt_uuid.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "message_parcel.h"
#include "parcel.h"
#include "raw_address.h"

namespace OHOS {
namespace Bluetooth {
namespace {
using bluetooth::RawAddress;
using bluetooth::Uuid;

constexpr size_t FUZZ_MIN_INPUT_LEN = 1;
constexpr size_t FUZZ_MAX_STRING_LEN = 32;
constexpr size_t FUZZ_MAX_VECTOR_LEN = 16;
constexpr int FUZZ_MAX_CONTAINER_ITEMS = 3;

std::string MakeString(FuzzedDataProvider &provider)
{
    return provider.ConsumeRandomLengthString(FUZZ_MAX_STRING_LEN);
}

Uuid MakeUuid(FuzzedDataProvider &provider)
{
    Uuid::UUID128Bit bytes {};
    std::vector<uint8_t> raw = provider.ConsumeBytes<uint8_t>(Uuid::UUID128_BYTES_TYPE);
    std::copy(raw.begin(), raw.end(), bytes.begin());
    return Uuid::ConvertFrom128Bits(bytes);
}

std::vector<uint8_t> MakeByteVector(FuzzedDataProvider &provider)
{
    size_t length = provider.ConsumeIntegralInRange<size_t>(0, FUZZ_MAX_VECTOR_LEN);
    return provider.ConsumeBytes<uint8_t>(length);
}

bool FeedRawParcel(Parcel &parcel, const uint8_t *data, size_t size)
{
    return parcel.WriteBuffer(const_cast<uint8_t *>(data), size);
}

// Feeds the raw fuzz bytes to one parcel object as if they came off the IPC wire. A successful
// parse is written back and parsed once more, so the write path sees values from the input.
template <typename T>
void DriveRawParcel(Parcel &parcel)
{
    if (!parcel.RewindRead(0)) {
        return;
    }
    T *parsed = T::Unmarshalling(parcel);
    if (parsed == nullptr) {
        return;
    }
    MessageParcel written;
    if (parsed->Marshalling(written) && written.RewindRead(0)) {
        T *reparsed = T::Unmarshalling(written);
        delete reparsed;
    }
    delete parsed;
}

// Builds an object through its public setters, then round trips it through Marshalling and
// Unmarshalling. This drives the write path with non-empty containers and legal values.
template <typename T, typename Fill>
void DrivePopulatedRoundTrip(FuzzedDataProvider &provider, Fill fill)
{
    T object;
    fill(provider, object);
    MessageParcel written;
    if (!object.Marshalling(written) || !written.RewindRead(0)) {
        return;
    }
    T *parsed = T::Unmarshalling(written);
    delete parsed;
}

void FillScanResult(FuzzedDataProvider &provider, BluetoothBleScanResult &result)
{
    result.SetPeripheralDevice(RawAddress(MakeString(provider)));
    result.SetAddressType(provider.ConsumeIntegral<uint8_t>());
    result.SetRawAddressType(provider.ConsumeIntegral<uint8_t>());
    result.SetRssi(provider.ConsumeIntegral<int8_t>());
    result.SetTxPowerLevel(provider.ConsumeIntegral<int8_t>());
    result.SetConnectable(provider.ConsumeBool());
    result.SetAdvertiseFlag(provider.ConsumeIntegral<uint8_t>());
    result.SetPayload(MakeString(provider));
    result.SetName(MakeString(provider));
    result.SetEventType(provider.ConsumeIntegral<uint16_t>());
    int count = provider.ConsumeIntegralInRange<int>(0, FUZZ_MAX_CONTAINER_ITEMS);
    for (int index = 0; index < count; ++index) {
        result.AddServiceUuid(MakeUuid(provider));
        result.AddManufacturerData(provider.ConsumeIntegral<uint16_t>(), MakeString(provider));
        result.AddServiceData(MakeUuid(provider), MakeString(provider));
        result.AddAdvertisingData(provider.ConsumeIntegral<uint8_t>(), MakeString(provider));
    }
    result.SetTimestamp(provider.ConsumeIntegral<uint16_t>());
}

void FillScanFilter(FuzzedDataProvider &provider, BluetoothBleScanFilter &filter)
{
    filter.deviceId_ = MakeString(provider);
    filter.addressType_ = provider.ConsumeIntegral<uint8_t>();
    filter.rawAddressType_ = provider.ConsumeIntegral<uint8_t>();
    filter.hasServiceUuid_ = provider.ConsumeBool();
    filter.serviceUuid_ = MakeUuid(provider);
    filter.hasServiceUuidMask_ = provider.ConsumeBool();
    filter.serviceUuidMask_ = MakeUuid(provider);
    filter.hasSolicitationUuid_ = provider.ConsumeBool();
    filter.serviceSolicitationUuid_ = MakeUuid(provider);
    filter.hasSolicitationUuidMask_ = provider.ConsumeBool();
    filter.serviceSolicitationUuidMask_ = MakeUuid(provider);
    filter.irk_ = MakeByteVector(provider);
    filter.name_ = MakeString(provider);
    filter.serviceData_ = MakeByteVector(provider);
    filter.serviceDataMask_ = MakeByteVector(provider);
    filter.manufacturerId_ = provider.ConsumeIntegral<uint16_t>();
    filter.manufactureData_ = MakeByteVector(provider);
    filter.manufactureDataMask_ = MakeByteVector(provider);
    filter.advIndReport_ = provider.ConsumeBool();
    filter.filterIndex_ = provider.ConsumeIntegral<uint8_t>();
    filter.rssiThreshold_ = provider.ConsumeIntegral<int32_t>();
    filter.hasRssiThreshold_ = provider.ConsumeBool();
}

void FillAdvertiserData(FuzzedDataProvider &provider, BluetoothBleAdvertiserData &data)
{
    data.SetAdvFlag(provider.ConsumeIntegral<uint8_t>());
    data.SetPayload(MakeString(provider));
    data.SetIncludeDeviceName(provider.ConsumeBool());
    data.SetAdvertiseName(MakeString(provider));
    data.SetIncludeTxPower(provider.ConsumeBool());
    int count = provider.ConsumeIntegralInRange<int>(0, FUZZ_MAX_CONTAINER_ITEMS);
    for (int index = 0; index < count; ++index) {
        data.AddServiceUuid(MakeUuid(provider));
        data.AddManufacturerData(provider.ConsumeIntegral<uint16_t>(), MakeString(provider));
        data.AddServiceData(MakeUuid(provider), MakeString(provider));
    }
}

void FillScanSettings(FuzzedDataProvider &provider, BluetoothBleScanSettings &settings)
{
    settings.SetReportDelay(provider.ConsumeIntegral<int64_t>());
    settings.SetScanMode(provider.ConsumeIntegral<int32_t>());
    settings.SetReportMode(provider.ConsumeIntegral<int32_t>());
    settings.SetLegacy(provider.ConsumeBool());
    settings.SetPhy(provider.ConsumeIntegral<int32_t>());
    settings.SetCallbackType(provider.ConsumeIntegral<uint8_t>());
    settings.SetSensitivityMode(provider.ConsumeIntegral<uint8_t>());
    settings.SetMatchTrackAdvType(provider.ConsumeIntegral<uint8_t>());
    settings.SetEnhanceMode(provider.ConsumeIntegral<int32_t>(), provider.ConsumeIntegral<int64_t>());
}

void FillAdvertiserSettings(FuzzedDataProvider &provider, BluetoothBleAdvertiserSettings &settings)
{
    std::array<uint8_t, RawAddress::BT_ADDRESS_BYTE_LEN> ownAddr {};
    std::vector<uint8_t> raw = provider.ConsumeBytes<uint8_t>(RawAddress::BT_ADDRESS_BYTE_LEN);
    std::copy(raw.begin(), raw.end(), ownAddr.begin());
    settings.SetConnectable(provider.ConsumeBool());
    settings.SetLegacyMode(provider.ConsumeBool());
    settings.SetInterval(provider.ConsumeIntegral<uint16_t>());
    settings.SetTxPower(provider.ConsumeIntegral<int8_t>());
    settings.SetPrimaryPhy(provider.ConsumeIntegral<int32_t>());
    settings.SetSecondaryPhy(provider.ConsumeIntegral<int32_t>());
    settings.SetOwnAddr(ownAddr);
    settings.SetOwnAddrType(provider.ConsumeIntegral<int8_t>());
}
}  // namespace

bool DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < FUZZ_MIN_INPUT_LEN) {
        return false;
    }
    MessageParcel raw;
    if (!FeedRawParcel(raw, data, size)) {
        return false;
    }
    DriveRawParcel<BluetoothBleScanResult>(raw);
    DriveRawParcel<BluetoothBleScanFilter>(raw);
    DriveRawParcel<BluetoothBleAdvertiserData>(raw);
    DriveRawParcel<BluetoothBleScanSettings>(raw);
    DriveRawParcel<BluetoothBleAdvertiserSettings>(raw);

    FuzzedDataProvider provider(data, size);
    DrivePopulatedRoundTrip<BluetoothBleScanResult>(provider, FillScanResult);
    DrivePopulatedRoundTrip<BluetoothBleScanFilter>(provider, FillScanFilter);
    DrivePopulatedRoundTrip<BluetoothBleAdvertiserData>(provider, FillAdvertiserData);
    DrivePopulatedRoundTrip<BluetoothBleScanSettings>(provider, FillScanSettings);
    DrivePopulatedRoundTrip<BluetoothBleAdvertiserSettings>(provider, FillAdvertiserSettings);
    return true;
}
}  // namespace Bluetooth
}  // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr) {
        return 0;
    }
    OHOS::Bluetooth::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}
