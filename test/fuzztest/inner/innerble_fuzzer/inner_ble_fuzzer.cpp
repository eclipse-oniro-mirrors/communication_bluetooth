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

#include "inner_ble_fuzzer.h"

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "ohos_bt_def.h"

#include "bluetooth_ble_advertiser.h"
#include "bluetooth_ble_central_manager.h"
#include "bluetooth_host.h"
#include "bluetooth_log.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "inner_api_fuzz_utils.h"

namespace OHOS {
namespace Bluetooth {
namespace {
using Fuzz::ConsumeBytes;
using Fuzz::ConsumeUuidString;
using Fuzz::UseResult;


constexpr int32_t SCAN_MODE_MAX = 3;
constexpr int32_t REPORT_MODE_MAX = 3;
constexpr int32_t PHY_MAX = 8;
constexpr int32_t CALLBACK_TYPE_MAX = 4;
constexpr int32_t SENSITIVITY_MAX = 4;
constexpr int32_t ADV_INTERVAL_MAX = 0xFFFF;
constexpr int32_t DURATION_MAX = 0xFFFF;
constexpr int32_t LP_PARAM_MAX = 0xFFFF;
constexpr int32_t FILTER_ACTION_MAX = 3;
constexpr int32_t VECTOR_LEN_MAX = 6;
constexpr int32_t TX_POWER_MAX = 0x7F;

class FuzzCentralManagerCallback : public BleCentralManagerCallback {
public:
    void OnScanCallback(const BleScanResult &) override
    {}
    void OnFoundOrLostCallback(const BleScanResult &, uint8_t) override
    {}
    void OnBleBatchScanResultsEvent(const std::vector<BleScanResult> &) override
    {}
    void OnStartOrStopScanEvent(int, bool) override
    {}
};

class FuzzAdvertiseCallback : public BleAdvertiseCallback {
public:
    void OnStartResultEvent(int, int) override
    {}
    void OnEnableResultEvent(int, int) override
    {}
    void OnDisableResultEvent(int, int) override
    {}
    void OnStopResultEvent(int, int) override
    {}
    void OnSetAdvDataEvent(int) override
    {}
    void OnGetAdvHandleEvent(int, int) override
    {}
    void OnChangeAdvResultEvent(int, int) override
    {}
};

std::string UuidText(FuzzedDataProvider &provider)
{
    return ConsumeUuidString(provider);
}

BleScanSettings MakeScanSettings(FuzzedDataProvider &provider)
{
    BleScanSettings settings;
    settings.SetReportDelay(provider.ConsumeIntegralInRange<long>(0, ADV_INTERVAL_MAX));
    settings.SetScanMode(provider.ConsumeIntegralInRange<int32_t>(0, SCAN_MODE_MAX));
    settings.SetReportMode(provider.ConsumeIntegralInRange<int32_t>(0, REPORT_MODE_MAX));
    settings.SetLegacy(provider.ConsumeBool());
    settings.SetPhy(provider.ConsumeIntegralInRange<int32_t>(0, PHY_MAX));
    settings.SetCallbackType(static_cast<uint8_t>(provider.ConsumeIntegralInRange<int32_t>(0, CALLBACK_TYPE_MAX)));
    settings.SetSensitivityMode(static_cast<uint8_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, SENSITIVITY_MAX)));
    settings.SetMatchTrackAdvType(static_cast<uint8_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, SENSITIVITY_MAX)));
    settings.SetEnhanceMode(provider.ConsumeIntegralInRange<int32_t>(0, SENSITIVITY_MAX),
        provider.ConsumeIntegral<int64_t>());
    return settings;
}

