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
#include "interface_adapter_manager.h"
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
constexpr uint8_t BLE_OPS_PER_INPUT = 3;
constexpr uint8_t ADV_TYPE_MANUFACTURER_DATA = 0xFF;
constexpr uint8_t ADV_TYPE_PADDING = 0x12;  // Slave Connection Interval Range: ignored by the parser
constexpr uint8_t ADV_PADDING_ITEM_LEN = 0x02;  // [len][type][value] triple of the ignored padding field
constexpr uint8_t ADV_PADDING_VALUE = 0x00;
constexpr size_t ADV_PADDING_MAX = 3;
constexpr size_t ADV_FIELD_HEADER_LEN = 2;  // length byte + type byte
constexpr uint8_t UUID_WIDTH_COUNT = 3;     // 16-bit, 32-bit and 128-bit forms

// Values of the advertising-field table: alignment, minimum payload, extra payload count and step.
constexpr size_t ADV_ALIGN_1 = 1;
constexpr size_t ADV_ALIGN_2 = 2;
constexpr size_t ADV_ALIGN_4 = 4;
constexpr size_t ADV_MIN_LEN_0 = 0;
constexpr size_t ADV_MIN_LEN_1 = 1;
constexpr size_t ADV_MIN_LEN_2 = 2;
constexpr size_t ADV_MIN_LEN_3 = 3;
constexpr size_t ADV_MIN_LEN_4 = 4;
constexpr size_t ADV_MIN_LEN_16 = 16;
constexpr size_t ADV_EXTRA_COUNT_1 = 1;
constexpr size_t ADV_EXTRA_COUNT_2 = 2;
constexpr size_t ADV_EXTRA_COUNT_4 = 4;
constexpr size_t ADV_EXTRA_COUNT_9 = 9;
constexpr size_t ADV_EXTRA_COUNT_17 = 17;
constexpr size_t ADV_EXTRA_COUNT_27 = 27;
constexpr size_t ADV_EXTRA_STEP_1 = 1;
constexpr size_t ADV_EXTRA_STEP_2 = 2;
constexpr size_t ADV_EXTRA_STEP_4 = 4;
constexpr size_t ADV_EXTRA_STEP_NONE = 0;
constexpr uint8_t ADV_DATA_TYPE_REJECT_MOD = 8;  // every 8th selector maps to an out-of-range type
constexpr uint8_t ADV_DATA_TYPE_COUNT = 3;       // SET_ADV_DATA_BOTH .. SET_ADV_DATA_ONLY_RSP
constexpr uint8_t LP_ADV_PARAM_FIELD_COUNT = 5;
constexpr size_t MAX_LP_DEVICES = 3;

// Selector values of the parcel shapes driven by the advertiser stub (see the switch in BuildAdvOpParcelFirst/Second).
enum class AdvOp : uint8_t {
    REGISTER_CALLBACK = 0,
    DE_REGISTER_CALLBACK,
    START_ADVERTISING,
    SET_ADVERTISING_DATA,
    CHANGE_ADVERTISING_PARAMS,
    ENABLE_ADVERTISING,
    DISABLE_ADVERTISING,
    STOP_ADVERTISING,
    CLOSE,
    GET_ADVERTISER_HANDLE,
    GET_ADVPOWER_FOR_RANGING,
    RESTORE_RANGING_ANT_SWITCH,
    START_ADVERTISING_WITH_NAME,
    COUNT,
};

// Selector values of the parcel shapes driven by the central-manager stub.
enum class CentralOp : uint8_t {
    REGISTER_CALLBACK = 0,
    DE_REGISTER_CALLBACK,
    START_SCAN,
    CHANGE_SCAN_PARAM,
    STOP_SCAN,
    REMOVE_SCAN_FILTER,
    FREEZE_BY_RSS,
    SEND_PARAMS_TO_LPDEVICE,
    SET_LPDEVICE_ADV_PARAM,
    SET_SCAN_REPORT_CHANNEL,
    REMOVE_LPDEVICE_PARAM,
    IS_VALID_SCANNERID,
    FLUSH_BATCH_SCAN_RESULTS,
    RESET_ALL_PROXY,
    IS_LPDEVICE_AVAILABLE,
    ENABLE_SYNC_DATA_TO_LPDEVICE,
    DISABLE_SYNC_DATA_TO_LPDEVICE,
    SET_LPDEVICE_PARAM,
    COUNT,
};

// Nested variants of SET_LPDEVICE_PARAM: a valid-bit flag followed by the matching parcel.
enum class LpParamVariant : uint8_t {
    NONE = 0,
    SCAN_SETTING,
    SCAN_FILTER,
    ADV_SETTING,
    ADV_DATA,
    RESPDATA,
    DEVICE_INFO,
    COUNT,
};

