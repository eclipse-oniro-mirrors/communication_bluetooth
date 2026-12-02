/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "bt_chr_local_data_fuzzer.h"

#include <cstdint>
#include <string>

#include "bt_chr_base.h"
#include "bt_chr_business_event.h"
#include "bt_chr_local_data.h"
#include "bt_chr_pkgname_manager.h"
#include "bt_chr_switch.h"
#include "bluetooth_log.h"
#include "btcommon/timer_manager.h"
#include "../../bt_utils/fuzztest_utils.h"
#include "fuzzer/FuzzedDataProvider.h"

namespace OHOS {
namespace bluetooth {
namespace {
constexpr size_t FUZZ_STRING_MAX_LEN = 32;
constexpr int32_t FUZZ_GROUP_COUNT = 3;
constexpr int32_t FUZZ_GROUPS_PER_INPUT = 2;
// A full Start/Stop round-trip performs telephony IPC. Running it every Nth input keeps a long fuzz
// campaign from flooding the telephony SA while still covering register/unregister/reset paths.
constexpr uint32_t FUZZ_FULL_CYCLE_PERIOD = 32;
constexpr int32_t FUZZ_PKG_NAME_MAX = 6;
constexpr int32_t FUZZ_VALID_ACTION_MAX = 4;
constexpr int32_t FUZZ_INVALID_ACTION = 5;

uint32_t g_inputCycle = 0;

bool IsFullCycle()
{
    return (g_inputCycle++ % FUZZ_FULL_CYCLE_PERIOD) == 0;
}

std::string ConsumeOptionalString(FuzzedDataProvider &provider)
{
    return provider.ConsumeRandomLengthString(FUZZ_STRING_MAX_LEN);
}

// ---- local country info cache, cooldown and observer lifecycle ----
void FuzzCountryInfo(bool fullCycle)
{
    auto &localData = BtChrLocalData::GetInstance();
    if (fullCycle) {
        // stop first: Get/Refresh then take the not-running early returns, and the cache generation resets
        localData.Stop();
        (void)localData.GetCountryInfo(true);
        (void)localData.GetCountryInfo(false);
        localData.RefreshCountryInfo();
    }
    // Start sets running=true and tries to register the SIM/network observer (throttled by the product)
    localData.Start();
    (void)localData.GetCountryInfo(true);
    if (fullCycle) {
        // forced fetch bypasses the cache; a failed fetch writes the 30s cooldown timestamp
        (void)localData.GetCountryInfo(false);
        localData.RefreshCountryInfo();
    }
    (void)localData.RegisterCountryInfoObserver();
    if (fullCycle) {
        localData.UnregisterCountryInfoObserver();
        localData.Stop();
    }
}

// ---- render package name set: cap, insert/erase and the first-package side effect ----
void FuzzPkgNameManager(FuzzedDataProvider &provider)
{
    auto &manager = BtChrPkgNameManager::GetInstance();
    int32_t businessType = provider.ConsumeIntegralInRange<int32_t>(
        0, static_cast<int32_t>(BUSINESS_TYPE_MAX_VALUE));
    uint32_t streamId = provider.ConsumeIntegral<uint32_t>();
    bool isRunning = provider.ConsumeBool();
    std::string bundleName = ConsumeOptionalString(provider);
    static const char *const kFixedPkgNames[] = {
        "com.fuzz.btchr.one", "com.fuzz.btchr.two", "com.fuzz.btchr.three",
        "com.fuzz.btchr.four", "com.fuzz.btchr.five", "com.fuzz.btchr.six",
    };

    // clear the fixed names and the random name first, so repeat inputs can re-enter the insert branches
    for (int32_t i = 0; i < FUZZ_PKG_NAME_MAX; i++) {
        manager.UpdateRenderPkgName(kFixedPkgNames[i], false, BUSINESS_TYPE_MEDIA, streamId + i);
    }
    manager.UpdateRenderPkgName(bundleName, false, static_cast<BtChrBusinessType>(businessType), streamId);
    manager.UpdateRenderPkgName(bundleName, isRunning, static_cast<BtChrBusinessType>(businessType), streamId);
    (void)manager.GetRenderPkgName(BUSINESS_TYPE_CALL);
    (void)manager.GetRenderPkgName(BUSINESS_TYPE_MEDIA);

    // six inserts against a five-entry cap, then partial removal
    for (int32_t i = 0; i < FUZZ_PKG_NAME_MAX; i++) {
        manager.UpdateRenderPkgName(kFixedPkgNames[i], true, BUSINESS_TYPE_MEDIA, streamId + i);
    }
    for (int32_t i = 0; i < FUZZ_PKG_NAME_MAX / 2; i++) {
        manager.UpdateRenderPkgName(kFixedPkgNames[i], false, BUSINESS_TYPE_MEDIA, streamId + i);
    }
    manager.UpdateRenderPkgName(bundleName, false, static_cast<BtChrBusinessType>(businessType), streamId);
    (void)manager.GetRenderPkgName(BUSINESS_TYPE_MEDIA);
    (void)BtChrBusinessEvent::GetInstance().GetSavedPkgName();
}

// ---- switch CHR HiSysEvent writer (the persisted switch state machine is intentionally not driven) ----
void FuzzSwitchHiSysEvent(FuzzedDataProvider &provider)
{
    int errCode = provider.ConsumeIntegral<int>();
    int action = provider.ConsumeIntegralInRange<int>(0, FUZZ_INVALID_ACTION);
    int64_t actionTimeStamp = provider.ConsumeIntegral<int64_t>();
    std::string switchTime = ConsumeOptionalString(provider);
    std::string callingName = ConsumeOptionalString(provider);
    BtChrWriteHiSysEvent(errCode, switchTime, callingName, action, actionTimeStamp);
    // the reboot calling name and a valid enable action exercise the other duration-name branch
    BtChrWriteHiSysEvent(errCode, switchTime, "bluetooth_reboot", FUZZ_VALID_ACTION_MAX - 1, actionTimeStamp);
}

}  // namespace

bool DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    const bool fullCycle = IsFullCycle();
    // The country-info branch is reached from the switch writer too; keeping the service running makes
    // both the empty and non-empty country-info paths reachable depending on the selected group order.
    BtChrLocalData::SetServiceRunning(true);

    int32_t first = provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_GROUP_COUNT - 1);
    const int32_t indexes[FUZZ_GROUPS_PER_INPUT] = {first, (first + 1) % FUZZ_GROUP_COUNT};
    for (int32_t i = 0; i < FUZZ_GROUPS_PER_INPUT; i++) {
        switch (indexes[i]) {
            case 0:
                FuzzCountryInfo(fullCycle);
                break;
            case 1:
                FuzzPkgNameManager(provider);
                break;
            default:
                FuzzSwitchHiSysEvent(provider);
                break;
        }
    }
    return true;
}
}  // namespace bluetooth
}  // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < OHOS::FUZZ_DATA_LEN) {
        return 0;
    }
    OHOS::bluetooth::DoSomethingInterestingWithMyAPI(data, size);
    utility::CloseAllTimer();
    return 0;
}