BleScanFilter MakeScanFilter(FuzzedDataProvider &provider)
{
    BleScanFilter filter;
    filter.SetDeviceId(ConsumeUuidString(provider));
    filter.SetAddressType(static_cast<uint8_t>(provider.ConsumeIntegralInRange<int32_t>(0, SCAN_MODE_MAX)));
    filter.SetRawAddressType(static_cast<uint8_t>(provider.ConsumeIntegralInRange<int32_t>(0, SCAN_MODE_MAX)));
    filter.SetIrk(ConsumeBytes(provider));
    filter.SetName(ConsumeUuidString(provider));
    filter.SetServiceUuid(UUID::FromString(UuidText(provider)));
    filter.SetServiceUuidMask(UUID::FromString(UuidText(provider)));
    filter.SetServiceSolicitationUuid(UUID::FromString(UuidText(provider)));
    filter.SetServiceData(ConsumeBytes(provider));
    filter.SetServiceDataMask(ConsumeBytes(provider));
    filter.SetManufacturerId(static_cast<uint16_t>(provider.ConsumeIntegralInRange<int32_t>(0, ADV_INTERVAL_MAX)));
    filter.SetManufactureData(ConsumeBytes(provider));
    filter.SetAdvIndReportFlag(provider.ConsumeBool());
    filter.SetFilterIndex(static_cast<uint8_t>(provider.ConsumeIntegralInRange<int32_t>(0, CALLBACK_TYPE_MAX)));
    filter.SetRssiThreshold(provider.ConsumeIntegralInRange<int32_t>(0, TX_POWER_MAX));
    return filter;
}

BleAdvertiserSettings MakeAdvSettings(FuzzedDataProvider &provider)
{
    BleAdvertiserSettings settings;
    settings.SetConnectable(provider.ConsumeBool());
    settings.SetLegacyMode(provider.ConsumeBool());
    settings.SetInterval(static_cast<uint16_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, ADV_INTERVAL_MAX)));
    settings.SetTxPower(static_cast<int8_t>(provider.ConsumeIntegralInRange<int32_t>(0, TX_POWER_MAX)));
    settings.SetPrimaryPhy(provider.ConsumeIntegralInRange<int32_t>(0, PHY_MAX));
    settings.SetSecondaryPhy(provider.ConsumeIntegralInRange<int32_t>(0, PHY_MAX));
    std::array<uint8_t, OHOS_BD_ADDR_LEN> addr = {0};
    addr[0] = provider.ConsumeIntegral<uint8_t>();
    settings.SetOwnAddr(addr);
    UseResult(settings.IsConnectable());
    UseResult(settings.IsLegacyMode());
    UseResult(settings.GetInterval());
    UseResult(settings.GetTxPower());
    return settings;
}

BleAdvertiserData MakeAdvData(FuzzedDataProvider &provider)
{
    BleAdvertiserData data;
    data.AddManufacturerData(static_cast<uint16_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, ADV_INTERVAL_MAX)), ConsumeUuidString(provider));
    data.AddServiceData(ParcelUuid::FromString(UuidText(provider)), ConsumeUuidString(provider));
    data.AddServiceUuid(ParcelUuid::FromString(UuidText(provider)));
    data.SetAdvFlag(provider.ConsumeIntegral<uint8_t>());
    data.SetIncludeDeviceName(provider.ConsumeBool());
    data.SetAdvertiseName(ConsumeUuidString(provider));
    data.SetIncludeTxPower(provider.ConsumeBool());
    UseResult(static_cast<int64_t>(data.GetManufacturerData().size()));
    UseResult(static_cast<int64_t>(data.GetServiceData().size()));
    UseResult(static_cast<int64_t>(data.GetServiceUuids().size()));
    UseResult(data.GetAdvFlag());
    UseResult(data.GetIncludeDeviceName());
    UseResult(data.HasAdvertiseName());
    UseResult(data.GetIncludeTxPower());
    return data;
}