constexpr uint8_t BLE_ADV_OP_COUNT = static_cast<uint8_t>(AdvOp::COUNT);
constexpr uint8_t BLE_CENTRAL_OP_COUNT = static_cast<uint8_t>(CentralOp::COUNT);
constexpr uint8_t LP_PARAM_VARIANT_COUNT = static_cast<uint8_t>(LpParamVariant::COUNT);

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
    { bluetooth::BLE_AD_TYPE_FLAG, ADV_ALIGN_1, ADV_MIN_LEN_1, ADV_EXTRA_COUNT_4, ADV_EXTRA_STEP_1 },
    { bluetooth::BLE_AD_TYPE_TX_PWR, ADV_ALIGN_1, ADV_MIN_LEN_1, ADV_EXTRA_COUNT_4, ADV_EXTRA_STEP_1 },
    { bluetooth::BLE_AD_TYPE_APPEARANCE, ADV_ALIGN_2, ADV_MIN_LEN_2, ADV_EXTRA_COUNT_4, ADV_EXTRA_STEP_1 },
    { bluetooth::BLE_AD_TYPE_16SRV_CMPL, ADV_ALIGN_2, ADV_MIN_LEN_2, ADV_EXTRA_COUNT_4, ADV_EXTRA_STEP_2 },
    { bluetooth::BLE_AD_TYPE_16SRV_PART, ADV_ALIGN_2, ADV_MIN_LEN_2, ADV_EXTRA_COUNT_4, ADV_EXTRA_STEP_2 },
    { bluetooth::BLE_AD_TYPE_32SRV_CMPL, ADV_ALIGN_4, ADV_MIN_LEN_4, ADV_EXTRA_COUNT_2, ADV_EXTRA_STEP_4 },
    { bluetooth::BLE_AD_TYPE_32SRV_PART, ADV_ALIGN_4, ADV_MIN_LEN_4, ADV_EXTRA_COUNT_2, ADV_EXTRA_STEP_4 },
    { bluetooth::BLE_AD_TYPE_128SRV_CMPL, ADV_ALIGN_1, ADV_MIN_LEN_16, ADV_EXTRA_COUNT_1, ADV_EXTRA_STEP_NONE },
    { bluetooth::BLE_AD_TYPE_128SRV_PART, ADV_ALIGN_1, ADV_MIN_LEN_16, ADV_EXTRA_COUNT_1, ADV_EXTRA_STEP_NONE },
    { bluetooth::BLE_AD_TYPE_NAME_CMPL, ADV_ALIGN_1, ADV_MIN_LEN_1, ADV_EXTRA_COUNT_27, ADV_EXTRA_STEP_1 },
    { bluetooth::BLE_AD_TYPE_NAME_SHORT, ADV_ALIGN_1, ADV_MIN_LEN_1, ADV_EXTRA_COUNT_27, ADV_EXTRA_STEP_1 },
    { bluetooth::BLE_AD_TYPE_SERVICE_DATA, ADV_ALIGN_2, ADV_MIN_LEN_2, ADV_EXTRA_COUNT_9, ADV_EXTRA_STEP_1 },
    { bluetooth::BLE_AD_TYPE_32SERVICE_DATA, ADV_ALIGN_4, ADV_MIN_LEN_4, ADV_EXTRA_COUNT_9, ADV_EXTRA_STEP_1 },
    { bluetooth::BLE_AD_TYPE_128SERVICE_DATA, ADV_ALIGN_1, ADV_MIN_LEN_16, ADV_EXTRA_COUNT_9, ADV_EXTRA_STEP_1 },
    // Longer than the 2-byte id so that the map branch is taken.
    { ADV_TYPE_MANUFACTURER_DATA, ADV_ALIGN_1, ADV_MIN_LEN_3, ADV_EXTRA_COUNT_17, ADV_EXTRA_STEP_1 },
    // Not handled by the parser: exercises the default branch.
    { bluetooth::BLE_AD_TYPE_SOL_SRV_UUID, ADV_ALIGN_1, ADV_MIN_LEN_0, ADV_EXTRA_COUNT_9, ADV_EXTRA_STEP_1 },
};
constexpr size_t ADV_TYPE_COUNT = sizeof(ADV_TYPE_TABLE) / sizeof(ADV_TYPE_TABLE[0]);

