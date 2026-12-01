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

#include "ble_fuzz_helpers.h"

#include <array>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "ble_service_data.h"
#include "bluetooth_ble_advertiser_data.h"
#include "bluetooth_ble_advertiser_server.h"
#include "bluetooth_ble_advertiser_settings.h"
#include "bluetooth_ble_advertiser_stub.h"
#include "bluetooth_ble_central_manager_stub.h"
#include "bluetooth_ble_scan_filter.h"
#include "bluetooth_ble_scan_settings.h"
#include "bluetooth_bt_uuid.h"
#include "bluetooth_log.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "message_parcel.h"
#include "message_option.h"
#include "raw_address.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {

using bluetooth::Uuid;

namespace {
constexpr size_t MAX_BYTES_LEN = 32;
constexpr size_t MAX_STRING_LEN = 32;
constexpr size_t MAX_NAME_LEN = 40;
constexpr size_t MAX_PID_COUNT = 8;
constexpr size_t MAX_SCAN_FILTERS = 4;
constexpr size_t MAX_ADV_FIELDS = 8;
constexpr size_t MAX_ADV_PACKET_LEN = 1650;
constexpr uint8_t BLE_ADV_OP_COUNT = 12;
constexpr uint8_t BLE_CENTRAL_OP_COUNT = 18;
constexpr uint8_t BLE_OPS_PER_INPUT = 3;
constexpr uint8_t ADV_TYPE_MANUFACTURER_DATA = 0xFF;
constexpr uint8_t ADV_TYPE_PADDING = 0x12;  // Slave Connection Interval Range: ignored by the parser

// Every field is well formed: [len >= 1][type][data]. The minimum data lengths keep the parser away from
// the shapes in which it reads past the end of the buffer (FLAG/TX_PWR with no data, APPEARANCE with one byte).
struct AdvTypeSpec {
    uint8_t type;
    size_t align;
    size_t minData;
    size_t extraCount;
    size_t extraStep;
};

const AdvTypeSpec ADV_TYPE_TABLE[] = {
    { bluetooth::BLE_AD_TYPE_FLAG, 1, 1, 4, 1 },
    { bluetooth::BLE_AD_TYPE_TX_PWR, 1, 1, 4, 1 },
    { bluetooth::BLE_AD_TYPE_APPEARANCE, 2, 2, 4, 1 },
    { bluetooth::BLE_AD_TYPE_16SRV_CMPL, 2, 2, 4, 2 },
    { bluetooth::BLE_AD_TYPE_16SRV_PART, 2, 2, 4, 2 },
    { bluetooth::BLE_AD_TYPE_32SRV_CMPL, 4, 4, 2, 4 },
    { bluetooth::BLE_AD_TYPE_32SRV_PART, 4, 4, 2, 4 },
    { bluetooth::BLE_AD_TYPE_128SRV_CMPL, 1, 16, 1, 0 },
    { bluetooth::BLE_AD_TYPE_128SRV_PART, 1, 16, 1, 0 },
    { bluetooth::BLE_AD_TYPE_NAME_CMPL, 1, 1, 27, 1 },
    { bluetooth::BLE_AD_TYPE_NAME_SHORT, 1, 1, 27, 1 },
    { bluetooth::BLE_AD_TYPE_SERVICE_DATA, 2, 2, 9, 1 },
    { bluetooth::BLE_AD_TYPE_32SERVICE_DATA, 4, 4, 9, 1 },
    { bluetooth::BLE_AD_TYPE_128SERVICE_DATA, 1, 16, 9, 1 },
    { ADV_TYPE_MANUFACTURER_DATA, 1, 3, 17, 1 },  // longer than the 2-byte id so the map branch is taken
    { bluetooth::BLE_AD_TYPE_SOL_SRV_UUID, 1, 0, 9, 1 },  // not handled by the parser: default branch
};
constexpr size_t ADV_TYPE_COUNT = sizeof(ADV_TYPE_TABLE) / sizeof(ADV_TYPE_TABLE[0]);

Uuid PickUuid(FuzzedDataProvider &provider)
{
    uint8_t width = provider.ConsumeIntegral<uint8_t>() % 3;
    if (width == 0) {
        return Uuid::ConvertFrom16Bits(provider.ConsumeIntegral<uint16_t>());
    }
    if (width == 1) {
        return Uuid::ConvertFrom32Bits(provider.ConsumeIntegral<uint32_t>());
    }
    Uuid::UUID128Bit bytes {};
    for (size_t i = 0; i < bytes.size(); i++) {
        bytes[i] = provider.ConsumeIntegral<uint8_t>();
    }
    return Uuid::ConvertFrom128Bits(bytes);
}

std::vector<uint8_t> PickBytes(FuzzedDataProvider &provider, size_t maxLen)
{
    size_t len = static_cast<size_t>(provider.ConsumeIntegral<uint8_t>()) % (maxLen + 1);
    std::vector<uint8_t> bytes;
    bytes.reserve(len);
    for (size_t i = 0; i < len; i++) {
        bytes.push_back(provider.ConsumeIntegral<uint8_t>());
    }
    return bytes;
}

std::array<uint8_t, bluetooth::RawAddress::BT_ADDRESS_BYTE_LEN> PickOwnAddress(FuzzedDataProvider &provider)
{
    std::array<uint8_t, bluetooth::RawAddress::BT_ADDRESS_BYTE_LEN> address {};
    for (size_t i = 0; i < address.size(); i++) {
        address[i] = provider.ConsumeIntegral<uint8_t>();
    }
    return address;
}

int32_t LogReply(uint32_t code, MessageParcel &reply)
{
    // BLE stubs reply with int32, bool, or nothing at all depending on the transaction: accept all three.
    int32_t result = 0;
    if (reply.ReadInt32(result)) {
        HILOGI("code %{public}u replied int %{public}d", code, result);
        return result;
    }
    bool boolResult = false;
    if (reply.ReadBool(boolResult)) {
        HILOGI("code %{public}u replied bool %{public}d", code, boolResult ? 1 : 0);
        return boolResult ? 1 : 0;
    }
    HILOGI("code %{public}u wrote no reply", code);
    return 0;
}

// Logs once per process whether a local IRemoteStub survives a WriteRemoteObject/ReadRemoteObject round trip.
void CheckRemoteObjectRoundTrip(const sptr<IRemoteObject> &object, const std::u16string &descriptor)
{
    static bool checked = false;
    if (checked) {
        return;
    }
    checked = true;
    MessageParcel probe;
    probe.WriteInterfaceToken(descriptor);
    bool written = probe.WriteRemoteObject(object);
    probe.RewindRead(0);
    probe.ReadInterfaceToken();
    sptr<IRemoteObject> readBack = probe.ReadRemoteObject();
    HILOGI("local remote object round trip: written %{public}d, same object %{public}d", written ? 1 : 0,
        readBack.GetRefPtr() == object.GetRefPtr() ? 1 : 0);
}

void Invoke(BluetoothBleAdvertiserServer &server, uint32_t code, MessageParcel &datas, MessageParcel &reply)
{
    MessageOption option;
    server.OnRemoteRequest(code, datas, reply, option);
    LogReply(code, reply);
}

void BuildAdvertiserSettings(FuzzedDataProvider &provider, BluetoothBleAdvertiserSettings &settings)
{
    settings.SetConnectable(provider.ConsumeBool());
    settings.SetLegacyMode(provider.ConsumeBool());
    settings.SetInterval(provider.ConsumeIntegral<uint16_t>());
    settings.SetTxPower(static_cast<int8_t>(provider.ConsumeIntegral<uint8_t>()));
    settings.SetPrimaryPhy(provider.ConsumeIntegral<int32_t>());
    settings.SetSecondaryPhy(provider.ConsumeIntegral<int32_t>());
    settings.SetOwnAddr(PickOwnAddress(provider));
    settings.SetOwnAddrType(static_cast<int8_t>(provider.ConsumeIntegral<uint8_t>()));
}

void BuildAdvertiserData(FuzzedDataProvider &provider, BluetoothBleAdvertiserData &advData)
{
    uint16_t manufacturerId = provider.ConsumeIntegral<uint16_t>();
    std::string manufacturerData = provider.ConsumeRandomLengthString(MAX_STRING_LEN);
    advData.AddManufacturerData(manufacturerId, manufacturerData);
    Uuid serviceDataUuid = PickUuid(provider);
    std::string serviceData = provider.ConsumeRandomLengthString(MAX_STRING_LEN);
    advData.AddServiceData(serviceDataUuid, serviceData);
    advData.AddServiceUuid(PickUuid(provider));
    advData.SetAdvFlag(provider.ConsumeIntegral<uint8_t>());
    advData.SetPayload(provider.ConsumeRandomLengthString(MAX_STRING_LEN));
    advData.SetIncludeDeviceName(provider.ConsumeBool());
    advData.SetIncludeTxPower(provider.ConsumeBool());
    // advertiseName stays empty: a non-empty one leaves through the permission branch before the state gate.
}

void BuildScanSettings(FuzzedDataProvider &provider, BluetoothBleScanSettings &settings)
{
    settings.SetReportDelay(static_cast<long>(provider.ConsumeIntegral<int32_t>()));
    settings.SetScanMode(provider.ConsumeIntegral<int32_t>());
    settings.SetReportMode(provider.ConsumeIntegral<int32_t>());
    settings.SetLegacy(provider.ConsumeBool());
    settings.SetPhy(provider.ConsumeIntegral<int32_t>());
    settings.SetCallbackType(provider.ConsumeIntegral<uint8_t>());
    settings.SetSensitivityMode(provider.ConsumeIntegral<uint8_t>());
    settings.SetMatchTrackAdvType(provider.ConsumeIntegral<uint8_t>());
    settings.SetEnhanceMode(provider.ConsumeIntegral<int32_t>(), provider.ConsumeIntegral<int64_t>());
}

void BuildScanFilter(FuzzedDataProvider &provider, BluetoothBleScanFilter &filter)
{
    filter.SetDeviceId(provider.ConsumeRandomLengthString(MAX_STRING_LEN));
    filter.SetAddressType(provider.ConsumeIntegral<uint8_t>());
    filter.SetRawAddressType(provider.ConsumeIntegral<uint8_t>());
    std::vector<uint8_t> irk = PickBytes(provider, bluetooth::LEN_OF_IRK);
    filter.SetIrk(irk);
    filter.SetName(provider.ConsumeRandomLengthString(MAX_STRING_LEN));
    filter.SetServiceUuid(PickUuid(provider));
    filter.SetServiceUuidMask(PickUuid(provider));
    filter.SetServiceSolicitationUuid(PickUuid(provider));
    filter.SetServiceSolicitationUuidMask(PickUuid(provider));
    filter.SetServiceData(PickBytes(provider, MAX_BYTES_LEN));
    filter.SetServiceDataMask(PickBytes(provider, MAX_BYTES_LEN));
    filter.SetManufacturerId(provider.ConsumeIntegral<uint16_t>());
    filter.SetManufactureData(PickBytes(provider, MAX_BYTES_LEN));
    filter.SetManufactureDataMask(PickBytes(provider, MAX_BYTES_LEN));
    filter.SetAdvIndReportFlag(provider.ConsumeBool());
    filter.SetFilterIndex(provider.ConsumeIntegral<uint8_t>());
    filter.SetRssiThreshold(provider.ConsumeIntegral<int32_t>());
}
} // namespace

