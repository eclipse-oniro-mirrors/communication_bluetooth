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

#include "bleproxy_fuzzer.h"

#include <cstddef>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "bluetooth_ble_advertise_callback_stub.h"
#include "bluetooth_ble_advertiser_data.h"
#include "bluetooth_ble_advertiser_proxy.h"
#include "bluetooth_ble_advertiser_settings.h"
#include "bluetooth_ble_central_manager_callback_stub.h"
#include "bluetooth_ble_central_manager_proxy.h"
#include "bluetooth_ble_peripheral_observer_stub.h"
#include "bluetooth_ble_scan_filter.h"
#include "bluetooth_ble_scan_result.h"
#include "bluetooth_ble_scan_settings.h"
#include "bluetooth_raw_address.h"
#include "bluetooth_service_ipc_interface_code.h"
#include "bt_def.h"
#include "bt_uuid.h"
#include "../ipc_proxy_fuzz_utils.h"
#include "../../bt_utils/fuzztest_utils.h"
#include "fuzzer/FuzzedDataProvider.h"

namespace OHOS {
namespace Bluetooth {
namespace {
// Only the codes registered in the matching callback stub .cpp are listed.
constexpr uint32_t CENTRAL_CALLBACK_CODES[] = {
    static_cast<uint32_t>(
        BluetoothBleCentralManagerCallbackInterfaceCode::BT_BLE_CENTRAL_MANAGER_CALLBACK),
    static_cast<uint32_t>(
        BluetoothBleCentralManagerCallbackInterfaceCode::BT_BLE_CENTRAL_MANAGER_BLE_BATCH_CALLBACK),
    static_cast<uint32_t>(
        BluetoothBleCentralManagerCallbackInterfaceCode::BT_BLE_CENTRAL_MANAGER_CALLBACK_SCAN_FAILED),
    static_cast<uint32_t>(
        BluetoothBleCentralManagerCallbackInterfaceCode::BT_BLE_LPDEVICE_CALLBACK_NOTIFY_MSG_REPORT),
};
constexpr uint32_t ADVERTISE_CALLBACK_CODES[] = {
    static_cast<uint32_t>(
        BluetoothBleAdvertiseCallbackInterfaceCode::BT_BLE_ADVERTISE_CALLBACK_AUTO_STOP_EVENT),
    static_cast<uint32_t>(
        BluetoothBleAdvertiseCallbackInterfaceCode::BT_BLE_ADVERTISE_CALLBACK_START_RESULT_EVENT),
    static_cast<uint32_t>(
        BluetoothBleAdvertiseCallbackInterfaceCode::BT_BLE_ADVERTISE_CALLBACK_ENABLE_RESULT_EVENT),
    static_cast<uint32_t>(
        BluetoothBleAdvertiseCallbackInterfaceCode::BT_BLE_ADVERTISE_CALLBACK_DISABLE_RESULT_EVENT),
    static_cast<uint32_t>(
        BluetoothBleAdvertiseCallbackInterfaceCode::BT_BLE_ADVERTISE_CALLBACK_STOP_RESULT_EVENT),
    static_cast<uint32_t>(
        BluetoothBleAdvertiseCallbackInterfaceCode::BT_BLE_ADVERTISE_CALLBACK_SET_ADV_DATA),
    static_cast<uint32_t>(
        BluetoothBleAdvertiseCallbackInterfaceCode::BT_BLE_ADVERTISE_CALLBACK_CHANGE_ADV_RESULT),
};
constexpr uint32_t PERIPHERAL_OBSERVER_CODES[] = {
    static_cast<uint32_t>(
        BluetoothBlePeripheralObserverInterfaceCode::BLE_ON_READ_REMOTE_RSSI_EVENT),
    static_cast<uint32_t>(
        BluetoothBlePeripheralObserverInterfaceCode::BLE_PAIR_STATUS_CHANGED),
    static_cast<uint32_t>(
        BluetoothBlePeripheralObserverInterfaceCode::BLE_ACL_STATE_CHANGED),
};
constexpr bluetooth::BleAppType BLE_APP_TYPES[] = {
    bluetooth::INNER_BLE_NO_RANGING_TYPE,
    bluetooth::INNER_BLE_RANGING_TOUCH,
    bluetooth::INNER_BLE_RANGING_APPROACH,
};
constexpr bluetooth::SetAdvDataType ADV_DATA_TYPES[] = {
    bluetooth::SET_ADV_DATA_BOTH,
    bluetooth::SET_ADV_DATA_ONLY_ADV,
    bluetooth::SET_ADV_DATA_ONLY_RSP,
};

// Empty interface implementations: the proxies only forward AsObject() over IPC; callbacks never fire here.
class CentralCallbackNoop : public BluetoothBleCentralManagerCallBackStub {
public:
    void OnScanCallback(const BluetoothBleScanResult &, uint8_t) override {}
    void OnBleBatchScanResultsEvent(std::vector<BluetoothBleScanResult> &) override {}
    void OnStartOrStopScanEvent(int, bool) override {}
    void OnNotifyMsgReportFromLpDevice(const bluetooth::Uuid &, int, const std::vector<uint8_t> &) override {}
};

class AdvertiseCallbackNoop : public BluetoothBleAdvertiseCallbackStub {
public:
    void OnAutoStopAdvEvent(int32_t) override {}
    void OnStartResultEvent(int32_t, int32_t, int32_t) override {}
    void OnEnableResultEvent(int32_t, int32_t) override {}
    void OnDisableResultEvent(int32_t, int32_t) override {}
    void OnStopResultEvent(int32_t, int32_t) override {}
    void OnSetAdvDataEvent(int32_t, int32_t, bluetooth::SetAdvDataType) override {}
    void OnChangeAdvResultEvent(int32_t, int32_t) override {}
};

class PeripheralObserverNoop : public BluetoothBlePeripheralObserverStub {
public:
    void OnReadRemoteRssiEvent(const BluetoothRawAddress &, int, int) override {}
    void OnPairStatusChanged(const int32_t, const BluetoothRawAddress &, int, int, const std::string &) override {}
    void OnAclStateChanged(const BluetoothRawAddress &, int, unsigned int) override {}
};

struct BleArgs {
    int32_t scannerId {};
    int32_t outScannerId {};
    int32_t advHandle {};
    int32_t outAdvHandle {};
    uint8_t advHandleU8 {};
    uint16_t duration {};
    uint32_t filterAction {};
    uint8_t freezeType {};
    int32_t value {};
    int8_t advPower {};
    bool flag {};
    bool isValid {};
    std::vector<uint8_t> payload;
    std::set<int> pidSetEmpty;
    std::set<int> pidSetSingle;
    std::set<int> pidSetMax;
    std::vector<BluetoothBleScanFilter> filtersEmpty;
    std::vector<BluetoothBleScanFilter> filtersSingle;
    std::vector<BluetoothBleScanFilter> filtersMax;
    BluetoothBleScanSettings settings;
    BluetoothLpDeviceParamSet paramSet;
    BluetoothBleAdvertiserSettings advSettings;
    BluetoothBleAdvertiserData advData;
    BluetoothBleAdvertiserData scanResponse;
    bluetooth::Uuid uuid;
    sptr<IBluetoothBleCentralManagerCallback> centralCallback;
    sptr<IBluetoothBleAdvertiseCallback> advCallback;
};

std::vector<BluetoothBleScanFilter> MakeScanFilters(FuzzedDataProvider &provider, size_t count)
{
    std::vector<BluetoothBleScanFilter> filters;
    filters.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        BluetoothBleScanFilter filter;
        filter.SetDeviceId(Fuzz::ConsumeAddress(provider));
        filter.SetAddressType(provider.ConsumeIntegral<uint8_t>());
        filter.SetRawAddressType(provider.ConsumeIntegral<uint8_t>());
        filter.SetIrk(provider.ConsumeBytes<uint8_t>(BLE_FUZZ_IRK_MAX_LEN));
        filter.SetName(Fuzz::ConsumeShortString(provider));
        filter.SetServiceData(provider.ConsumeBytes<uint8_t>(BLE_FUZZ_PAYLOAD_MAX_LEN));
        filter.SetManufacturerId(provider.ConsumeIntegral<uint16_t>());
        filter.SetManufactureData(provider.ConsumeBytes<uint8_t>(BLE_FUZZ_PAYLOAD_MAX_LEN));
        filter.SetAdvIndReportFlag(provider.ConsumeBool());
        filter.SetFilterIndex(provider.ConsumeIntegral<uint8_t>());
        filter.SetRssiThreshold(provider.ConsumeIntegral<int32_t>());
        filters.push_back(filter);
    }
    return filters;
}

void FillScanSettings(BluetoothBleScanSettings &settings, FuzzedDataProvider &provider)
{
    settings.SetReportDelay(provider.ConsumeIntegral<long>());
    settings.SetScanMode(provider.ConsumeIntegral<int>());
    settings.SetReportMode(provider.ConsumeIntegral<int>());
    settings.SetLegacy(provider.ConsumeBool());
    settings.SetPhy(provider.ConsumeIntegral<int>());
    settings.SetCallbackType(provider.ConsumeIntegral<uint8_t>());
    settings.SetSensitivityMode(provider.ConsumeIntegral<uint8_t>());
    settings.SetMatchTrackAdvType(provider.ConsumeIntegral<uint8_t>());
    settings.SetEnhanceMode(provider.ConsumeIntegral<int>(), provider.ConsumeIntegral<int64_t>());
}

void FillAdvSettings(BluetoothBleAdvertiserSettings &settings, FuzzedDataProvider &provider)
{
    settings.SetConnectable(provider.ConsumeBool());
    settings.SetLegacyMode(provider.ConsumeBool());
    settings.SetInterval(provider.ConsumeIntegral<uint16_t>());
    settings.SetTxPower(provider.ConsumeIntegral<int8_t>());
    settings.SetPrimaryPhy(provider.ConsumeIntegral<int>());
    settings.SetSecondaryPhy(provider.ConsumeIntegral<int>());
}

void FillAdvData(BluetoothBleAdvertiserData &data, FuzzedDataProvider &provider, const std::string &text)
{
    data.SetAdvFlag(provider.ConsumeIntegral<uint8_t>());
    data.SetPayload(text);
    data.SetIncludeDeviceName(provider.ConsumeBool());
    data.SetIncludeTxPower(provider.ConsumeBool());
    data.AddManufacturerData(BLE_FUZZ_MANUFACTURER_ID, text);
    data.AddServiceData(bluetooth::Uuid(), text);
    data.AddServiceUuid(bluetooth::Uuid());
}

void FillBleArgs(BleArgs &args, FuzzedDataProvider &provider)
{
    const std::string text = Fuzz::ConsumeShortString(provider);
    args.scannerId = provider.ConsumeIntegral<int32_t>();
    args.advHandle = provider.ConsumeIntegral<int32_t>();
    args.advHandleU8 = provider.ConsumeIntegral<uint8_t>();
    args.duration = provider.ConsumeIntegral<uint16_t>();
    args.filterAction = provider.ConsumeIntegral<uint32_t>();
    args.freezeType = provider.ConsumeIntegral<uint8_t>();
    args.value = provider.ConsumeIntegral<int32_t>();
    args.flag = provider.ConsumeBool();
    args.payload = provider.ConsumeBytes<uint8_t>(BLE_FUZZ_PAYLOAD_MAX_LEN);
    args.pidSetSingle.insert(provider.ConsumeIntegral<int32_t>());
    for (size_t i = 0; i < BLE_FUZZ_LIST_COUNT_MAX; ++i) {
        args.pidSetMax.insert(provider.ConsumeIntegral<int32_t>());
    }
    args.filtersEmpty = MakeScanFilters(provider, BLE_FUZZ_LIST_COUNT_EMPTY);
    args.filtersSingle = MakeScanFilters(provider, BLE_FUZZ_LIST_COUNT_SINGLE);
    args.filtersMax = MakeScanFilters(provider, BLE_FUZZ_LIST_COUNT_MAX);
    FillScanSettings(args.settings, provider);
    FillScanSettings(args.paramSet.btScanSettings, provider);
    FillAdvSettings(args.advSettings, provider);
    FillAdvSettings(args.paramSet.btAdvSettings, provider);
    FillAdvData(args.advData, provider, text);
    FillAdvData(args.scanResponse, provider, text);
    args.paramSet.fieldValidFlagBit = bluetooth::BLE_LPDEVICE_SCAN_SETTING_VALID_BIT |
        bluetooth::BLE_LPDEVICE_SCAN_FILTER_VALID_BIT | bluetooth::BLE_LPDEVICE_ADV_SETTING_VALID_BIT |
        bluetooth::BLE_LPDEVICE_ADVDATA_VALID_BIT | bluetooth::BLE_LPDEVICE_RESPDATA_VALID_BIT |
        bluetooth::BLE_LPDEVICE_ADV_DEVICEINFO_VALID_BIT;
    args.paramSet.btScanFilters = args.filtersMax;
    FillAdvData(args.paramSet.btAdvData, provider, text);
    FillAdvData(args.paramSet.btRespData, provider, text);
    args.paramSet.uuid = args.uuid;
    BluetoothActiveDeviceInfo activeDevice;
    activeDevice.deviceId = provider.ConsumeBytes<int8_t>(BLE_FUZZ_ACTIVE_DEVICE_ID_MAX_LEN);
    activeDevice.status = provider.ConsumeIntegral<int32_t>();
    activeDevice.timeOut = provider.ConsumeIntegral<int32_t>();
    args.paramSet.activeDeviceInfos.push_back(activeDevice);
    args.paramSet.deliveryMode = provider.ConsumeIntegral<int32_t>();
    args.paramSet.advHandle = args.advHandle;
    args.paramSet.duration = args.duration;
    args.centralCallback = new CentralCallbackNoop();
    args.advCallback = new AdvertiseCallbackNoop();
}
} // namespace

void DriveCentralRegistration(BluetoothBleCentralManagerProxy &proxy, BleArgs &args)
{
    proxy.RegisterBleCentralManagerCallback(args.outScannerId, args.flag, args.centralCallback);
    proxy.DeregisterBleCentralManagerCallback(args.scannerId, args.centralCallback);
}

void DriveCentralScan(BluetoothBleCentralManagerProxy &proxy, BleArgs &args)
{
    proxy.StartScan(args.scannerId, args.settings, args.filtersEmpty, args.flag);
    proxy.StartScan(args.scannerId, args.settings, args.filtersSingle, args.flag);
    proxy.StartScan(args.scannerId, args.settings, args.filtersMax, args.flag);
    proxy.StopScan(args.scannerId);
    proxy.RemoveScanFilter(args.scannerId);
    proxy.ChangeScanParams(args.scannerId, args.settings, args.filtersEmpty, args.filterAction);
    proxy.ChangeScanParams(args.scannerId, args.settings, args.filtersSingle, args.filterAction);
    proxy.ChangeScanParams(args.scannerId, args.settings, args.filtersMax, args.filterAction);
    proxy.FlushBatchScanResults(args.scannerId);
}

void DriveCentralLpDevice(BluetoothBleCentralManagerProxy &proxy, BleArgs &args)
{
    proxy.SetLpDeviceAdvParam(args.value, args.value, args.value, args.value, args.advHandle);
    proxy.SetScanReportChannelToLpDevice(args.scannerId, args.flag);
    proxy.EnableSyncDataToLpDevice();
    proxy.DisableSyncDataToLpDevice();
    proxy.SendParamsToLpDevice(args.payload, args.value);
    proxy.IsLpDeviceAvailable();
    args.paramSet.btScanFilters = args.filtersEmpty;
    proxy.SetLpDeviceParam(args.paramSet);
    args.paramSet.btScanFilters = args.filtersSingle;
    proxy.SetLpDeviceParam(args.paramSet);
    args.paramSet.btScanFilters = args.filtersMax;
    proxy.SetLpDeviceParam(args.paramSet);
    proxy.RemoveLpDeviceParam(args.uuid);
}

void DriveCentralMisc(BluetoothBleCentralManagerProxy &proxy, BleArgs &args)
{
    proxy.FreezeByRss(args.pidSetEmpty, args.flag, args.freezeType);
    proxy.FreezeByRss(args.pidSetSingle, args.flag, args.freezeType);
    proxy.FreezeByRss(args.pidSetMax, args.flag, args.freezeType);
    proxy.ResetAllProxy();
    proxy.IsValidScannerId(args.scannerId, args.isValid);
}

void DriveAdvertiserRegistration(BluetoothBleAdvertiserProxy &proxy, BleArgs &args)
{
    proxy.RegisterBleAdvertiserCallback(args.advCallback);
    proxy.DeregisterBleAdvertiserCallback(args.advCallback);
    proxy.StartAdvertising(args.advSettings, args.advData, args.scanResponse, args.advHandle,
        args.duration, args.flag);
    proxy.GetAdvertiserHandle(args.outAdvHandle, args.advCallback);
}

void DriveAdvertiserControl(BluetoothBleAdvertiserProxy &proxy, BleArgs &args)
{
    proxy.EnableAdvertising(args.advHandleU8, args.duration);
    proxy.DisableAdvertising(args.advHandleU8);
    proxy.StopAdvertising(args.advHandle);
    proxy.Close(args.advHandle);
}

void DriveAdvertiserData(BluetoothBleAdvertiserProxy &proxy, BleArgs &args)
{
    for (size_t i = 0; i < sizeof(ADV_DATA_TYPES) / sizeof(ADV_DATA_TYPES[0]); ++i) {
        proxy.SetAdvertisingData(args.advData, args.scanResponse, args.advHandle, ADV_DATA_TYPES[i]);
    }
    proxy.ChangeAdvertisingParams(args.advHandleU8, args.advSettings);
    for (size_t i = 0; i < sizeof(BLE_APP_TYPES) / sizeof(BLE_APP_TYPES[0]); ++i) {
        proxy.GetAdvPowerForRangingBusiness(BLE_APP_TYPES[i], args.advPower);
        proxy.BleRestoreRangingAntSwitch(BLE_APP_TYPES[i]);
    }
}

void DriveBleStubs(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    CentralCallbackNoop centralCallback;
    AdvertiseCallbackNoop advertiseCallback;
    PeripheralObserverNoop peripheralObserver;
    Fuzz::DriveStubCodes(centralCallback, CENTRAL_CALLBACK_CODES,
        sizeof(CENTRAL_CALLBACK_CODES) / sizeof(CENTRAL_CALLBACK_CODES[0]), provider);
    Fuzz::DriveStubCodes(advertiseCallback, ADVERTISE_CALLBACK_CODES,
        sizeof(ADVERTISE_CALLBACK_CODES) / sizeof(ADVERTISE_CALLBACK_CODES[0]), provider);
    Fuzz::DriveStubCodes(peripheralObserver, PERIPHERAL_OBSERVER_CODES,
        sizeof(PERIPHERAL_OBSERVER_CODES) / sizeof(PERIPHERAL_OBSERVER_CODES[0]), provider);
}

void FuzzBleProxies(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    uint32_t seed = provider.ConsumeIntegral<uint32_t>();
    sptr<Fuzz::FuzzRemoteObject> centralRemote = new Fuzz::FuzzRemoteObject(
        IBluetoothBleCentralManager::GetDescriptor(), Fuzz::IpcDomain::BLE_CENTRAL, seed);
    sptr<Fuzz::FuzzRemoteObject> advertiserRemote = new Fuzz::FuzzRemoteObject(
        IBluetoothBleAdvertiser::GetDescriptor(), Fuzz::IpcDomain::BLE_ADVERTISER, seed);
    sptr<IRemoteObject> centralObject = centralRemote;
    sptr<IRemoteObject> advertiserObject = advertiserRemote;
    BluetoothBleCentralManagerProxy centralProxy(centralObject);
    BluetoothBleAdvertiserProxy advertiserProxy(advertiserObject);
    BleArgs args;
    FillBleArgs(args, provider);
    DriveCentralRegistration(centralProxy, args);
    DriveCentralScan(centralProxy, args);
    DriveCentralLpDevice(centralProxy, args);
    DriveCentralMisc(centralProxy, args);
    DriveAdvertiserRegistration(advertiserProxy, args);
    DriveAdvertiserControl(advertiserProxy, args);
    DriveAdvertiserData(advertiserProxy, args);
    DriveBleStubs(data, size);
}
} // namespace Bluetooth
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < OHOS::FUZZ_DATA_LEN) {
        return 0;
    }
    OHOS::Bluetooth::FuzzBleProxies(data, size);
    return 0;
}