Uuid PickUuid(FuzzedDataProvider &provider)
{
    uint8_t width = provider.ConsumeIntegral<uint8_t>() % UUID_WIDTH_COUNT;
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

// Round-trips every setter of BleAdvertiserSettingsImpl (kept separate so each function stays short).
void CheckAdvertiserSettingsImpl(FuzzedDataProvider &provider)
{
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
        settings.GetInterval() == interval && settings.GetTxPower() == txPower &&
        settings.GetPrimaryPhy() == primaryPhy && settings.GetSecondaryPhy() == secondaryPhy &&
        settings.GetOwnAddr() == ownAddr && settings.GetOwnAddrType() == ownAddrType;
    if (!sameSettings) {
        HILOGE("BleAdvertiserSettingsImpl round trip mismatch");
    }
}

// Adds one of every supported data field and checks the readable state afterwards.
void CheckAdvertiserDataImpl(FuzzedDataProvider &provider)
{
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
    uint8_t uuidCount = provider.ConsumeIntegral<uint8_t>() % MAX_ADV_FIELDS;
    for (uint8_t i = 0; i < uuidCount; i++) {
        serviceUuids.push_back(PickUuid(provider));
    }
    advData.AddServiceUuids(serviceUuids);
    advData.AddServiceUuid(PickUuid(provider));
    advData.SetCompleteServices(PickUuid(provider));
    advData.SetAppearance(provider.ConsumeIntegral<uint16_t>());
    uint8_t flags = provider.ConsumeIntegral<uint8_t>();
    advData.SetFlags(flags);
    advData.SetTxPowerLevel(provider.ConsumeIntegral<uint8_t>());
    // Both sides of DEVICE_NAME_MAX_LEN are exercised on every input.
    std::string deviceName = provider.ConsumeRandomLengthString(MAX_NAME_LEN);
    advData.SetDeviceName(deviceName.substr(0, bluetooth::DEVICE_NAME_MAX_LEN));
    advData.SetDeviceName(deviceName.append(MAX_NAME_LEN, 'n'));
    if (advData.GetFlags() != flags) {
        HILOGE("BleAdvertiserDataImpl flag round trip mismatch");
    }
    if (advData.GetPayload().empty()) {
        HILOGE("BleAdvertiserDataImpl payload is empty after adding data");
    }
    std::string rawPayload = provider.ConsumeRandomLengthString(MAX_STRING_LEN);
    advData.SetPayload(rawPayload);
    if (advData.GetPayload() != rawPayload) {
        HILOGE("BleAdvertiserDataImpl payload round trip mismatch");
    }
}

// Builds a syntactically valid advertising packet from the generator, then parses it back.
std::vector<uint8_t> BuildAdvPacket(FuzzedDataProvider &provider)
{
    std::vector<uint8_t> advPacket;
    uint8_t fieldCount = 1 + provider.ConsumeIntegral<uint8_t>() % MAX_ADV_FIELDS;
    for (uint8_t field = 0; field < fieldCount; field++) {
        const AdvTypeSpec &spec = ADV_TYPE_TABLE[provider.ConsumeIntegral<uint8_t>() % ADV_TYPE_COUNT];
        size_t dataLen = spec.minData + spec.extraStep * (provider.ConsumeIntegral<uint8_t>() % (spec.extraCount + 1));
        // Multi-byte values are read through reinterpret_cast: keep them aligned (padding is an ignored field).
        uint8_t padding = 0;
        while (spec.align > 1 && (advPacket.size() + ADV_FIELD_HEADER_LEN) % spec.align != 0 &&
            padding < ADV_PADDING_MAX) {
            advPacket.push_back(ADV_PADDING_ITEM_LEN);
            advPacket.push_back(ADV_TYPE_PADDING);
            advPacket.push_back(ADV_PADDING_VALUE);
            padding++;
        }
        if (advPacket.size() + ADV_FIELD_HEADER_LEN + dataLen > MAX_ADV_PACKET_LEN) {
            break;
        }
        advPacket.push_back(static_cast<uint8_t>(dataLen + 1));
        advPacket.push_back(spec.type);
        for (size_t i = 0; i < dataLen; i++) {
            advPacket.push_back(provider.ConsumeIntegral<uint8_t>());
        }
    }
    if (advPacket.empty()) {
        advPacket.push_back(ADV_PADDING_VALUE);
    }
    return advPacket;
}

// Checks the collections and predicates that ParseAdvertiserment filled in.
void CheckParsedAdvPacket(bluetooth::BlePeripheralDevice &device, const std::vector<uint8_t> &advPacket)
{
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
}

// Exercises the setters that are not touched by the parser and verifies the getters.
void CheckDeviceSetters(FuzzedDataProvider &provider, bluetooth::BlePeripheralDevice &device)
{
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
        device.GetEventType() == eventType && device.GetName() == newName &&
        device.IsBondedFromLocal() == bondedFromLocal && device.GetConnectionHandle() == connectionHandle &&
        device.GetAliasName() == aliasName && device.GetIoCapability() == ioCapability && device.IsRSSI() &&
        device.IsTimestamp();
    if (!sameDevice) {
        HILOGE("BlePeripheralDevice setter round trip mismatch");
    }
}

// Parcel shapes 0..4 of the advertiser stub. Returns false when a parcel write failed (skip the call).
bool BuildAdvOpParcelFirst(AdvOp op, FuzzedDataProvider &provider, MessageParcel &datas,
    const sptr<IRemoteObject> &callbackObject, uint32_t &code)
{
    switch (op) {
        case AdvOp::REGISTER_CALLBACK:
            datas.WriteRemoteObject(callbackObject);
            code = BluetoothBleAdvertiserInterfaceCode::BLE_REGISTER_BLE_ADVERTISER_CALLBACK;
            break;
        case AdvOp::DE_REGISTER_CALLBACK:
            datas.WriteRemoteObject(callbackObject);
            code = BluetoothBleAdvertiserInterfaceCode::BLE_DE_REGISTER_BLE_ADVERTISER_CALLBACK;
            break;
        case AdvOp::START_ADVERTISING: {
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
                return false;
            }
            break;
        }
        case AdvOp::START_ADVERTISING_WITH_NAME: {
            // Deterministic advertiseName: StartAdvertising checks MANAGE_BLUETOOTH_ADVERTISER_NAME
            // before the BLE half-state gate, which is reachable with no adapter.
            BluetoothBleAdvertiserSettings settings;
            BuildAdvertiserSettings(provider, settings);
            BluetoothBleAdvertiserData advData;
            BuildAdvertiserData(provider, advData);
            advData.SetAdvertiseName(provider.ConsumeRandomLengthString(MAX_NAME_LEN));
            BluetoothBleAdvertiserData scanResponse;
            BuildAdvertiserData(provider, scanResponse);
            int32_t advHandle = provider.ConsumeIntegral<int32_t>();
            uint16_t duration = provider.ConsumeIntegral<uint16_t>();
            bool isRawData = provider.ConsumeBool();
            if (!datas.WriteParcelable(&settings) || !datas.WriteParcelable(&advData) ||
                !datas.WriteParcelable(&scanResponse) || !datas.WriteInt32(advHandle) ||
                !datas.WriteUint16(duration) || !datas.WriteBool(isRawData)) {
                return false;
            }
            break;
        }
        case AdvOp::SET_ADVERTISING_DATA: {
            BluetoothBleAdvertiserData advData;
            BuildAdvertiserData(provider, advData);
            BluetoothBleAdvertiserData scanResponse;
            BuildAdvertiserData(provider, scanResponse);
            int32_t advHandle = provider.ConsumeIntegral<int32_t>();
            // The stub only accepts SET_ADV_DATA_BOTH..SET_ADV_DATA_ONLY_RSP (0..2); an occasional
            // out-of-range value keeps the rejection branch reachable as well.
            uint8_t typeSelector = provider.ConsumeIntegral<uint8_t>();
            int32_t advType = (typeSelector % ADV_DATA_TYPE_REJECT_MOD == 0) ? -1 :
                static_cast<int32_t>(typeSelector % ADV_DATA_TYPE_COUNT);
            if (!datas.WriteParcelable(&advData) || !datas.WriteParcelable(&scanResponse) ||
                !datas.WriteInt32(advHandle) || !datas.WriteInt32(advType)) {
                return false;
            }
            code = BluetoothBleAdvertiserInterfaceCode::BLE_SET_ADVERTISING_DATA;
            break;
        }
        case AdvOp::CHANGE_ADVERTISING_PARAMS: {
            BluetoothBleAdvertiserSettings settings;
            BuildAdvertiserSettings(provider, settings);
            uint8_t advHandle = provider.ConsumeIntegral<uint8_t>();
            if (!datas.WriteUint8(advHandle) || !datas.WriteParcelable(&settings)) {
                return false;
            }
            code = BluetoothBleAdvertiserInterfaceCode::BLE_CHANGE_ADVERTISING_PARAMS;
            break;
        }
        default:
            break;
    }
    return true;
}