void OpCentralScan(FuzzedDataProvider &provider)
{
    auto callback = std::make_shared<FuzzCentralManagerCallback>();
    BleCentralManager manager(callback, provider.ConsumeBool());
    BleScanSettings settings = MakeScanSettings(provider);
    std::vector<BleScanFilter> filters;
    int32_t count = provider.ConsumeIntegralInRange<int32_t>(0, VECTOR_LEN_MAX);
    for (int32_t i = 0; i < count; i++) {
        filters.push_back(MakeScanFilter(provider));
    }
    UseResult(manager.StartScan(settings, filters));
    manager.CheckValidScannerId();
    UseResult(manager.ChangeScanParams(settings, filters,
        static_cast<uint32_t>(provider.ConsumeIntegralInRange<int32_t>(0, FILTER_ACTION_MAX))));
    UseResult(manager.FlushBatchScanResults());
    UseResult(manager.StopScan());
}

void OpCentralLp(FuzzedDataProvider &provider)
{
    auto callback = std::make_shared<FuzzCentralManagerCallback>();
    BleCentralManager manager(callback);
    manager.SetNewApiFlag();
    UseResult(manager.SetLpDeviceAdvParam(provider.ConsumeIntegralInRange<int32_t>(0, LP_PARAM_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, LP_PARAM_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, LP_PARAM_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, LP_PARAM_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, LP_PARAM_MAX)));
    UseResult(manager.SetScanReportChannelToLpDevice(provider.ConsumeBool()));
    UseResult(manager.EnableSyncDataToLpDevice());
    UseResult(manager.DisableSyncDataToLpDevice());
    UseResult(manager.SendParamsToLpDevice(ConsumeBytes(provider),
        provider.ConsumeIntegralInRange<int32_t>(0, LP_PARAM_MAX)));
    UseResult(manager.IsLpDeviceAvailable());
    BleLpDeviceParamSet paramSet = {};
    paramSet.deliveryMode = provider.ConsumeIntegralInRange<int32_t>(0, FILTER_ACTION_MAX);
    UseResult(manager.SetLpDeviceParam(paramSet));
    UseResult(manager.RemoveLpDeviceParam(UUID::FromString(UuidText(provider))));
}

void OpScanResultData(FuzzedDataProvider &provider)
{
    BleScanResult result;
    result.AddManufacturerData(static_cast<uint16_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, ADV_INTERVAL_MAX)), ConsumeUuidString(provider));
    result.AddServiceData(UUID::FromString(UuidText(provider)), ConsumeUuidString(provider));
    result.AddServiceUuid(UUID::FromString(UuidText(provider)));
    result.AddAdvertisingData(provider.ConsumeIntegral<uint8_t>(), ConsumeUuidString(provider));
    result.SetPayload(ConsumeUuidString(provider));
    result.SetRssi(static_cast<int8_t>(provider.ConsumeIntegralInRange<int32_t>(-TX_POWER_MAX, TX_POWER_MAX)));
    result.SetTxPowerLevel(static_cast<int8_t>(provider.ConsumeIntegralInRange<int32_t>(-TX_POWER_MAX, TX_POWER_MAX)));
    result.SetConnectable(provider.ConsumeBool());
    result.SetAdvertiseFlag(provider.ConsumeIntegral<uint8_t>());
    result.SetName(ConsumeUuidString(provider));
    result.SetEventType(provider.ConsumeIntegral<uint8_t>());
    result.SetAddress(BluetoothAddress(ConsumeUuidString(provider), 0, 0));
    result.SetTimestamp(static_cast<uint16_t>(provider.ConsumeIntegral<uint16_t>()));
    UseResult(static_cast<int64_t>(result.GetServiceUuids().size()));
    UseResult(static_cast<int64_t>(result.GetManufacturerData().size()));
    UseResult(static_cast<int64_t>(result.GetAdvertisingData().size()));
    UseResult(static_cast<int64_t>(result.GetServiceData().size()));
    UseResult(result.GetRssi());
    UseResult(result.GetTxPowerLevel());
    UseResult(result.IsConnectable());
    UseResult(result.GetAdvertiseFlag());
    UseResult(result.GetName().size());
    UseResult(result.GetEventType());
    UseResult(result.GetTimestamp());
}