// ---- PR5-001: direct drive of ble_service_data.cpp ------------------------------------------

void FuzzBleAdvertiserData(FuzzedDataProvider &provider)
{
    if (provider.remaining_bytes() == 0) {
        return;
    }
    bluetooth::BleAdvertiserSettingsImpl settings;
    bool connectable = provider.ConsumeBool();
    bool legacyMode = provider.ConsumeBool();
    int32_t interval = provider.ConsumeIntegral<int32_t>();
    int8_t txPower = static_cast<int8_t>(provider.ConsumeIntegral<uint8_t>());
    int32_t primaryPhy = provider.ConsumeIntegral<int32_t>();
    int32_t secondaryPhy = provider.ConsumeIntegral<int32_t>();
    std::array<uint8_t, bluetooth::RawAddress::BT_ADDRESS_BYTE_LEN> ownAddr = PickOwnAddress(provider);
    int8_t ownAddrType = static_cast<int8_t>(provider.ConsumeIntegral<uint8_t>());
    settings.SetConnectable(connectable);
    settings.SetLegacyMode(legacyMode);
    settings.SetInterval(interval);
    settings.SetTxPower(txPower);
    settings.SetPrimaryPhy(primaryPhy);
    settings.SetSecondaryPhy(secondaryPhy);
    settings.SetOwnAddr(ownAddr);
    settings.SetOwnAddrType(ownAddrType);
    bool sameSettings = settings.IsConnectable() == connectable && settings.IsLegacyMode() == legacyMode &&
        settings.GetInterval() == interval && settings.GetTxPower() == txPower && settings.GetPrimaryPhy() == primaryPhy &&
        settings.GetSecondaryPhy() == secondaryPhy && settings.GetOwnAddr() == ownAddr &&
        settings.GetOwnAddrType() == ownAddrType;
    if (!sameSettings) {
        HILOGE("BleAdvertiserSettingsImpl round trip mismatch");
    }

    bluetooth::BleAdvertiserDataImpl advData;
    uint16_t manufacturerId = provider.ConsumeIntegral<uint16_t>();
    std::string manufacturerData = provider.ConsumeRandomLengthString(MAX_STRING_LEN);
    advData.AddManufacturerData(manufacturerId, manufacturerData);
    Uuid serviceDataUuid = PickUuid(provider);
    std::string serviceData = provider.ConsumeRandomLengthString(MAX_STRING_LEN);
    advData.AddServiceData(serviceDataUuid, serviceData);
    uint8_t adType = provider.ConsumeIntegral<uint8_t>();
    std::string adValue = provider.ConsumeRandomLengthString(MAX_STRING_LEN);
    advData.AddCharacteristicValue(adType, adValue);
    std::vector<Uuid> serviceUuids;
    uint8_t uuidCount = provider.ConsumeIntegral<uint8_t>() % 5;
    for (uint8_t i = 0; i < uuidCount; i++) {
        serviceUuids.push_back(PickUuid(provider));
    }
    advData.AddServiceUuids(serviceUuids);
    advData.AddServiceUuid(PickUuid(provider));
    advData.SetCompleteServices(PickUuid(provider));
    advData.SetAppearance(provider.ConsumeIntegral<uint16_t>());
    uint8_t flags = provider.ConsumeIntegral<uint8_t>();
    advData.SetFlags(flags);
    uint8_t txPowerLevel = provider.ConsumeIntegral<uint8_t>();
    advData.SetTxPowerLevel(txPowerLevel);
    // Both sides of DEVICE_NAME_MAX_LEN are exercised on every input.
    std::string deviceName = provider.ConsumeRandomLengthString(MAX_NAME_LEN);
    advData.SetDeviceName(deviceName.substr(0, bluetooth::DEVICE_NAME_MAX_LEN));
    advData.SetDeviceName(deviceName.append(MAX_NAME_LEN, 'n'));
    if (advData.GetFlags() != flags) {
        HILOGE("BleAdvertiserDataImpl flag round trip mismatch");
    }
    std::string payload = advData.GetPayload();
    if (payload.empty()) {
        HILOGE("BleAdvertiserDataImpl payload is empty after adding data");
    }
    std::string rawPayload = provider.ConsumeRandomLengthString(MAX_STRING_LEN);
    advData.SetPayload(rawPayload);
    if (advData.GetPayload() != rawPayload) {
        HILOGE("BleAdvertiserDataImpl payload round trip mismatch");
    }
}