// Parcel shapes 5..11 of the advertiser stub.
void BuildAdvOpParcelSecond(AdvOp op, FuzzedDataProvider &provider, MessageParcel &datas,
    const sptr<IRemoteObject> &callbackObject, uint32_t &code)
{
    switch (op) {
        case AdvOp::ENABLE_ADVERTISING:
            datas.WriteUint8(provider.ConsumeIntegral<uint8_t>());
            datas.WriteUint16(provider.ConsumeIntegral<uint16_t>());
            code = BluetoothBleAdvertiserInterfaceCode::BLE_ENABLE_ADVERTISING;
            break;
        case AdvOp::DISABLE_ADVERTISING:
            datas.WriteUint8(provider.ConsumeIntegral<uint8_t>());
            code = BluetoothBleAdvertiserInterfaceCode::BLE_DISABLE_ADVERTISING;
            break;
        case AdvOp::STOP_ADVERTISING:
        case AdvOp::CLOSE:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            code = (op == AdvOp::STOP_ADVERTISING) ? BluetoothBleAdvertiserInterfaceCode::BLE_STOP_ADVERTISING
                                                   : BluetoothBleAdvertiserInterfaceCode::BLE_CLOSE;
            break;
        case AdvOp::GET_ADVERTISER_HANDLE:
            datas.WriteRemoteObject(callbackObject);
            code = BluetoothBleAdvertiserInterfaceCode::BLE_GET_ADVERTISER_HANDLE;
            break;
        case AdvOp::GET_ADVPOWER_FOR_RANGING:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            code = BluetoothBleAdvertiserInterfaceCode::BLE_GET_ADVPOWER_FOR_RANGING;
            break;
        case AdvOp::RESTORE_RANGING_ANT_SWITCH:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            code = BluetoothBleAdvertiserInterfaceCode::BLE_RESTORE_RANGING_ANT_SWITCH;
            break;
        default:
            break;
    }
}

// Parcel shapes 0..4 of the central-manager stub (callback registration and scan setup).
bool BuildCentralOpScan(CentralOp op, FuzzedDataProvider &provider, MessageParcel &datas,
    const sptr<IRemoteObject> &callbackObject, uint32_t &code)
{
    if (op > CentralOp::STOP_SCAN) {
        return true;
    }
    switch (op) {
        case CentralOp::REGISTER_CALLBACK:
            datas.WriteRemoteObject(callbackObject);
            datas.WriteBool(provider.ConsumeBool());
            code = BluetoothBleCentralManagerInterfaceCode::BLE_REGISTER_BLE_CENTRAL_MANAGER_CALLBACK;
            break;
        case CentralOp::DE_REGISTER_CALLBACK:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            datas.WriteRemoteObject(callbackObject);
            code = BluetoothBleCentralManagerInterfaceCode::BLE_DE_REGISTER_BLE_CENTRAL_MANAGER_CALLBACK;
            break;
        case CentralOp::START_SCAN:
        case CentralOp::CHANGE_SCAN_PARAM: {
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            BluetoothBleScanSettings settings;
            BuildScanSettings(provider, settings);
            datas.WriteParcelable(&settings);
            int32_t filterCount = static_cast<int32_t>(provider.ConsumeIntegral<uint8_t>() % (MAX_SCAN_FILTERS + 1));
            datas.WriteInt32(filterCount);
            for (int32_t i = 0; i < filterCount; i++) {
                BluetoothBleScanFilter filter;
                BuildScanFilter(provider, filter);
                if (!datas.WriteParcelable(&filter)) {
                    return false;
                }
            }
            if (op == CentralOp::START_SCAN) {
                datas.WriteBool(provider.ConsumeBool());
                code = BluetoothBleCentralManagerInterfaceCode::BLE_START_SCAN;
            } else {
                datas.WriteUint32(provider.ConsumeIntegral<uint32_t>());
                code = BluetoothBleCentralManagerInterfaceCode::BLE_CHANGE_SCAN_PARAM;
            }
            break;
        }
        case CentralOp::STOP_SCAN:
            // The stub ignores the argument; the initial transaction code below stays BLE_STOP_SCAN.
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            break;
        default:
            break;
    }
    return true;
}

// FREEZE_BY_RSS parcel: pid vector, bool and uint8.
bool FillFreezeByRssOp(MessageParcel &datas, FuzzedDataProvider &provider)
{
    std::vector<int32_t> pidVec;
    uint8_t pidCount = provider.ConsumeIntegral<uint8_t>() % (MAX_PID_COUNT + 1);
    for (uint8_t i = 0; i < pidCount; i++) {
        pidVec.push_back(provider.ConsumeIntegral<int32_t>());
    }
    if (!datas.WriteInt32Vector(pidVec)) {
        return false;
    }
    datas.WriteBool(provider.ConsumeBool());
    datas.WriteUint8(provider.ConsumeIntegral<uint8_t>());
    return true;
}