void OpAdvertiserStart(FuzzedDataProvider &provider)
{
    std::shared_ptr<BleAdvertiser> advertiser = BleAdvertiser::CreateInstance();
    if (advertiser == nullptr) {
        return;
    }
    auto callback = std::make_shared<FuzzAdvertiseCallback>();
    BleAdvertiserSettings settings = MakeAdvSettings(provider);
    BleAdvertiserData data = MakeAdvData(provider);
    BleAdvertiserData scanResponse = MakeAdvData(provider);
    UseResult(advertiser->StartAdvertising(settings, data, scanResponse,
        static_cast<uint16_t>(provider.ConsumeIntegralInRange<int32_t>(0, DURATION_MAX)), callback));
}

void OpAdvertiserRaw(FuzzedDataProvider &provider)
{
    std::shared_ptr<BleAdvertiser> advertiser = BleAdvertiser::CreateInstance();
    if (advertiser == nullptr) {
        return;
    }
    auto callback = std::make_shared<FuzzAdvertiseCallback>();
    BleAdvertiserSettings settings = MakeAdvSettings(provider);
    UseResult(advertiser->StartAdvertising(settings, ConsumeBytes(provider), ConsumeBytes(provider),
        static_cast<uint16_t>(provider.ConsumeIntegralInRange<int32_t>(0, DURATION_MAX)), callback));
    advertiser->SetAdvertisingData(ConsumeBytes(provider), ConsumeBytes(provider), callback);
    advertiser->SetAdvOrRspData(ConsumeBytes(provider), provider.ConsumeBool(), callback);
    UseResult(advertiser->ChangeAdvertisingParams(static_cast<uint8_t>(provider.ConsumeIntegralInRange<int32_t>(
        0, CALLBACK_TYPE_MAX)), settings));
}

void OpAdvertiserState(FuzzedDataProvider &provider)
{
    std::shared_ptr<BleAdvertiser> advertiser = BleAdvertiser::CreateInstance();
    if (advertiser == nullptr) {
        return;
    }
    auto callback = std::make_shared<FuzzAdvertiseCallback>();
    uint8_t advHandle = static_cast<uint8_t>(provider.ConsumeIntegralInRange<int32_t>(0, CALLBACK_TYPE_MAX));
    UseResult(advertiser->EnableAdvertising(advHandle,
        static_cast<uint16_t>(provider.ConsumeIntegralInRange<int32_t>(0, DURATION_MAX)), callback));
    UseResult(advertiser->DisableAdvertising(advHandle, callback));
    UseResult(advertiser->StopAdvertising(callback));
    UseResult(advertiser->GetAdvHandle(callback));
    UseResult(static_cast<int64_t>(advertiser->GetAdvObserver(advHandle) != nullptr));
    UseResult(static_cast<int64_t>(advertiser->GetAdvObservers().size()));
    UseResult(advertiser->GetAdvPowerForRangingBusiness(BLE_RANGING_TOUCH));
    UseResult(advertiser->BleRestoreRangingAntSwitch(BLE_RANGING_TOUCH));
    advertiser->Close(callback);
}

using OpFunc = void (*)(FuzzedDataProvider &);

constexpr OpFunc OPS[] = {
    OpCentralScan, OpCentralLp, OpScanResultData, OpAdvertiserStart, OpAdvertiserRaw, OpAdvertiserState,
};
constexpr uint32_t OP_TOTAL = sizeof(OPS) / sizeof(OPS[0]);
} // namespace

bool InnerBleFuzzTest(const uint8_t *data, size_t size)
{
    if (data == nullptr || size == 0) {
        return false;
    }
    Fuzz::SeedFakeRemotes();
    FuzzedDataProvider provider(data, size);
    Fuzz::SetFakeBtState(Fuzz::FUZZ_BT_STATE_ON);
    uint32_t op = provider.ConsumeIntegralInRange<uint32_t>(0, OP_TOTAL - 1);
    OPS[op](provider);
    Fuzz::ResetFakeRemotes();
    return true;
}
} // namespace Bluetooth
} // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr || size == 0) {
        return 0;
    }
    OHOS::Bluetooth::InnerBleFuzzTest(data, size);
    return 0;
}
