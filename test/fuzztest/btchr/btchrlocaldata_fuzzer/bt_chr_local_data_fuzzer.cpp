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

#include <chrono>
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
// A full Start/Stop round-trip performs telephony IPC. Use a wall-clock interval, not an input count:
// input-count throttling still floods high-throughput campaigns and Stop() resets the product cooldown.
constexpr std::chrono::seconds FUZZ_FULL_CYCLE_INTERVAL {30};
constexpr int32_t FUZZ_PKG_NAME_MAX = 6;
// The product caps package entries but not per-package streamIds. All ids therefore come from this
// bounded range, and the driver clears the same ids every input.
constexpr uint32_t FUZZ_STREAM_ID_MAX = 7;
constexpr int32_t FUZZ_VALID_ACTION_MAX = 4;
constexpr int32_t FUZZ_INVALID_ACTION = 5;

std::chrono::steady_clock::time_point g_lastFullCycle =
    std::chrono::steady_clock::now() - FUZZ_FULL_CYCLE_INTERVAL;

bool IsFullCycle()
{
    const auto now = std::chrono::steady_clock::now();
    if (now - g_lastFullCycle < FUZZ_FULL_CYCLE_INTERVAL) {
        return false;
    }
    g_lastFullCycle = now;
    return true;
}

std::string ConsumeOptionalString(FuzzedDataProvider &provider)
{
    return provider.ConsumeRandomLengthString(FUZZ_STRING_MAX_LEN);
}

// ---- local country info cache, cooldown and observer lifecycle ----
void FuzzCountryInfo()
{
    const bool fullCycle = IsFullCycle();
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
        // Leave running for the next inputs; the next full cycle (at least 30s later) starts with Stop.
        localData.Start();
    }
}

// ---- render package name set: cap, insert/erase and the first-package side effect ----
// Clear every bounded id/type this target can have inserted in earlier inputs. The product has no reset
// API and caps only package entries, not per-package streamIds.
void ClearFixedPkgNames(BtChrPkgNameManager &manager, const char *const fixedNames[])
{
    for (int32_t i = 0; i < FUZZ_PKG_NAME_MAX; i++) {
        manager.UpdateRenderPkgName(fixedNames[i], false, BUSINESS_TYPE_MEDIA, static_cast<uint32_t>(i));
    }
    manager.UpdateRenderPkgName(fixedNames[0], false, BUSINESS_TYPE_CALL, 0);
}

void ClearRandomPkgName(BtChrPkgNameManager &manager, const std::string &randomName)
{
    for (int32_t type = 0; type <= 1; type++) {
        for (uint32_t id = 0; id <= FUZZ_STREAM_ID_MAX; id++) {
            manager.UpdateRenderPkgName(randomName, false, static_cast<BtChrBusinessType>(type), id);
        }
    }
}

// Fixed names: name 0 gets two media ids, then removing one keeps the package and removing the second
// takes the empty-set removal branch; the remaining names exercise the five-entry cap.
void FuzzFixedPkgNames(BtChrPkgNameManager &manager, const char *const fixedNames[])
{
    manager.UpdateRenderPkgName(fixedNames[0], true, BUSINESS_TYPE_MEDIA, 0);
    manager.UpdateRenderPkgName(fixedNames[0], true, BUSINESS_TYPE_MEDIA, 1);
    // insert CALL before the MEDIA names fill the five-entry cap, so the CALL key really exists
    manager.UpdateRenderPkgName(fixedNames[0], true, BUSINESS_TYPE_CALL, 0);
    for (int32_t i = 1; i < FUZZ_PKG_NAME_MAX; i++) {
        manager.UpdateRenderPkgName(fixedNames[i], true, BUSINESS_TYPE_MEDIA, static_cast<uint32_t>(i));
    }
    manager.UpdateRenderPkgName(fixedNames[1], true,
        static_cast<BtChrBusinessType>(BUSINESS_TYPE_MAX_VALUE), 0);
    (void)manager.GetRenderPkgName(BUSINESS_TYPE_CALL);
    (void)manager.GetRenderPkgName(BUSINESS_TYPE_MEDIA);

    manager.UpdateRenderPkgName(fixedNames[0], false, BUSINESS_TYPE_MEDIA, 0);
    manager.UpdateRenderPkgName(fixedNames[0], false, BUSINESS_TYPE_MEDIA, 1);
    for (int32_t i = 1; i < FUZZ_PKG_NAME_MAX; i++) {
        manager.UpdateRenderPkgName(fixedNames[i], false, BUSINESS_TYPE_MEDIA, static_cast<uint32_t>(i));
    }
    manager.UpdateRenderPkgName(fixedNames[0], false, BUSINESS_TYPE_CALL, 0);
}