// SEND_PARAMS_TO_LPDEVICE parcel: byte vector plus an int32.
bool FillSendParamsOp(MessageParcel &datas, FuzzedDataProvider &provider)
{
    std::vector<uint8_t> dataValue = PickBytes(provider, MAX_BYTES_LEN);
    if (!datas.WriteUInt8Vector(dataValue)) {
        return false;
    }
    datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
    return true;
}

// REMOVE_LPDEVICE_PARAM parcel: one uuid.
bool FillRemoveLpParamOp(MessageParcel &datas, FuzzedDataProvider &provider)
{
    BluetoothUuid uuidObj(PickUuid(provider));
    return datas.WriteParcelable(&uuidObj);
}

// Parcel shapes 5..12 of the central-manager stub (scan filters, batch scan and LP-device helpers).
bool BuildCentralOpLp(CentralOp op, FuzzedDataProvider &provider, MessageParcel &datas, uint32_t &code)
{
    if (op < CentralOp::REMOVE_SCAN_FILTER || op > CentralOp::FLUSH_BATCH_SCAN_RESULTS) {
        return true;
    }
    switch (op) {
        case CentralOp::REMOVE_SCAN_FILTER:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            code = BluetoothBleCentralManagerInterfaceCode::BLE_REMOVE_SCAN_FILTER;
            break;
        case CentralOp::FREEZE_BY_RSS:
            if (!FillFreezeByRssOp(datas, provider)) {
                return false;
            }
            code = BluetoothBleCentralManagerInterfaceCode::BLE_FREEZE_BY_RSS;
            break;
        case CentralOp::SEND_PARAMS_TO_LPDEVICE:
            if (!FillSendParamsOp(datas, provider)) {
                return false;
            }
            code = BluetoothBleCentralManagerInterfaceCode::BLE_SEND_PARAMS_TO_LPDEVICE;
            break;
        case CentralOp::SET_LPDEVICE_ADV_PARAM:
            for (uint8_t i = 0; i < LP_ADV_PARAM_FIELD_COUNT; i++) {
                datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            }
            code = BluetoothBleCentralManagerInterfaceCode::BLE_SET_LPDEVICE_ADV_PARAM;
            break;
        case CentralOp::SET_SCAN_REPORT_CHANNEL:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            datas.WriteBool(provider.ConsumeBool());
            code = BluetoothBleCentralManagerInterfaceCode::BLE_SET_SCAN_REPORT_CHANNEL_TO_LPDEVICE;
            break;
        case CentralOp::REMOVE_LPDEVICE_PARAM:
            if (!FillRemoveLpParamOp(datas, provider)) {
                return false;
            }
            code = BluetoothBleCentralManagerInterfaceCode::BLE_REMOVE_LPDEVICE_PARAM;
            break;
        case CentralOp::IS_VALID_SCANNERID:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            code = BluetoothBleCentralManagerInterfaceCode::BLE_IS_VALID_SCANNERID;
            break;
        case CentralOp::FLUSH_BATCH_SCAN_RESULTS:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            code = BluetoothBleCentralManagerInterfaceCode::BLE_FLUSH_BATCH_SCAN_RESULTS;
            break;
        default:
            break;
    }
    return true;
}

// Parcel shapes 13..16 of the central-manager stub (proxy reset and LP-device sync switches).
bool BuildCentralOpProxy(CentralOp op, FuzzedDataProvider &provider, MessageParcel &datas, uint32_t &code)
{
    (void)provider;
    (void)datas;
    if (op < CentralOp::RESET_ALL_PROXY || op > CentralOp::DISABLE_SYNC_DATA_TO_LPDEVICE) {
        return true;
    }
    switch (op) {
        case CentralOp::RESET_ALL_PROXY:
            code = BluetoothBleCentralManagerInterfaceCode::BLE_RESET_ALL_PROXY;
            break;
        case CentralOp::IS_LPDEVICE_AVAILABLE:
            code = BluetoothBleCentralManagerInterfaceCode::BLE_IS_LPDEVICE_AVAILABLE;
            break;
        case CentralOp::ENABLE_SYNC_DATA_TO_LPDEVICE:
            code = BluetoothBleCentralManagerInterfaceCode::BLE_ENABLE_SYNC_DATA_TO_LPDEVICE;
            break;
        case CentralOp::DISABLE_SYNC_DATA_TO_LPDEVICE:
            code = BluetoothBleCentralManagerInterfaceCode::BLE_DISABLE_SYNC_DATA_TO_LPDEVICE;
            break;
        default:
            break;
    }
    return true;
}

// DEVICE_INFO variant: a device count followed by (id vector, status, timeout) per device.
bool BuildLpDeviceInfo(MessageParcel &datas, FuzzedDataProvider &provider)
{
    int32_t deviceSize = static_cast<int32_t>(provider.ConsumeIntegral<uint8_t>() % MAX_LP_DEVICES);
    if (!datas.WriteUint32(static_cast<uint32_t>(bluetooth::BLE_LPDEVICE_ADV_DEVICEINFO_VALID_BIT)) ||
        !datas.WriteInt32(deviceSize)) {
        return false;
    }
    for (int32_t i = 0; i < deviceSize; i++) {
        std::vector<int8_t> deviceId;
        uint8_t deviceIdLen = provider.ConsumeIntegral<uint8_t>() % (MAX_BYTES_LEN + 1);
        for (uint8_t k = 0; k < deviceIdLen; k++) {
            deviceId.push_back(static_cast<int8_t>(provider.ConsumeIntegral<uint8_t>()));
        }
        int32_t status = provider.ConsumeIntegral<int32_t>();
        int32_t timeOut = provider.ConsumeIntegral<int32_t>();
        if (!datas.WriteInt8Vector(deviceId) || !datas.WriteInt32(status) || !datas.WriteInt32(timeOut)) {
            return false;
        }
    }
    return true;
}