void FuzzBleScanSettingsAndFilter(FuzzedDataProvider &provider)
{
    if (provider.remaining_bytes() == 0) {
        return;
    }
    bluetooth::BleScanSettingsImpl settings;
    long reportDelay = static_cast<long>(provider.ConsumeIntegral<int32_t>());
    settings.SetReportDelay(reportDelay);
    int32_t scanMode = provider.ConsumeIntegral<int32_t>();
    settings.SetScanMode(scanMode);
    int32_t reportMode = provider.ConsumeIntegral<int32_t>();
    settings.SetReportMode(reportMode);
    bool legacy = provider.ConsumeBool();
    settings.SetLegacy(legacy);
    int32_t phy = provider.ConsumeIntegral<int32_t>();
    settings.SetPhy(phy);
    uint8_t callbackType = provider.ConsumeIntegral<uint8_t>();
    settings.SetCallbackType(callbackType);
    uint8_t matchTrackAdvType = provider.ConsumeIntegral<uint8_t>();
    settings.SetMatchTrackAdvType(matchTrackAdvType);
    uint8_t sensitivityMode = provider.ConsumeIntegral<uint8_t>();
    settings.SetSensitivityMode(sensitivityMode);
    uint8_t matchMode = provider.ConsumeIntegral<uint8_t>();
    settings.SetMatchMode(matchMode);
    uint16_t scanInterval = provider.ConsumeIntegral<uint16_t>();
    settings.SetScanInterval(scanInterval);
    uint16_t scanWindow = provider.ConsumeIntegral<uint16_t>();
    settings.SetScanWindow(scanWindow);
    bool enhanceEnable = provider.ConsumeBool();
    int32_t enhanceModeValue = provider.ConsumeIntegral<int32_t>();
    int64_t enhanceTimeout = provider.ConsumeIntegral<int64_t>();
    bluetooth::BleScanEnhanceModeImpl enhanceMode(enhanceEnable, enhanceModeValue, enhanceTimeout);
    settings.SetEnhanceMode(enhanceMode);
    bluetooth::BleScanEnhanceModeImpl enhanceModeOut = settings.GetEnhanceMode();
    bool sameSettings = settings.GetReportDelayMillisValue() == reportDelay && settings.GetScanMode() == scanMode &&
        settings.GetReportMode() == reportMode && settings.GetLegacy() == legacy && settings.GetPhy() == phy &&
        settings.GetCallbackType() == callbackType && settings.GetMatchTrackAdvType() == matchTrackAdvType &&
        settings.GetSensitivityMode() == sensitivityMode && settings.GetMatchMode() == matchMode &&
        settings.GetScanInterval() == scanInterval && settings.GetScanWindow() == scanWindow &&
        enhanceModeOut.isEnable == enhanceEnable && enhanceModeOut.mode == enhanceModeValue &&
        enhanceModeOut.timeout == enhanceTimeout;
    if (!sameSettings) {
        HILOGE("BleScanSettingsImpl round trip mismatch");
    }

    bluetooth::BleScanFilterImpl filter;
    std::string deviceId = provider.ConsumeRandomLengthString(MAX_STRING_LEN);
    filter.SetDeviceId(deviceId);
    uint8_t addressType = provider.ConsumeIntegral<uint8_t>();
    filter.SetAddressType(addressType);
    uint8_t rawAddressType = provider.ConsumeIntegral<uint8_t>();
    filter.SetRawAddressType(rawAddressType);
    // GetIrkArray() copies irk_ into a 16-byte stack array without a length check: keep the IRK at LEN_OF_IRK.
    std::vector<uint8_t> irk;
    irk.reserve(bluetooth::LEN_OF_IRK);
    for (int i = 0; i < bluetooth::LEN_OF_IRK; i++) {
        irk.push_back(provider.ConsumeIntegral<uint8_t>());
    }
    filter.SetIrk(irk);
    if (filter.GetIrk().size() == static_cast<size_t>(bluetooth::LEN_OF_IRK)) {
        std::array<uint8_t, bluetooth::LEN_OF_IRK> irkArray = filter.GetIrkArray();
        if (memcmp(irkArray.data(), irk.data(), irk.size()) != 0) {
            HILOGE("BleScanFilterImpl irk array mismatch");
        }
    }
    std::string name = provider.ConsumeRandomLengthString(MAX_STRING_LEN);
    filter.SetName(name);
    Uuid serviceUuid = PickUuid(provider);
    filter.SetServiceUuid(serviceUuid);
    Uuid serviceUuidMask = PickUuid(provider);
    filter.SetServiceUuidMask(serviceUuidMask);
    Uuid solicitationUuid = PickUuid(provider);
    filter.SetServiceSolicitationUuid(solicitationUuid);
    Uuid solicitationUuidMask = PickUuid(provider);
    filter.SetServiceSolicitationUuidMask(solicitationUuidMask);
    std::vector<uint8_t> serviceData = PickBytes(provider, MAX_BYTES_LEN);
    filter.SetServiceData(serviceData);
    std::vector<uint8_t> serviceDataMask = PickBytes(provider, MAX_BYTES_LEN);
    filter.SetServiceDataMask(serviceDataMask);
    uint16_t manufacturerId = provider.ConsumeIntegral<uint16_t>();
    filter.SetManufacturerId(manufacturerId);
    std::vector<uint8_t> manufactureData = PickBytes(provider, MAX_BYTES_LEN);
    filter.SetManufactureData(manufactureData);
    std::vector<uint8_t> manufactureDataMask = PickBytes(provider, MAX_BYTES_LEN);
    filter.SetManufactureDataMask(manufactureDataMask);
    bool advIndReport = provider.ConsumeBool();
    filter.SetAdvIndReportFlag(advIndReport);
    int32_t clientId = provider.ConsumeIntegral<int32_t>();
    filter.SetClientId(clientId);
    uint8_t filtIndex = provider.ConsumeIntegral<uint8_t>();
    filter.SetFiltIndex(filtIndex);
    uint8_t filterAction = provider.ConsumeIntegral<uint8_t>();
    filter.SetFilterAction(filterAction);
    int32_t rssiThreshold = provider.ConsumeIntegral<int32_t>();
    filter.SetRssiThreshold(rssiThreshold);
    bool lpDeviceFlag = provider.ConsumeBool();
    filter.SetLpDeviceFlag(lpDeviceFlag);
    bool sameFilter = filter.GetDeviceId() == deviceId && filter.GetAddressType() == addressType &&
        filter.GetRawAddressType() == rawAddressType && filter.GetIrk() == irk && filter.GetName() == name &&
        filter.GetServiceUuid() == serviceUuid && filter.GetServiceUuidMask() == serviceUuidMask &&
        filter.GetServiceSolicitationUuid() == solicitationUuid &&
        filter.GetServiceSolicitationUuidMask() == solicitationUuidMask && filter.GetServiceData() == serviceData &&
        filter.GetServiceDataMask() == serviceDataMask && filter.GetManufacturerId() == manufacturerId &&
        filter.GetManufactureData() == manufactureData && filter.GetManufactureDataMask() == manufactureDataMask &&
        filter.GetAdvIndReportFlag() == advIndReport && filter.GetClientId() == clientId &&
        filter.GetFiltIndex() == filtIndex && filter.GetFilterAction() == filterAction &&
        filter.GetRssiThreshold() == rssiThreshold && filter.GetLpDeviceFlag() == lpDeviceFlag &&
        filter.HasServiceUuid() && filter.HasServiceUuidMask() && filter.HasSolicitationUuid() &&
        filter.HasSolicitationUuidMask() && filter.HasRssiThreshold();
    if (!sameFilter) {
        HILOGE("BleScanFilterImpl round trip mismatch");
    }
}

