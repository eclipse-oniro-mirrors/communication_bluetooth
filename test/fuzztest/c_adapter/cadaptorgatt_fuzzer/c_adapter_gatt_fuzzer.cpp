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

#ifndef LOG_TAG
#define LOG_TAG "bt_fuzz_c_adapter_gatt"
#endif

#include "c_adapter_gatt_fuzzer.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

#include "c_adapter_fuzz_utils.h"
#include "bluetooth_log.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "ohos_bt_gatt.h"

namespace OHOS {
namespace Bluetooth {
namespace CAdapterFuzz {
namespace {

constexpr int OP_COUNT = 14;
constexpr int OPS_PER_INPUT = 4;
constexpr int ADV_ID_LIMIT = MAX_BLE_ADV_NUM;
constexpr int INVALID_ADV_ID = -1;
constexpr int INVALID_SCANNER_ID = -1;
constexpr int NAME_MAX_LEN = 32;
constexpr int LP_DATA_MAX = 64;
constexpr int INTERVAL_MAX = 0xFFFF;
constexpr int WINDOW_MAX = 0xFFFF;
constexpr int ADV_HANDLE_LIMIT = MAX_BLE_ADV_NUM;
constexpr int ADV_DURATION_MAX = 0xFFFF;
constexpr int APP_TYPE_MAX = 2;
constexpr int SEND_DATA_TYPE_MAX = 4;
constexpr int SECURITY_MODE_MAX = 3;
constexpr int MAC_ADDR_LEN = 6;
constexpr size_t RPA_POOL_SIZE = 4;
bool g_timerRegistered = false;

const uint8_t RPA_ADDR_POOL[RPA_POOL_SIZE][BD_ADDR_LEN] = {
    {0x41, 0x11, 0x22, 0x33, 0x44, 0x55},
    {0x42, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE},
    {0x43, 0x12, 0x34, 0x56, 0x78, 0x9A},
    {0x44, 0x0F, 0x1E, 0x2D, 0x3C, 0x4B},
};

void FillOwnAddr(FuzzedDataProvider &provider, AdvOwnAddrParams &ownAddr)
{
    size_t index = provider.ConsumeIntegralInRange<size_t>(0, RPA_POOL_SIZE - 1);
    for (size_t i = 0; i < BD_ADDR_LEN; i++) {
        ownAddr.addr[i] = RPA_ADDR_POOL[index][i];
    }
    ownAddr.addrType = BLE_ADDR_RANDOM;
}

void FuzzStackInfo(FuzzedDataProvider &provider)
{
    int initRet = InitBtStack();
    int enableRet = EnableBtStack();
    int disableRet = DisableBtStack();
    HILOGI("stack init: %{public}d enable: %{public}d disable: %{public}d", initRet, enableRet, disableRet);
    std::array<char, NAME_MAX_LEN> name {};
    size_t len = provider.ConsumeIntegralInRange<size_t>(0, NAME_MAX_LEN - 1);
    auto bytes = provider.ConsumeBytes<char>(len);
    for (size_t i = 0; i < bytes.size(); i++) {
        name[i] = bytes[i];
    }
    int ret = SetDeviceName(name.data(), static_cast<unsigned int>(bytes.size()));
    HILOGI("SetDeviceName ret: %{public}d", ret);
}

void FuzzAdvData(FuzzedDataProvider &provider)
{
    std::array<uint8_t, MAX_ADV_DATA_LEN> advStorage {};
    std::array<uint8_t, MAX_ADV_DATA_LEN> rspStorage {};
    StartAdvRawData rawData {};
    FillRawData(provider, rawData, advStorage, rspStorage);
    int advId = provider.ConsumeIntegralInRange<int>(0, ADV_ID_LIMIT - 1);
    int ret = BleSetAdvData(advId, rawData);
    int invalidRet = BleSetAdvData(INVALID_ADV_ID, rawData);
    HILOGI("BleSetAdvData ret: %{public}d invalid: %{public}d", ret, invalidRet);
}

void FuzzAdvControl(FuzzedDataProvider &provider)
{
    int advId = provider.ConsumeIntegralInRange<int>(0, ADV_ID_LIMIT - 1);
    BleAdvParams params {};
    FillAdvParams(provider, params);
    int stopRet = BleStopAdv(advId);
    int enableRet = BleEnableAdvEx(advId);
    int disableRet = BleDisableAdvEx(advId);
    int handle = 0;
    int handleRet = GetAdvHandle(advId, &handle);
    int changeRet = BleChangeAdvParams(advId, params);
    HILOGI("adv control stop: %{public}d enable: %{public}d disable: %{public}d", stopRet, enableRet, disableRet);
    HILOGI("adv handle ret: %{public}d value: %{public}d change: %{public}d", handleRet, handle, changeRet);
}

void FuzzStartAdvEx(FuzzedDataProvider &provider)
{
    std::array<uint8_t, MAX_ADV_DATA_LEN> advStorage {};
    std::array<uint8_t, MAX_ADV_DATA_LEN> rspStorage {};
    StartAdvRawData rawData {};
    FillRawData(provider, rawData, advStorage, rspStorage);
    BleAdvParams params {};
    FillAdvParams(provider, params);
    int advId = INVALID_ADV_ID;
    int ret = BleStartAdvEx(&advId, rawData, params);
    HILOGI("BleStartAdvEx ret: %{public}d advId: %{public}d", ret, advId);
}

void FuzzStartAdvWithAddr(FuzzedDataProvider &provider)
{
    std::array<uint8_t, MAX_ADV_DATA_LEN> advStorage {};
    std::array<uint8_t, MAX_ADV_DATA_LEN> rspStorage {};
    StartAdvRawData rawData {};
    FillRawData(provider, rawData, advStorage, rspStorage);
    BleAdvParams params {};
    FillAdvParams(provider, params);
    AdvOwnAddrParams ownAddr {};
    FillOwnAddr(provider, ownAddr);
    if (!provider.ConsumeBool()) {
        ownAddr.addrType = static_cast<BleAddrType>(0);
    }
    int advId = INVALID_ADV_ID;
    int ret = BleStartAdvWithAddr(&advId, &rawData, &params, &ownAddr);
    HILOGI("BleStartAdvWithAddr ret: %{public}d advId: %{public}d", ret, advId);
}

void FuzzLegacyScan(FuzzedDataProvider &provider)
{
    BleScanParams params {};
    params.scanInterval = provider.ConsumeIntegral<unsigned short>();
    params.scanWindow = provider.ConsumeIntegral<unsigned short>();
    params.scanType = provider.ConsumeIntegral<unsigned char>();
    params.scanPhy = provider.ConsumeIntegral<unsigned char>();
    params.scanFilterPolicy = provider.ConsumeIntegral<unsigned char>();
    int32_t scannerId = CurrentScannerId();
    int setRet = BleSetScanParameters(scannerId, &params);
    int invalidSetRet = BleSetScanParameters(INVALID_SCANNER_ID, &params);
    int startRet = BleStartScan();
    int stopRet = BleStopScan(scannerId);
    int invalidStopRet = BleStopScan(INVALID_SCANNER_ID);
    HILOGI("legacy scan set: %{public}d invalid: %{public}d", setRet, invalidSetRet);
    HILOGI("legacy scan start: %{public}d stop: %{public}d invalidStop: %{public}d",
        startRet, stopRet, invalidStopRet);
}

void FuzzScanEx(FuzzedDataProvider &provider)
{
    BleScanConfigs configs {};
    FillScanConfigs(provider, configs);
    ScanFilterStorage storage {};
    FillScanFilters(provider, storage);
    int32_t scannerId = CurrentScannerId();
    const BleScanNativeFilter *filter = storage.count == 0 ? nullptr : storage.filters.data();
    int ret = BleStartScanEx(scannerId, &configs, filter, storage.count);
    int changeRet = BleChangeScanParams(scannerId, &configs, filter, storage.count, 0);
    int stopRet = BleStopScan(scannerId);
    int invalidRet = BleStartScanEx(INVALID_SCANNER_ID, &configs, filter, storage.count);
    HILOGI("scan ex start: %{public}d change: %{public}d stop: %{public}d invalid: %{public}d",
        ret, changeRet, stopRet, invalidRet);
}

void FuzzLpDeviceParam(FuzzedDataProvider &provider)
{
    LpParamStorage storage {};
    FillLpParam(provider, storage);
    int ret = SetLpDeviceParam(&storage.param);
    int nullRet = SetLpDeviceParam(nullptr);
    std::string uuidText = MakeUuidString(provider);
    BtUuid uuid = MakeBtUuid(uuidText);
    int removeRet = RemoveLpDeviceParam(uuid);
    HILOGI("lp param set: %{public}d null: %{public}d remove: %{public}d", ret, nullRet, removeRet);
}

void FuzzLpDeviceSync(FuzzedDataProvider &provider)
{
    int duration = provider.ConsumeIntegralInRange<int>(0, ADV_DURATION_MAX);
    int maxEvents = provider.ConsumeIntegralInRange<int>(0, INTERVAL_MAX);
    int window = provider.ConsumeIntegralInRange<int>(0, WINDOW_MAX);
    int interval = provider.ConsumeIntegralInRange<int>(0, INTERVAL_MAX);
    int advHandle = provider.ConsumeIntegralInRange<int>(0, ADV_HANDLE_LIMIT);
    int setRet = SetLpDeviceAdvParam(duration, maxEvents, window, interval, advHandle);
    int syncRet = EnableSyncDataToLpDevice();
    int unsyncRet = DisableSyncDataToLpDevice();
    bool available = IsLpDeviceAvailable();
    int32_t scannerId = CurrentScannerId();
    bool channel = provider.ConsumeBool();
    int channelRet = SetScanReportChannelToLpDevice(scannerId, channel);
    HILOGI("lp sync set: %{public}d enable: %{public}d disable: %{public}d available: %{public}d channel: %{public}d",
        setRet, syncRet, unsyncRet, available, channelRet);
}

void FuzzLpSendData(FuzzedDataProvider &provider)
{
    std::array<uint8_t, LP_DATA_MAX> buffer {};
    auto bytes = provider.ConsumeBytes<uint8_t>(LP_DATA_MAX);
    for (size_t i = 0; i < bytes.size(); i++) {
        buffer[i] = bytes[i];
    }
    int32_t type = provider.ConsumeIntegralInRange<int32_t>(0, SEND_DATA_TYPE_MAX);
    int ret = SendParamsToLpDevice(buffer.data(), static_cast<uint32_t>(bytes.size()), type);
    int nullRet = SendParamsToLpDevice(nullptr, 0, type);
    HILOGI("SendParamsToLpDevice ret: %{public}d null: %{public}d", ret, nullRet);
}

void FuzzAdvHandles(void)
{
    // These helpers touch g_bleAdvCallbacks without g_advMutex; only safe while no
    // advertising queue task can be in flight.
    if (IsBleEnabled()) {
        return;
    }
    int allocated = INVALID_ADV_ID;
    for (int i = 0; i < ADV_ID_LIMIT; i++) {
        allocated = AllocateAdvHandle();
    }
    CheckAdvIdInUse();
    int reused = CheckAndAllocateAdvHandle();
    HILOGI("AllocateAdvHandle: %{public}d CheckAndAllocateAdvHandle: %{public}d", allocated, reused);
}

void FuzzAdvTimer(FuzzedDataProvider &provider)
{
    // The 15-minute timer is never unregistered by these helpers, so register at most one
    // per process and only while no advertiser queue exists.
    if (g_timerRegistered || IsBleEnabled()) {
        return;
    }
    g_timerRegistered = true;
    AdvOwnAddrParams ownAddr {};
    FillOwnAddr(provider, ownAddr);
    int handle = provider.ConsumeIntegralInRange<int>(0, ADV_HANDLE_LIMIT - 1);
    bool ret = StartAdvAddrTimer(handle, &ownAddr);
    HILOGI("StartAdvAddrTimer handle: %{public}d ret: %{public}d", handle, ret);
}

void FuzzLegacyGatt(FuzzedDataProvider &provider)
{
    BleAdvParams params {};
    FillAdvParams(provider, params);
    int advId = provider.ConsumeIntegralInRange<int>(0, ADV_ID_LIMIT - 1);
    int startRet = BleStartAdv(advId, &params);
    int updateRet = BleUpdateAdv(advId, &params);
    int ioCap = provider.ConsumeIntegralInRange<int>(0, SECURITY_MODE_MAX);
    int authReq = provider.ConsumeIntegralInRange<int>(0, SECURITY_MODE_MAX);
    int ioCapRet = BleSetSecurityIoCap(static_cast<BleIoCapMode>(ioCap));
    int authRet = BleSetSecurityAuthReq(static_cast<BleAuthReqMode>(authReq));
    BdAddr addr = MakeBdAddr(provider);
    bool accept = provider.ConsumeBool();
    int rspRet = BleGattSecurityRsp(addr, accept);
    std::array<unsigned char, MAC_ADDR_LEN> mac {};
    int macRet = ReadBtMacAddr(mac.data(), MAC_ADDR_LEN);
    HILOGI("legacy start: %{public}d update: %{public}d ioCap: %{public}d auth: %{public}d", startRet, updateRet,
        ioCapRet, authRet);
    HILOGI("legacy securityRsp: %{public}d readMac: %{public}d", rspRet, macRet);
}

void FuzzRangingPower(FuzzedDataProvider &provider)
{
    int appType = provider.ConsumeIntegralInRange<int>(0, APP_TYPE_MAX);
    int power = GetAdvPowerForRangingBusiness(static_cast<BleApplicationType>(appType));
    HILOGI("GetAdvPowerForRangingBusiness appType: %{public}d power: %{public}d", appType, power);
}

}  // namespace

void RunOps(FuzzedDataProvider &provider)
{
    int first = provider.ConsumeIntegralInRange<int>(0, OP_COUNT - 1);
    for (int i = 0; i < OPS_PER_INPUT; i++) {
        switch ((first + i) % OP_COUNT) {
            case 0: FuzzStackInfo(provider); break;
            case 1: FuzzLegacyGatt(provider); break;
            case 2: FuzzRangingPower(provider); break;
            case 3: FuzzStartAdvEx(provider); break;
            case 4: FuzzStartAdvWithAddr(provider); break;
            case 5: FuzzAdvData(provider); break;
            case 6: FuzzAdvControl(provider); break;
            case 7: FuzzLegacyScan(provider); break;
            case 8: FuzzScanEx(provider); break;
            case 9: FuzzLpDeviceParam(provider); break;
            case 10: FuzzLpDeviceSync(provider); break;
            case 11: FuzzLpSendData(provider); break;
            case 12: FuzzAdvHandles(); break;
            default: FuzzAdvTimer(provider); break;
        }
    }
}

}  // namespace CAdapterFuzz
}  // namespace Bluetooth
}  // namespace OHOS

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    OHOS::Bluetooth::CAdapterFuzz::Initialize(true);
    return 0;
}

namespace OHOS {
namespace Bluetooth {
namespace CAdapterFuzz {

bool FuzzCAdapterGatt(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < MIN_INPUT_LEN) {
        return false;
    }
    FuzzedDataProvider provider(data, size);
    RegisterAllCallbacks();
    RunOps(provider);
    UnregisterAllCallbacks();
    ClearAdvState();
    return true;
}

}  // namespace CAdapterFuzz
}  // namespace Bluetooth
}  // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    OHOS::Bluetooth::CAdapterFuzz::FuzzCAdapterGatt(data, size);
    return 0;
}