// One SET_LPDEVICE_PARAM private variant: valid-bit flag plus the parcel that matches it.
bool BuildLpParamVariant(LpParamVariant variant, FuzzedDataProvider &provider, MessageParcel &datas)
{
    switch (variant) {
        case LpParamVariant::SCAN_SETTING: {
            BluetoothBleScanSettings settings;
            BuildScanSettings(provider, settings);
            return datas.WriteUint32(static_cast<uint32_t>(bluetooth::BLE_LPDEVICE_SCAN_SETTING_VALID_BIT)) &&
                datas.WriteParcelable(&settings);
        }
        case LpParamVariant::SCAN_FILTER: {
            int32_t filterCount = static_cast<int32_t>(provider.ConsumeIntegral<uint8_t>() % (MAX_SCAN_FILTERS + 1));
            if (!datas.WriteUint32(static_cast<uint32_t>(bluetooth::BLE_LPDEVICE_SCAN_FILTER_VALID_BIT)) ||
                !datas.WriteInt32(filterCount)) {
                return false;
            }
            for (int32_t i = 0; i < filterCount; i++) {
                BluetoothBleScanFilter filter;
                BuildScanFilter(provider, filter);
                if (!datas.WriteParcelable(&filter)) {
                    return false;
                }
            }
            return true;
        }
        case LpParamVariant::ADV_SETTING: {
            BluetoothBleAdvertiserSettings advSettings;
            BuildAdvertiserSettings(provider, advSettings);
            return datas.WriteUint32(static_cast<uint32_t>(bluetooth::BLE_LPDEVICE_ADV_SETTING_VALID_BIT)) &&
                datas.WriteParcelable(&advSettings);
        }
        case LpParamVariant::ADV_DATA: {
            BluetoothBleAdvertiserData advData;
            BuildAdvertiserData(provider, advData);
            return datas.WriteUint32(static_cast<uint32_t>(bluetooth::BLE_LPDEVICE_ADVDATA_VALID_BIT)) &&
                datas.WriteParcelable(&advData);
        }
        case LpParamVariant::RESPDATA: {
            BluetoothBleAdvertiserData respData;
            BuildAdvertiserData(provider, respData);
            return datas.WriteUint32(static_cast<uint32_t>(bluetooth::BLE_LPDEVICE_RESPDATA_VALID_BIT)) &&
                datas.WriteParcelable(&respData);
        }
        case LpParamVariant::DEVICE_INFO:
            return BuildLpDeviceInfo(datas, provider);
        default:
            return datas.WriteUint32(0);
    }
}

// Full SET_LPDEVICE_PARAM parcel: the private variant followed by uuid/handle/duration/deliveryMode.
bool BuildCentralSetLpParam(FuzzedDataProvider &provider, MessageParcel &datas, uint32_t &code)
{
    LpParamVariant variant = static_cast<LpParamVariant>(
        provider.ConsumeIntegral<uint8_t>() % LP_PARAM_VARIANT_COUNT);
    bool written = BuildLpParamVariant(variant, provider, datas);
    BluetoothUuid uuidObj(PickUuid(provider));
    int32_t advHandle = provider.ConsumeIntegral<int32_t>();
    int32_t duration = provider.ConsumeIntegral<int32_t>();
    int32_t deliveryMode = provider.ConsumeIntegral<int32_t>();
    if (!written || !datas.WriteParcelable(&uuidObj) || !datas.WriteInt32(advHandle) ||
        !datas.WriteInt32(duration) || !datas.WriteInt32(deliveryMode)) {
        return false;
    }
    code = BluetoothBleCentralManagerInterfaceCode::BLE_SET_LPDEVICE_PARAM;
    return true;
}

// Dispatches one central-manager op to the matching parcel builder. Returns false to skip the call.
bool BuildCentralOpParcel(CentralOp op, FuzzedDataProvider &provider, MessageParcel &datas,
    const sptr<IRemoteObject> &callbackObject, uint32_t &code)
{
    if (!BuildCentralOpScan(op, provider, datas, callbackObject, code)) {
        return false;
    }
    if (!BuildCentralOpLp(op, provider, datas, code)) {
        return false;
    }
    if (!BuildCentralOpProxy(op, provider, datas, code)) {
        return false;
    }
    return op != CentralOp::SET_LPDEVICE_PARAM || BuildCentralSetLpParam(provider, datas, code);
}
} // namespace

// ---- PR5-001: direct drive of ble_service_data.cpp ------------------------------------------

void FuzzBleAdvertiserData(FuzzedDataProvider &provider)
{
    if (provider.remaining_bytes() == 0) {
        return;
    }
    CheckAdvertiserSettingsImpl(provider);
    CheckAdvertiserDataImpl(provider);
}