void FuzzBlePeripheralDeviceParse(FuzzedDataProvider &provider)
{
    if (provider.remaining_bytes() == 0) {
        return;
    }
    // ParseAdvertiserment reads the first length byte before any bounds check: never hand it an empty buffer.
    std::vector<uint8_t> advPacket;
    uint8_t fieldCount = 1 + provider.ConsumeIntegral<uint8_t>() % MAX_ADV_FIELDS;
    for (uint8_t field = 0; field < fieldCount; field++) {
        const AdvTypeSpec &spec = ADV_TYPE_TABLE[provider.ConsumeIntegral<uint8_t>() % ADV_TYPE_COUNT];
        size_t dataLen = spec.minData + spec.extraStep * (provider.ConsumeIntegral<uint8_t>() % (spec.extraCount + 1));
        // Multi-byte values are read through reinterpret_cast: keep them aligned (padding is an ignored 3-byte field).
        uint8_t padding = 0;
        while (spec.align > 1 && (advPacket.size() + 2) % spec.align != 0 && padding < 3) {
            advPacket.push_back(0x02);
            advPacket.push_back(ADV_TYPE_PADDING);
            advPacket.push_back(0x00);
            padding++;
        }
        if (advPacket.size() + 2 + dataLen > MAX_ADV_PACKET_LEN) {
            break;
        }
        advPacket.push_back(static_cast<uint8_t>(dataLen + 1));
        advPacket.push_back(spec.type);
        for (size_t i = 0; i < dataLen; i++) {
            advPacket.push_back(provider.ConsumeIntegral<uint8_t>());
        }
    }
    if (advPacket.empty()) {
        advPacket.push_back(0x00);
    }

    bluetooth::BlePeripheralDevice device;
    bluetooth::BlePeripheralDeviceParseAdvData parseAdvData;
    parseAdvData.payload = advPacket.data();
    parseAdvData.length = advPacket.size();
    device.ParseAdvertiserment(parseAdvData);
    // GetPayload() points into advPacket: only read it while advPacket is alive.
    if (device.GetPayloadLen() != advPacket.size() || device.GetPayload() == nullptr ||
        memcmp(device.GetPayload(), advPacket.data(), advPacket.size()) != 0) {
        HILOGE("BlePeripheralDevice payload mismatch after parsing");
    }
    std::vector<Uuid> serviceUuids = device.GetServiceUUID();
    for (size_t i = 0; i < serviceUuids.size(); i++) {
        if (device.GetServiceUUID(static_cast<int>(i)) != serviceUuids[i]) {
            HILOGE("BlePeripheralDevice service uuid mismatch at %{public}zu", i);
        }
    }
    // The indexed getters only check for emptiness: out-of-range indices are never passed in.
    std::vector<Uuid> serviceDataUuids = device.GetServiceDataUUID();
    std::vector<std::string> serviceDataValues = device.GetServiceData();
    size_t serviceDataCount = serviceDataUuids.size() < serviceDataValues.size() ? serviceDataUuids.size()
                                                                                  : serviceDataValues.size();
    for (size_t i = 0; i < serviceDataCount; i++) {
        if (device.GetServiceDataUUID(static_cast<int>(i)) != serviceDataUuids[i] ||
            device.GetServiceData(static_cast<int>(i)) != serviceDataValues[i]) {
            HILOGE("BlePeripheralDevice service data mismatch at %{public}zu", i);
        }
    }
    if (!device.GetServiceData(static_cast<int>(serviceDataValues.size())).empty()) {
        HILOGE("BlePeripheralDevice out-of-range service data is not empty");
    }
    std::map<uint16_t, std::string> manufacturerData = device.GetManufacturerData();
    std::map<uint8_t, std::string> advertisingData = device.GetAdvertisingData();
    std::string parsedName = device.GetName();
    (void)device.GetAdFlag();
    (void)device.GetAppearance();
    (void)device.GetTXPower();
    (void)device.GetDeviceType();
    (void)device.GetAddressType();
    // Parsing never sets RSSI or timestamp; the other predicates must agree with the collections they describe.
    if (device.IsRSSI() || device.IsTimestamp() || device.IsServiceUUID() == serviceUuids.empty() ||
        device.IsServiceData() == serviceDataValues.empty() ||
        device.IsManufacturerData() == manufacturerData.empty() ||
        device.IsAdvertisingData() == advertisingData.empty() || device.IsName() == parsedName.empty()) {
        HILOGE("BlePeripheralDevice predicate mismatch after parsing");
    }

    std::string address = provider.ConsumeRandomLengthString(MAX_STRING_LEN);
    device.SetAddress(bluetooth::RawAddress(address));
    int newAddressType = provider.ConsumeIntegral<int32_t>();
    device.SetAddressType(newAddressType);
    int8_t rssi = static_cast<int8_t>(provider.ConsumeIntegral<uint8_t>());
    device.SetRSSI(rssi);
    uint16_t timestamp = provider.ConsumeIntegral<uint16_t>();
    device.SetTimestamp(timestamp);
    bool connectable = provider.ConsumeBool();
    device.SetConnectable(connectable);
    uint16_t eventType = provider.ConsumeIntegral<uint16_t>();
    device.SetEventType(eventType);
    std::string newName = provider.ConsumeRandomLengthString(MAX_STRING_LEN);
    device.SetName(newName);
    device.SetRoles(provider.ConsumeIntegral<uint8_t>());
    bool bondedFromLocal = provider.ConsumeBool();
    device.SetBondedFromLocal(bondedFromLocal);
    int aclState = provider.ConsumeIntegral<int32_t>();
    device.SetAclConnectState(aclState);
    int connectionHandle = provider.ConsumeIntegral<int32_t>();
    device.SetConnectionHandle(connectionHandle);
    device.SetPairedStatus(provider.ConsumeIntegral<uint8_t>());
    std::string aliasName = provider.ConsumeRandomLengthString(MAX_STRING_LEN);
    device.SetAliasName(aliasName);
    uint8_t ioCapability = provider.ConsumeIntegral<uint8_t>();
    device.SetIoCapability(ioCapability);
    device.SetManufacturerData(provider.ConsumeRandomLengthString(MAX_STRING_LEN));
    device.AddAdvertisingData(provider.ConsumeIntegral<uint8_t>(), provider.ConsumeRandomLengthString(MAX_STRING_LEN));
    bool sameDevice = device.GetRawAddress().GetAddress() == address && device.GetAddressType() == newAddressType &&
        device.GetRSSI() == rssi && device.GetTimestamp() == timestamp && device.IsConnectable() == connectable &&
        device.GetEventType() == eventType && device.GetName() == newName && device.IsBondedFromLocal() == bondedFromLocal &&
        device.GetConnectionHandle() == connectionHandle && device.GetAliasName() == aliasName &&
        device.GetIoCapability() == ioCapability && device.IsRSSI() && device.IsTimestamp();
    if (!sameDevice) {
        HILOGE("BlePeripheralDevice setter round trip mismatch");
    }

    bluetooth::BleScanResultImpl scanResult;
    scanResult.SetPeripheralDevice(device);
    bluetooth::BlePeripheralDevice copiedDevice = scanResult.GetPeripheralDevice();
    if (copiedDevice.GetPayloadLen() != advPacket.size()) {
        HILOGE("BleScanResultImpl peripheral device copy mismatch");
    }
}

