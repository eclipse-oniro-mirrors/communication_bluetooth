/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. All rights reserved.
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

#include "misc_parcel_fuzzer.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "bluetooth_bt_uuid.h"
#include "bluetooth_device_battery_info.h"
#include "bluetooth_gatt_characteristic_parcel.h"
#include "bluetooth_gatt_descriptor_parcel.h"
#include "bluetooth_gatt_device.h"
#include "bluetooth_gatt_rsp_context_parcel.h"
#include "bluetooth_gatt_service_parcel.h"
#include "bluetooth_hfp_hf_call.h"
#include "bluetooth_hid_device_qos_parcel.h"
#include "bluetooth_hid_device_sdp_parcel.h"
#include "bluetooth_oob_data_parcel.h"
#include "bluetooth_raw_address.h"
#include "bluetooth_remote_device_info.h"
#include "bluetooth_sensing_info.h"
#include "bluetooth_socket_coc.h"
#include "bluetooth_trust_pair_device.h"
#include "bt_uuid.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "gatt_data.h"
#include "hands_free_unit_calls.h"
#include "message_parcel.h"
#include "parcel.h"
#include "parcel_bt_uuid.h"
#include "raw_address.h"

namespace OHOS {
namespace Bluetooth {
namespace {
using bluetooth::RawAddress;
using bluetooth::Uuid;

constexpr size_t FUZZ_MIN_INPUT_LEN = 1;
constexpr size_t FUZZ_MAX_STRING_LEN = 24;
constexpr size_t FUZZ_MAX_VECTOR_LEN = 16;
constexpr size_t FUZZ_MAX_GATT_VALUE_LEN = 300;
constexpr int FUZZ_MAX_CONTAINER_ITEMS = 2;
constexpr int FUZZ_MAX_GATT_NESTING = 2;
constexpr int FUZZ_MAX_NESTED_ITEMS = 1;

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

std::vector<uint8_t> MakeByteVector(FuzzedDataProvider &provider, size_t maxLen)
{
    size_t length = provider.ConsumeIntegralInRange<size_t>(0, maxLen);
    return provider.ConsumeBytes<uint8_t>(length);
}

bool FeedRawParcel(Parcel &parcel, const uint8_t *data, size_t size)
{
    return parcel.WriteBuffer(const_cast<uint8_t *>(data), size);
}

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

template <typename T>
void DriveDefaultRoundTrip()
{
    T object;
    MessageParcel written;
    if (!object.Marshalling(written) || !written.RewindRead(0)) {
        return;
    }
    T *parsed = T::Unmarshalling(written);
    delete parsed;
}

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

void DriveParcelBtUuid(MessageParcel &parcel)
{
    if (!parcel.RewindRead(0)) {
        return;
    }
    Uuid uuid = ParcelBtUuid::ReadFromParcel(parcel);
    MessageParcel written;
    if (!ParcelBtUuid::WriteToParcel(written, uuid) || !written.RewindRead(0)) {
        return;
    }
    (void)ParcelBtUuid::ReadFromParcel(written);
}

void FillHidSdp(FuzzedDataProvider &provider, BluetoothHidDeviceSdp &sdp)
{
    sdp.name_ = MakeString(provider);
    sdp.description_ = MakeString(provider);
    sdp.provider_ = MakeString(provider);
    sdp.subclass_ = provider.ConsumeIntegral<int32_t>();
    sdp.sdpSettings_ = MakeByteVector(provider, FUZZ_MAX_VECTOR_LEN);
}

void FillHidQos(FuzzedDataProvider &provider, BluetoothHidDeviceQos &qos)
{
    qos.serviceType_ = provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_MAX_CONTAINER_ITEMS);
    qos.tokenRate_ = provider.ConsumeIntegral<int32_t>();
    qos.tokenBucketSize_ = provider.ConsumeIntegral<int32_t>();
    qos.peakBandwidth_ = provider.ConsumeIntegral<int32_t>();
    qos.latency_ = provider.ConsumeIntegral<int32_t>();
    qos.delayVariation_ = provider.ConsumeIntegral<int32_t>();
}

void FillSocketCoc(FuzzedDataProvider &provider, BluetoothSocketCocInfo &info)
{
    info.addr = MakeString(provider);
    info.minInterval = provider.ConsumeIntegral<int32_t>();
    info.maxInterval = provider.ConsumeIntegral<int32_t>();
    info.peripheralLatency = provider.ConsumeIntegral<int32_t>();
    info.supervisionTimeout = provider.ConsumeIntegral<int32_t>();
    info.minConnEventLen = provider.ConsumeIntegral<int32_t>();
    info.maxConnEventLen = provider.ConsumeIntegral<int32_t>();
}

void FillRemoteDeviceInfo(FuzzedDataProvider &provider, BluetoothRemoteDeviceInfo &info)
{
    info.vendorId_ = provider.ConsumeIntegral<uint16_t>();
    info.productId_ = provider.ConsumeIntegral<uint16_t>();
    info.modelId_ = MakeString(provider);
    info.customType_ = provider.ConsumeIntegral<int32_t>();
    info.deviceOfType_ = provider.ConsumeIntegral<uint8_t>();
    info.manufacturerData_ = MakeByteVector(provider, FUZZ_MAX_VECTOR_LEN);
}

void FillTrustPair(FuzzedDataProvider &provider, BluetoothTrustPairDevice &device)
{
    device.SetMacAddress(MakeString(provider));
    device.SetDeviceName(MakeString(provider));
    std::vector<std::string> uuids;
    int count = provider.ConsumeIntegralInRange<int>(0, FUZZ_MAX_CONTAINER_ITEMS);
    for (int index = 0; index < count; ++index) {
        uuids.push_back(MakeString(provider));
    }
    device.SetUuid(uuids);
    device.SetBluetoothClass(provider.ConsumeIntegral<int32_t>());
    device.SetToken(MakeByteVector(provider, FUZZ_MAX_VECTOR_LEN));
    device.SetSecureAdvertisingInfo(MakeByteVector(provider, FUZZ_MAX_VECTOR_LEN));
    device.SetProductId(MakeString(provider));
}

void FillOobData(FuzzedDataProvider &provider, BluetoothOobData &data)
{
    data.SetAddressWithType(MakeByteVector(provider, FUZZ_MAX_VECTOR_LEN));
    data.SetConfirmationHash(MakeByteVector(provider, FUZZ_MAX_VECTOR_LEN));
    data.SetRandomizerHash(MakeByteVector(provider, FUZZ_MAX_VECTOR_LEN));
    data.SetDeviceName(MakeString(provider));
    data.SetOobDataType(provider.ConsumeIntegral<uint8_t>());
    data.SetDeviceRole(provider.ConsumeIntegral<uint8_t>());
}

void FillRawAddress(FuzzedDataProvider &provider, BluetoothRawAddress &address)
{
    address.SetAddress(MakeString(provider));
    address.SetAddressType(provider.ConsumeIntegral<uint8_t>());
}

void FillBatteryInfo(FuzzedDataProvider &provider, BluetoothBatteryInfo &info)
{
    info.batteryLevel_ = provider.ConsumeIntegral<int32_t>();
    info.leftEarBatteryLevel_ = provider.ConsumeIntegral<int32_t>();
    info.leftEarChargeState_ = provider.ConsumeIntegral<int32_t>();
    info.rightEarBatteryLevel_ = provider.ConsumeIntegral<int32_t>();
    info.rightEarChargeState_ = provider.ConsumeIntegral<int32_t>();
    info.boxBatteryLevel_ = provider.ConsumeIntegral<int32_t>();
    info.boxChargeState_ = provider.ConsumeIntegral<int32_t>();
}

void FillValue(FuzzedDataProvider &provider, std::unique_ptr<uint8_t[]> &value, size_t &length)
{
    std::vector<uint8_t> bytes = MakeByteVector(provider, FUZZ_MAX_GATT_VALUE_LEN);
    if (bytes.empty()) {
        return;
    }
    value.reset(new uint8_t[bytes.size()]);
    std::copy(bytes.begin(), bytes.end(), value.get());
    length = bytes.size();
}

void FillDescriptor(FuzzedDataProvider &provider, bluetooth::Descriptor &descriptor)
{
    descriptor.handle_ = provider.ConsumeIntegral<uint16_t>();
    descriptor.permissions_ = provider.ConsumeIntegral<int32_t>();
    descriptor.uuid_ = MakeUuid(provider);
    FillValue(provider, descriptor.value_, descriptor.length_);
}

void FillCharacteristic(FuzzedDataProvider &provider, bluetooth::Characteristic &characteristic)
{
    characteristic.handle_ = provider.ConsumeIntegral<uint16_t>();
    characteristic.endHandle_ = provider.ConsumeIntegral<uint16_t>();
    characteristic.valueHandle_ = provider.ConsumeIntegral<uint16_t>();
    characteristic.properties_ = provider.ConsumeIntegral<int32_t>();
    characteristic.permissions_ = provider.ConsumeIntegral<int32_t>();
    characteristic.uuid_ = MakeUuid(provider);
    FillValue(provider, characteristic.value_, characteristic.length_);
    int count = provider.ConsumeIntegralInRange<int>(0, FUZZ_MAX_CONTAINER_ITEMS);
    for (int index = 0; index < count; ++index) {
        bluetooth::Descriptor descriptor;
        FillDescriptor(provider, descriptor);
        characteristic.descriptors_.push_back(std::move(descriptor));
    }
}

void FillServiceInner(FuzzedDataProvider &provider, bluetooth::Service &service, int depth)
{
    service.isPrimary_ = provider.ConsumeBool();
    service.handle_ = provider.ConsumeIntegral<uint16_t>();
    service.startHandle_ = provider.ConsumeIntegral<uint16_t>();
    service.endHandle_ = provider.ConsumeIntegral<uint16_t>();
    service.uuid_ = MakeUuid(provider);
    int count = provider.ConsumeIntegralInRange<int>(0, FUZZ_MAX_CONTAINER_ITEMS);
    for (int index = 0; index < count; ++index) {
        bluetooth::Characteristic characteristic;
        FillCharacteristic(provider, characteristic);
        service.characteristics_.push_back(std::move(characteristic));
    }
    if (depth >= FUZZ_MAX_GATT_NESTING) {
        return;
    }
    int nestedCount = provider.ConsumeIntegralInRange<int>(0, FUZZ_MAX_NESTED_ITEMS);
    for (int index = 0; index < nestedCount; ++index) {
        bluetooth::Service nested;
        FillServiceInner(provider, nested, depth + 1);
        service.includeServices_.push_back(std::move(nested));
    }
}

void FillGattService(FuzzedDataProvider &provider, BluetoothGattService &service)
{
    FillServiceInner(provider, service, 0);
}

void FillGattCharacteristic(FuzzedDataProvider &provider, BluetoothGattCharacteristic &characteristic)
{
    FillCharacteristic(provider, characteristic);
}

void FillGattDescriptor(FuzzedDataProvider &provider, BluetoothGattDescriptor &descriptor)
{
    FillDescriptor(provider, descriptor);
}

void FillGattDevice(FuzzedDataProvider &provider, BluetoothGattDevice &device)
{
    device.isEncryption_ = provider.ConsumeBool();
    device.transport_ = provider.ConsumeIntegral<uint8_t>();
    device.addressType_ = provider.ConsumeIntegral<uint8_t>();
    device.connectState_ = provider.ConsumeIntegral<int32_t>();
    device.addr_ = RawAddress(MakeString(provider));
}

void FillSensingInfo(FuzzedDataProvider &provider, BluetoothSensingInfo &info)
{
    info.addr_ = MakeString(provider);
    info.uuid_ = MakeString(provider);
    info.resourceId_ = provider.ConsumeIntegral<uint32_t>();
    info.pkgName_ = MakeString(provider);
    info.isServer_ = provider.ConsumeBool();
    info.interval_ = provider.ConsumeIntegral<uint16_t>();
    info.connectable_ = provider.ConsumeBool();
    info.payloadLen_ = provider.ConsumeIntegral<int32_t>();
    info.bussinessType_ = MakeString(provider);
    info.scanMode_ = provider.ConsumeIntegral<int32_t>();
    int count = provider.ConsumeIntegralInRange<int>(0, FUZZ_MAX_CONTAINER_ITEMS);
    for (int index = 0; index < count; ++index) {
        info.sensingArray_.push_back(MakeString(provider));
    }
}

void FillHfpHfCall(FuzzedDataProvider &provider, BluetoothHfpHfCall &call)
{
    Uuid uuid = MakeUuid(provider);
    bluetooth::HandsFreeUnitCalls source(MakeString(provider), provider.ConsumeIntegral<int32_t>(),
        provider.ConsumeIntegral<int32_t>(), MakeString(provider), uuid,
        provider.ConsumeBool(), provider.ConsumeBool(), provider.ConsumeBool(),
        provider.ConsumeIntegral<long>());
    static_cast<bluetooth::HandsFreeUnitCalls &>(call) = source;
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
    DriveRawParcel<BluetoothHidDeviceSdp>(raw);
    DriveRawParcel<BluetoothHidDeviceQos>(raw);
    DriveRawParcel<BluetoothSocketCocInfo>(raw);
    DriveRawParcel<BluetoothRemoteDeviceInfo>(raw);
    DriveRawParcel<BluetoothTrustPairDevice>(raw);
    DriveRawParcel<BluetoothOobData>(raw);
    DriveRawParcel<BluetoothGattRspContext>(raw);
    DriveRawParcel<BluetoothUuid>(raw);
    DriveRawParcel<BluetoothRawAddress>(raw);
    DriveRawParcel<BluetoothBatteryInfo>(raw);
    DriveRawParcel<BluetoothGattService>(raw);
    DriveRawParcel<BluetoothGattCharacteristic>(raw);
    DriveRawParcel<BluetoothGattDescriptor>(raw);
    DriveRawParcel<BluetoothGattDevice>(raw);
    DriveRawParcel<BluetoothSensingInfo>(raw);
    DriveRawParcel<BluetoothHfpHfCall>(raw);

    MessageParcel rawMessage;
    if (rawMessage.WriteBuffer(const_cast<uint8_t *>(data), size)) {
        DriveParcelBtUuid(rawMessage);
    }

    FuzzedDataProvider provider(data, size);
    DrivePopulatedRoundTrip<BluetoothHidDeviceSdp>(provider, FillHidSdp);
    DrivePopulatedRoundTrip<BluetoothHidDeviceQos>(provider, FillHidQos);
    DrivePopulatedRoundTrip<BluetoothSocketCocInfo>(provider, FillSocketCoc);
    DrivePopulatedRoundTrip<BluetoothRemoteDeviceInfo>(provider, FillRemoteDeviceInfo);
    DrivePopulatedRoundTrip<BluetoothTrustPairDevice>(provider, FillTrustPair);
    DrivePopulatedRoundTrip<BluetoothOobData>(provider, FillOobData);
    DrivePopulatedRoundTrip<BluetoothRawAddress>(provider, FillRawAddress);
    DrivePopulatedRoundTrip<BluetoothBatteryInfo>(provider, FillBatteryInfo);
    DrivePopulatedRoundTrip<BluetoothGattService>(provider, FillGattService);
    DrivePopulatedRoundTrip<BluetoothGattCharacteristic>(provider, FillGattCharacteristic);
    DrivePopulatedRoundTrip<BluetoothGattDescriptor>(provider, FillGattDescriptor);
    DrivePopulatedRoundTrip<BluetoothGattDevice>(provider, FillGattDevice);
    DrivePopulatedRoundTrip<BluetoothSensingInfo>(provider, FillSensingInfo);
    DrivePopulatedRoundTrip<BluetoothHfpHfCall>(provider, FillHfpHfCall);
    DriveDefaultRoundTrip<BluetoothUuid>();
    DriveDefaultRoundTrip<BluetoothGattRspContext>();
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