namespace {
// Round-trips every setter of BleScanSettingsImpl.
void CheckBleScanSettingsImpl(FuzzedDataProvider &provider)
{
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
}

// Round-trips every setter of BleScanFilterImpl, including the IRK array copy.
// Values written into the filter, kept together so that the comparison stays a separate helper.
struct ScanFilterExpect {
    std::string deviceId;
    uint8_t addressType;
    uint8_t rawAddressType;
    std::vector<uint8_t> irk;
    std::string name;
    Uuid serviceUuid;
    Uuid serviceUuidMask;
    Uuid solicitationUuid;
    Uuid solicitationUuidMask;
    std::vector<uint8_t> serviceData;
    std::vector<uint8_t> serviceDataMask;
    uint16_t manufacturerId;
    std::vector<uint8_t> manufactureData;
    std::vector<uint8_t> manufactureDataMask;
    bool advIndReport;
    int32_t clientId;
    uint8_t filtIndex;
    uint8_t filterAction;
    int32_t rssiThreshold;
    bool lpDeviceFlag;
};

// Address, name and uuid identity fields (split from the data fields to keep complexity low).
bool IsSameScanFilterIdentity(const bluetooth::BleScanFilterImpl &filter, const ScanFilterExpect &expect)
{
    return filter.GetDeviceId() == expect.deviceId && filter.GetAddressType() == expect.addressType &&
        filter.GetRawAddressType() == expect.rawAddressType && filter.GetIrk() == expect.irk &&
        filter.GetName() == expect.name && filter.GetServiceUuid() == expect.serviceUuid &&
        filter.GetServiceUuidMask() == expect.serviceUuidMask &&
        filter.GetServiceSolicitationUuid() == expect.solicitationUuid &&
        filter.GetServiceSolicitationUuidMask() == expect.solicitationUuidMask;
}

// Service/manufacturer data, flags and the derived Has* predicates.
bool IsSameScanFilterData(const bluetooth::BleScanFilterImpl &filter, const ScanFilterExpect &expect)
{
    return filter.GetServiceData() == expect.serviceData && filter.GetServiceDataMask() == expect.serviceDataMask &&
        filter.GetManufacturerId() == expect.manufacturerId &&
        filter.GetManufactureData() == expect.manufactureData &&
        filter.GetManufactureDataMask() == expect.manufactureDataMask &&
        filter.GetAdvIndReportFlag() == expect.advIndReport && filter.GetClientId() == expect.clientId &&
        filter.GetFiltIndex() == expect.filtIndex && filter.GetFilterAction() == expect.filterAction &&
        filter.GetRssiThreshold() == expect.rssiThreshold && filter.GetLpDeviceFlag() == expect.lpDeviceFlag &&
        filter.HasServiceUuid() && filter.HasServiceUuidMask() && filter.HasSolicitationUuid() &&
        filter.HasSolicitationUuidMask() && filter.HasRssiThreshold();
}

bool IsSameScanFilter(const bluetooth::BleScanFilterImpl &filter, const ScanFilterExpect &expect)
{
    return IsSameScanFilterIdentity(filter, expect) && IsSameScanFilterData(filter, expect);
}

// GetIrkArray() copies irk_ into a fixed 16-byte stack array without a length check: keep it at LEN_OF_IRK.
void CheckScanFilterIrk(const bluetooth::BleScanFilterImpl &filter, const std::vector<uint8_t> &irk)
{
    if (filter.GetIrk().size() != static_cast<size_t>(bluetooth::LEN_OF_IRK)) {
        return;
    }
    std::array<uint8_t, bluetooth::LEN_OF_IRK> irkArray = filter.GetIrkArray();
    if (memcmp(irkArray.data(), irk.data(), irk.size()) != 0) {
        HILOGE("BleScanFilterImpl irk array mismatch");
    }
}

void CheckBleScanFilterImpl(FuzzedDataProvider &provider)
{
    bluetooth::BleScanFilterImpl filter;
    ScanFilterExpect expect {};
    expect.deviceId = provider.ConsumeRandomLengthString(MAX_STRING_LEN);
    filter.SetDeviceId(expect.deviceId);
    expect.addressType = provider.ConsumeIntegral<uint8_t>();
    filter.SetAddressType(expect.addressType);
    expect.rawAddressType = provider.ConsumeIntegral<uint8_t>();
    filter.SetRawAddressType(expect.rawAddressType);
    expect.irk.reserve(bluetooth::LEN_OF_IRK);
    for (int i = 0; i < bluetooth::LEN_OF_IRK; i++) {
        expect.irk.push_back(provider.ConsumeIntegral<uint8_t>());
    }
    filter.SetIrk(expect.irk);
    CheckScanFilterIrk(filter, expect.irk);
    expect.name = provider.ConsumeRandomLengthString(MAX_STRING_LEN);
    filter.SetName(expect.name);
    expect.serviceUuid = PickUuid(provider);
    filter.SetServiceUuid(expect.serviceUuid);
    expect.serviceUuidMask = PickUuid(provider);
    filter.SetServiceUuidMask(expect.serviceUuidMask);
    expect.solicitationUuid = PickUuid(provider);
    filter.SetServiceSolicitationUuid(expect.solicitationUuid);
    expect.solicitationUuidMask = PickUuid(provider);
    filter.SetServiceSolicitationUuidMask(expect.solicitationUuidMask);
    expect.serviceData = PickBytes(provider, MAX_BYTES_LEN);
    filter.SetServiceData(expect.serviceData);
    expect.serviceDataMask = PickBytes(provider, MAX_BYTES_LEN);
    filter.SetServiceDataMask(expect.serviceDataMask);
    expect.manufacturerId = provider.ConsumeIntegral<uint16_t>();
    filter.SetManufacturerId(expect.manufacturerId);
    expect.manufactureData = PickBytes(provider, MAX_BYTES_LEN);
    filter.SetManufactureData(expect.manufactureData);
    expect.manufactureDataMask = PickBytes(provider, MAX_BYTES_LEN);
    filter.SetManufactureDataMask(expect.manufactureDataMask);
    expect.advIndReport = provider.ConsumeBool();
    filter.SetAdvIndReportFlag(expect.advIndReport);
    expect.clientId = provider.ConsumeIntegral<int32_t>();
    filter.SetClientId(expect.clientId);
    expect.filtIndex = provider.ConsumeIntegral<uint8_t>();
    filter.SetFiltIndex(expect.filtIndex);
    expect.filterAction = provider.ConsumeIntegral<uint8_t>();
    filter.SetFilterAction(expect.filterAction);
    expect.rssiThreshold = provider.ConsumeIntegral<int32_t>();
    filter.SetRssiThreshold(expect.rssiThreshold);
    expect.lpDeviceFlag = provider.ConsumeBool();
    filter.SetLpDeviceFlag(expect.lpDeviceFlag);
    if (!IsSameScanFilter(filter, expect)) {
        HILOGE("BleScanFilterImpl round trip mismatch");
    }
}

} // namespace

void FuzzBleScanSettingsAndFilter(FuzzedDataProvider &provider)
{
    if (provider.remaining_bytes() == 0) {
        return;
    }
    CheckBleScanSettingsImpl(provider);
    CheckBleScanFilterImpl(provider);
}

void FuzzBlePeripheralDeviceParse(FuzzedDataProvider &provider)
{
    if (provider.remaining_bytes() == 0) {
        return;
    }
    // ParseAdvertiserment reads the first length byte before any bounds check: never hand it an empty buffer.
    std::vector<uint8_t> advPacket = BuildAdvPacket(provider);
    bluetooth::BlePeripheralDevice device;
    bluetooth::BlePeripheralDeviceParseAdvData parseAdvData;
    parseAdvData.payload = advPacket.data();
    parseAdvData.length = advPacket.size();
    device.ParseAdvertiserment(parseAdvData);
    CheckParsedAdvPacket(device, advPacket);
    CheckDeviceSetters(provider, device);

    bluetooth::BleScanResultImpl scanResult;
    scanResult.SetPeripheralDevice(device);
    bluetooth::BlePeripheralDevice copiedDevice = scanResult.GetPeripheralDevice();
    if (copiedDevice.GetPayloadLen() != advPacket.size()) {
        HILOGE("BleScanResultImpl peripheral device copy mismatch");
    }
}

// ---- PR5-003 + PR5-005: parcel shapes and stub observers for the BLE stubs ---------------------

static BluetoothBleAdvertiserServer &BleAdvertiserFuzzServer()
{
    // Process-lifetime instance: the server keeps the callback in its own observer list.
    static BluetoothBleAdvertiserServer *server = new BluetoothBleAdvertiserServer();
    return *server;
}

static sptr<FuzzBleAdvertiseCallbackStub> &BleAdvertiseFuzzCallback()
{
    // One callback for the whole process keeps observers_/applications bounded across inputs.
    static sptr<FuzzBleAdvertiseCallbackStub> callback = new FuzzBleAdvertiseCallbackStub();
    return callback;
}

void FuzzBleAdvertiserOps(FuzzedDataProvider &provider)
{
    BluetoothBleAdvertiserServer &advServer = BleAdvertiserFuzzServer();
    sptr<FuzzBleAdvertiseCallbackStub> callback = BleAdvertiseFuzzCallback();
    sptr<IRemoteObject> callbackObject = callback->AsObject();
    const std::u16string descriptor = BluetoothBleAdvertiserStub::GetDescriptor();
    CheckRemoteObjectRoundTrip(callbackObject, descriptor);
    for (uint8_t round = 0; round < BLE_OPS_PER_INPUT && provider.remaining_bytes() > 0; round++) {
        AdvOp op = static_cast<AdvOp>(provider.ConsumeIntegralInRange<uint8_t>(0, BLE_ADV_OP_COUNT - 1));
        MessageParcel datas;
        MessageParcel reply;
        datas.WriteInterfaceToken(descriptor);
        uint32_t code = BluetoothBleAdvertiserInterfaceCode::BLE_START_ADVERTISING;
        if (!BuildAdvOpParcelFirst(op, provider, datas, callbackObject, code)) {
            continue;
        }
        BuildAdvOpParcelSecond(op, provider, datas, callbackObject, code);
        Invoke(advServer, code, datas, reply);
    }
    // Leave no registration behind on the process-lifetime server: the next input registers it again.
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
        CentralOp op = static_cast<CentralOp>(provider.ConsumeIntegralInRange<uint8_t>(0, BLE_CENTRAL_OP_COUNT - 1));
        MessageParcel datas;
        MessageParcel reply;
        MessageOption option;
        datas.WriteInterfaceToken(descriptor);
        uint32_t code = BluetoothBleCentralManagerInterfaceCode::BLE_STOP_SCAN;
        if (!BuildCentralOpParcel(op, provider, datas, callbackObject, code)) {
            continue;
        }
        server.OnRemoteRequest(code, datas, reply, option);
        LogReply(code, reply);
    }
}

BluetoothBleCentralManagerServer &BleCentralFuzzServer()
{
    // Function-local static: built lazily on first use and intentionally never deleted.
    static BluetoothBleCentralManagerServer *server = new BluetoothBleCentralManagerServer();
    // Init only builds the scanner state machine and its timer; it does not touch the adapter or stack.
    // Without it SendMessage() drops every event (isStarted_ is false), so the STOP_EVENT path is dead.
    static bool stateMachineInitialized = [](BluetoothBleCentralManagerServer *instance) {
        wptr<BluetoothBleCentralManagerServer> owner;
        instance->Init(owner);
        return true;
    }(server);
    (void)stateMachineInitialized;
    static bool probed = []() {
        auto adapterManager = bluetooth::IAdapterManager::GetInstance();
        HILOGI("pr6 ble probe: ble=%{public}d classic=%{public}d bleState=%{public}d brState=%{public}d",
            adapterManager->GetBleAdapterInterface() != nullptr ? 1 : 0,
            adapterManager->GetClassicAdapterInterface() != nullptr ? 1 : 0,
            static_cast<int>(adapterManager->GetState(bluetooth::BTTransport::ADAPTER_BLE)),
            static_cast<int>(adapterManager->GetState(bluetooth::BTTransport::ADAPTER_BREDR)));
        return true;
    }();
    (void)probed;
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