// ---- PR5-003 + PR5-005: parcel shapes and stub observers for the BLE stubs ---------------------

void FuzzBleAdvertiserOps(FuzzedDataProvider &provider)
{
    // Registering attaches a death recipient that holds a raw reference to the server's container, so the
    // server and the stub share one scope and the callback is always deregistered before the scope ends.
    // The stub is heap allocated and held by an sptr: a stack RefBase must never enter an sptr.
    BluetoothBleAdvertiserServer advServer;
    sptr<FuzzBleAdvertiseCallbackStub> callback = new FuzzBleAdvertiseCallbackStub();
    sptr<IRemoteObject> callbackObject = callback->AsObject();
    const std::u16string descriptor = BluetoothBleAdvertiserStub::GetDescriptor();
    CheckRemoteObjectRoundTrip(callbackObject, descriptor);
    for (uint8_t round = 0; round < BLE_OPS_PER_INPUT && provider.remaining_bytes() > 0; round++) {
        uint8_t op = provider.ConsumeIntegral<uint8_t>() % BLE_ADV_OP_COUNT;
        MessageParcel datas;
        MessageParcel reply;
        datas.WriteInterfaceToken(descriptor);
        uint32_t code = BluetoothBleAdvertiserInterfaceCode::BLE_START_ADVERTISING;
        switch (op) {
            case 0:
                datas.WriteRemoteObject(callbackObject);
                code = BluetoothBleAdvertiserInterfaceCode::BLE_REGISTER_BLE_ADVERTISER_CALLBACK;
                break;
            case 1:
                datas.WriteRemoteObject(callbackObject);
                code = BluetoothBleAdvertiserInterfaceCode::BLE_DE_REGISTER_BLE_ADVERTISER_CALLBACK;
                break;
            case 2: {
                BluetoothBleAdvertiserSettings settings;
                BuildAdvertiserSettings(provider, settings);
                BluetoothBleAdvertiserData advData;
                BuildAdvertiserData(provider, advData);
                BluetoothBleAdvertiserData scanResponse;
                BuildAdvertiserData(provider, scanResponse);
                int32_t advHandle = provider.ConsumeIntegral<int32_t>();
                uint16_t duration = provider.ConsumeIntegral<uint16_t>();
                bool isRawData = provider.ConsumeBool();
                if (!datas.WriteParcelable(&settings) || !datas.WriteParcelable(&advData) ||
                    !datas.WriteParcelable(&scanResponse) || !datas.WriteInt32(advHandle) ||
                    !datas.WriteUint16(duration) || !datas.WriteBool(isRawData)) {
                    continue;
                }
                break;
            }
            case 3: {
                BluetoothBleAdvertiserData advData;
                BuildAdvertiserData(provider, advData);
                BluetoothBleAdvertiserData scanResponse;
                BuildAdvertiserData(provider, scanResponse);
                int32_t advHandle = provider.ConsumeIntegral<int32_t>();
                // The stub only accepts SET_ADV_DATA_BOTH..SET_ADV_DATA_ONLY_RSP (0..2); an occasional
                // out-of-range value keeps the rejection branch reachable as well.
                uint8_t typeSelector = provider.ConsumeIntegral<uint8_t>();
                int32_t advType = (typeSelector % 8 == 0) ? -1 : static_cast<int32_t>(typeSelector % 3);
                if (!datas.WriteParcelable(&advData) || !datas.WriteParcelable(&scanResponse) ||
                    !datas.WriteInt32(advHandle) || !datas.WriteInt32(advType)) {
                    continue;
                }
                code = BluetoothBleAdvertiserInterfaceCode::BLE_SET_ADVERTISING_DATA;
                break;
            }
            case 4: {
                BluetoothBleAdvertiserSettings settings;
                BuildAdvertiserSettings(provider, settings);
                uint8_t advHandle = provider.ConsumeIntegral<uint8_t>();
                if (!datas.WriteUint8(advHandle) || !datas.WriteParcelable(&settings)) {
                    continue;
                }
                code = BluetoothBleAdvertiserInterfaceCode::BLE_CHANGE_ADVERTISING_PARAMS;
                break;
            }
            case 5:
                datas.WriteUint8(provider.ConsumeIntegral<uint8_t>());
                datas.WriteUint16(provider.ConsumeIntegral<uint16_t>());
                code = BluetoothBleAdvertiserInterfaceCode::BLE_ENABLE_ADVERTISING;
                break;
            case 6:
                datas.WriteUint8(provider.ConsumeIntegral<uint8_t>());
                code = BluetoothBleAdvertiserInterfaceCode::BLE_DISABLE_ADVERTISING;
                break;
            case 7:
            case 8:
                datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
                code = (op == 7) ? BluetoothBleAdvertiserInterfaceCode::BLE_STOP_ADVERTISING
                                 : BluetoothBleAdvertiserInterfaceCode::BLE_CLOSE;
                break;
            case 9:
                datas.WriteRemoteObject(callbackObject);
                code = BluetoothBleAdvertiserInterfaceCode::BLE_GET_ADVERTISER_HANDLE;
                break;
            case 10:
                datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
                code = BluetoothBleAdvertiserInterfaceCode::BLE_GET_ADVPOWER_FOR_RANGING;
                break;
            case 11:
                datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
                code = BluetoothBleAdvertiserInterfaceCode::BLE_RESTORE_RANGING_ANT_SWITCH;
                break;
            default:
                break;
        }
        Invoke(advServer, code, datas, reply);
    }
    // Leave no registration behind: the container dies with advServer at the end of this function.
    MessageParcel datas;
    MessageParcel reply;
    datas.WriteInterfaceToken(descriptor);
    datas.WriteRemoteObject(callbackObject);
    Invoke(advServer, BluetoothBleAdvertiserInterfaceCode::BLE_DE_REGISTER_BLE_ADVERTISER_CALLBACK, datas, reply);
}