// The random-name slot is a fixed name so its ids can be cleared deterministically. It covers running
// true/false, the provider-selected type, an always-valid media insert/remove, the invalid-type early
// return and the empty-name early return.
void FuzzRandomPkgName(BtChrPkgNameManager &manager, const std::string &randomName,
    int32_t businessType, bool isRunning, uint32_t streamId)
{
    BtChrBusinessType randomType = static_cast<BtChrBusinessType>(businessType);
    manager.UpdateRenderPkgName(randomName, isRunning, randomType, streamId);
    manager.UpdateRenderPkgName(randomName, false, randomType, streamId);
    manager.UpdateRenderPkgName(randomName, true, BUSINESS_TYPE_MEDIA, streamId);
    manager.UpdateRenderPkgName(randomName, false, BUSINESS_TYPE_MEDIA, streamId);
    manager.UpdateRenderPkgName(randomName, true,
        static_cast<BtChrBusinessType>(BUSINESS_TYPE_MAX_VALUE), streamId);
    manager.UpdateRenderPkgName("", true, BUSINESS_TYPE_MEDIA, streamId);
    (void)manager.GetRenderPkgName(randomType);
    (void)manager.GetRenderPkgName(BUSINESS_TYPE_MEDIA);
    (void)BtChrBusinessEvent::GetInstance().GetSavedPkgName();
}

void FuzzPkgNameManager(FuzzedDataProvider &provider)
{
    auto &manager = BtChrPkgNameManager::GetInstance();
    static const char *const kFixedPkgNames[] = {
        "com.fuzz.btchr.one", "com.fuzz.btchr.two", "com.fuzz.btchr.three",
        "com.fuzz.btchr.four", "com.fuzz.btchr.five", "com.fuzz.btchr.six",
    };
    const std::string randomName = "com.fuzz.btchr.random";
    int32_t businessType = provider.ConsumeIntegralInRange<int32_t>(
        0, static_cast<int32_t>(BUSINESS_TYPE_MAX_VALUE));
    bool isRunning = provider.ConsumeBool();
    uint32_t streamId = provider.ConsumeIntegralInRange<uint32_t>(0, FUZZ_STREAM_ID_MAX);

    ClearFixedPkgNames(manager, kFixedPkgNames);
    ClearRandomPkgName(manager, randomName);
    FuzzFixedPkgNames(manager, kFixedPkgNames);
    FuzzRandomPkgName(manager, randomName, businessType, isRunning, streamId);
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
    // The country-info branch is reached from the switch writer too; keeping the service running makes
    // both the empty and non-empty country-info paths reachable depending on the selected group order.
    BtChrLocalData::SetServiceRunning(true);

    int32_t first = provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_GROUP_COUNT - 1);
    const int32_t indexes[FUZZ_GROUPS_PER_INPUT] = {first, (first + 1) % FUZZ_GROUP_COUNT};
    for (int32_t i = 0; i < FUZZ_GROUPS_PER_INPUT; i++) {
        switch (indexes[i]) {
            case 0:
                FuzzCountryInfo();
                break;
            case 1:
                FuzzPkgNameManager(provider);
                break;
            default:
                FuzzSwitchHiSysEvent(provider);
                break;
        }
    }
    // Leave the process-lifetime flag stopped between inputs. The telephony observer, if registered, is
    // released by the broker on process exit; the next input sets running=true again before any group.
    BtChrLocalData::SetServiceRunning(false);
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