void FuzzBleCentralOps(FuzzedDataProvider &provider)
{
    BluetoothBleCentralManagerServer &server = BleCentralFuzzServer();
    sptr<FuzzBleCentralManagerCallbackStub> callback = new FuzzBleCentralManagerCallbackStub();
    sptr<IRemoteObject> callbackObject = callback->AsObject();
    const std::u16string descriptor = BluetoothBleCentralManagerStub::GetDescriptor();
    CheckRemoteObjectRoundTrip(callbackObject, descriptor);
    for (uint8_t round = 0; round < BLE_OPS_PER_INPUT && provider.remaining_bytes() > 0; round++) {
        uint8_t op = provider.ConsumeIntegral<uint8_t>() % BLE_CENTRAL_OP_COUNT;
        MessageParcel datas;
        MessageParcel reply;
        MessageOption option;
        datas.WriteInterfaceToken(descriptor);
        uint32_t code = BluetoothBleCentralManagerInterfaceCode::BLE_STOP_SCAN;
        switch (op) {
            case 0:
                datas.WriteRemoteObject(callbackObject);
                datas.WriteBool(provider.ConsumeBool());
                code = BluetoothBleCentralManagerInterfaceCode::BLE_REGISTER_BLE_CENTRAL_MANAGER_CALLBACK;
                break;
            case 1:
                datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
                datas.WriteRemoteObject(callbackObject);
                code = BluetoothBleCentralManagerInterfaceCode::BLE_DE_REGISTER_BLE_CENTRAL_MANAGER_CALLBACK;
                break;
            case 2:
            case 3: {
                datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
                BluetoothBleScanSettings settings;
                BuildScanSettings(provider, settings);
                datas.WriteParcelable(&settings);
                int32_t filterCount = static_cast<int32_t>(provider.ConsumeIntegral<uint8_t>() % (MAX_SCAN_FILTERS + 1));
                datas.WriteInt32(filterCount);
                bool filtersWritten = true;
                for (int32_t i = 0; i < filterCount; i++) {
                    BluetoothBleScanFilter filter;
                    BuildScanFilter(provider, filter);
                    if (!datas.WriteParcelable(&filter)) {
                        filtersWritten = false;
                        break;
                    }
                }
                if (!filtersWritten) {
                    continue;
                }
                if (op == 2) {
                    datas.WriteBool(provider.ConsumeBool());
                    code = BluetoothBleCentralManagerInterfaceCode::BLE_START_SCAN;
                } else {
                    datas.WriteUint32(provider.ConsumeIntegral<uint32_t>());
                    code = BluetoothBleCentralManagerInterfaceCode::BLE_CHANGE_SCAN_PARAM;
                }
                break;
            }
            case 4:
                datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
                break;
            case 5:
                datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
                code = BluetoothBleCentralManagerInterfaceCode::BLE_REMOVE_SCAN_FILTER;
                break;
            case 6: {
                std::vector<int32_t> pidVec;
                uint8_t pidCount = provider.ConsumeIntegral<uint8_t>() % (MAX_PID_COUNT + 1);
                for (uint8_t i = 0; i < pidCount; i++) {
                    pidVec.push_back(provider.ConsumeIntegral<int32_t>());
                }
                if (!datas.WriteInt32Vector(pidVec)) {
                    continue;
                }
                datas.WriteBool(provider.ConsumeBool());
                datas.WriteUint8(provider.ConsumeIntegral<uint8_t>());
                code = BluetoothBleCentralManagerInterfaceCode::BLE_FREEZE_BY_RSS;
                break;
            }
            case 7: {
                std::vector<uint8_t> dataValue = PickBytes(provider, MAX_BYTES_LEN);
                if (!datas.WriteUInt8Vector(dataValue)) {
                    continue;
                }
                datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
                code = BluetoothBleCentralManagerInterfaceCode::BLE_SEND_PARAMS_TO_LPDEVICE;
                break;
            }
            case 8:
                for (int i = 0; i < 5; i++) {
                    datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
                }
                code = BluetoothBleCentralManagerInterfaceCode::BLE_SET_LPDEVICE_ADV_PARAM;
                break;
            case 9:
                datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
                datas.WriteBool(provider.ConsumeBool());
                code = BluetoothBleCentralManagerInterfaceCode::BLE_SET_SCAN_REPORT_CHANNEL_TO_LPDEVICE;
                break;
            case 10: {
                BluetoothUuid uuidObj(PickUuid(provider));
                if (!datas.WriteParcelable(&uuidObj)) {
                    continue;
                }
                code = BluetoothBleCentralManagerInterfaceCode::BLE_REMOVE_LPDEVICE_PARAM;
                break;
            }
            case 11:
                datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
                code = BluetoothBleCentralManagerInterfaceCode::BLE_IS_VALID_SCANNERID;
                break;
            case 12:
                datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
                code = BluetoothBleCentralManagerInterfaceCode::BLE_FLUSH_BATCH_SCAN_RESULTS;
                break;
            case 13:
                code = BluetoothBleCentralManagerInterfaceCode::BLE_RESET_ALL_PROXY;
                break;
            case 14:
                code = BluetoothBleCentralManagerInterfaceCode::BLE_IS_LPDEVICE_AVAILABLE;
                break;
            case 15:
                code = BluetoothBleCentralManagerInterfaceCode::BLE_ENABLE_SYNC_DATA_TO_LPDEVICE;
                break;
            case 16:
                code = BluetoothBleCentralManagerInterfaceCode::BLE_DISABLE_SYNC_DATA_TO_LPDEVICE;
                break;
            default: {
                // SetLpDeviceParamInner: uint32 fieldValidFlagBit, flag-driven nested parcels, one uuid,
                // then advHandle, duration and deliveryMode as three int32 values.
                uint8_t variant = provider.ConsumeIntegral<uint8_t>() % 7;
                bool written = true;
                if (variant == 1) {
                    BluetoothBleScanSettings settings;
                    BuildScanSettings(provider, settings);
                    written = datas.WriteUint32(
                        static_cast<uint32_t>(bluetooth::BLE_LPDEVICE_SCAN_SETTING_VALID_BIT)) &&
                        datas.WriteParcelable(&settings);
                } else if (variant == 2) {
                    int32_t filterCount = static_cast<int32_t>(provider.ConsumeIntegral<uint8_t>() %
                        (MAX_SCAN_FILTERS + 1));
                    written = datas.WriteUint32(
                        static_cast<uint32_t>(bluetooth::BLE_LPDEVICE_SCAN_FILTER_VALID_BIT)) &&
                        datas.WriteInt32(filterCount);
                    for (int32_t i = 0; i < filterCount && written; i++) {
                        BluetoothBleScanFilter filter;
                        BuildScanFilter(provider, filter);
                        written = datas.WriteParcelable(&filter);
                    }
                } else if (variant == 3) {
                    BluetoothBleAdvertiserSettings advSettings;
                    BuildAdvertiserSettings(provider, advSettings);
                    written = datas.WriteUint32(
                        static_cast<uint32_t>(bluetooth::BLE_LPDEVICE_ADV_SETTING_VALID_BIT)) &&
                        datas.WriteParcelable(&advSettings);
                } else if (variant == 4) {
                    BluetoothBleAdvertiserData advData;
                    BuildAdvertiserData(provider, advData);
                    written = datas.WriteUint32(
                        static_cast<uint32_t>(bluetooth::BLE_LPDEVICE_ADVDATA_VALID_BIT)) &&
                        datas.WriteParcelable(&advData);
                } else if (variant == 5) {
                    BluetoothBleAdvertiserData respData;
                    BuildAdvertiserData(provider, respData);
                    written = datas.WriteUint32(
                        static_cast<uint32_t>(bluetooth::BLE_LPDEVICE_RESPDATA_VALID_BIT)) &&
                        datas.WriteParcelable(&respData);
                } else if (variant == 6) {
                    int32_t deviceSize = static_cast<int32_t>(provider.ConsumeIntegral<uint8_t>() % 3);
                    written = datas.WriteUint32(
                        static_cast<uint32_t>(bluetooth::BLE_LPDEVICE_ADV_DEVICEINFO_VALID_BIT)) &&
                        datas.WriteInt32(deviceSize);
                    for (int32_t i = 0; i < deviceSize && written; i++) {
                        std::vector<int8_t> deviceId;
                        uint8_t deviceIdLen = provider.ConsumeIntegral<uint8_t>() % (MAX_BYTES_LEN + 1);
                        for (uint8_t k = 0; k < deviceIdLen; k++) {
                            deviceId.push_back(static_cast<int8_t>(provider.ConsumeIntegral<uint8_t>()));
                        }
                        int32_t status = provider.ConsumeIntegral<int32_t>();
                        int32_t timeOut = provider.ConsumeIntegral<int32_t>();
                        written = datas.WriteInt8Vector(deviceId) && datas.WriteInt32(status) &&
                            datas.WriteInt32(timeOut);
                    }
                } else {
                    written = datas.WriteUint32(0);
                }
                BluetoothUuid uuidObj(PickUuid(provider));
                int32_t advHandle = provider.ConsumeIntegral<int32_t>();
                int32_t duration = provider.ConsumeIntegral<int32_t>();
                int32_t deliveryMode = provider.ConsumeIntegral<int32_t>();
                if (!written || !datas.WriteParcelable(&uuidObj) || !datas.WriteInt32(advHandle) ||
                    !datas.WriteInt32(duration) || !datas.WriteInt32(deliveryMode)) {
                    continue;
                }
                code = BluetoothBleCentralManagerInterfaceCode::BLE_SET_LPDEVICE_PARAM;
                break;
            }
        }
        server.OnRemoteRequest(code, datas, reply, option);
        LogReply(code, reply);
    }
}

BluetoothBleCentralManagerServer &BleCentralFuzzServer()
{
    // Function-local static: built lazily on first use and intentionally never deleted.
    static BluetoothBleCentralManagerServer *server = new BluetoothBleCentralManagerServer();
    return *server;
}

void FuzzBleAdvertiserHelpers(const uint8_t *data, size_t size)
{
    if (data == nullptr) {
        return;
    }
    // One provider per helper so that each of them sees the whole input (integrals from the tail, strings
    // from the head) and seeds can be laid out for a specific helper.
    FuzzedDataProvider dataProvider(data, size);
    FuzzBleAdvertiserData(dataProvider);
    FuzzedDataProvider opsProvider(data, size);
    FuzzBleAdvertiserOps(opsProvider);
}

void FuzzBleCentralHelpers(const uint8_t *data, size_t size)
{
    if (data == nullptr) {
        return;
    }
    FuzzedDataProvider settingsProvider(data, size);
    FuzzBleScanSettingsAndFilter(settingsProvider);
    FuzzedDataProvider parseProvider(data, size);
    FuzzBlePeripheralDeviceParse(parseProvider);
    FuzzedDataProvider opsProvider(data, size);
    FuzzBleCentralOps(opsProvider);
}
} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS
