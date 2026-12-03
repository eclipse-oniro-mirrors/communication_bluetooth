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

#include "bt_chr_subevent_fuzzer.h"

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include "bt_chr_base.h"
#include "bt_chr_subevent_manager.h"
#include "bluetooth_log.h"
#include "btcommon/timer_manager.h"
#include "../../bt_utils/fuzztest_utils.h"
#include "fuzzer/FuzzedDataProvider.h"

namespace OHOS {
namespace bluetooth {
namespace {
constexpr size_t FUZZ_STRING_MAX_LEN = 32;
constexpr size_t FUZZ_ADDR_POOL_SIZE = 4;
// All addresses are lowercase: the product lowercases map keys but several Fill paths use the raw peer
// address for the second lookup, and lowercase input keeps both sides consistent and the maps bounded.
const char *const FUZZ_ADDR_POOL[FUZZ_ADDR_POOL_SIZE] = {
    "11:22:33:44:55:66",
    "aa:bb:cc:dd:ee:ff",
    "00:11:22:33:44:55",
    "12:34:56:78:9a:bc",
};
constexpr int32_t FUZZ_GROUP_COUNT = 3;
constexpr int32_t FUZZ_GROUPS_PER_INPUT = 2;
constexpr int32_t FUZZ_AUTH_INFO_COUNT = 6;
// Bound the auth status before adding the queue index so the harness cannot overflow int32.
constexpr int32_t FUZZ_AUTH_VALUE_MIN = -1000000;
constexpr int32_t FUZZ_AUTH_VALUE_MAX = 1000000;
constexpr uint32_t FUZZ_ANTENNA_LEN_MAX = 8;
constexpr int32_t FUZZ_PAIR_TYPE_MASK = 0x0F;
constexpr uint8_t FUZZ_POWER_LEVEL_MAX = 20;

std::string ConsumeOptionalString(FuzzedDataProvider &provider)
{
    return provider.ConsumeRandomLengthString(FUZZ_STRING_MAX_LEN);
}

// ---- per-device info, connected set and BTCOMMON JSON ----
void FuzzDeviceLifecycle(const std::string &addr, FuzzedDataProvider &provider)
{
    int32_t value = provider.ConsumeIntegral<int32_t>();
    std::string deviceName = ConsumeOptionalString(provider);
    std::vector<char> nameBuf(deviceName.begin(), deviceName.end());
    nameBuf.push_back('\0');
    BtChrSetLocalDeviceName(nameBuf.data());
    BtChrAddConnectedDevice(addr);
    BtChrUpdateDeviceInfo(addr, deviceName, value, value);
    BtChrUpdateLinkType(addr, value);
    BtChrUpdateA2dpStatus(addr, value);
    BtChrUpdateHfpStatus(addr, value);
    BtChrUpdateHidStatus(addr, value);
    BtChrUpdateSupportA2dpStatus(addr, value);
    BtChrUpdateSupportHfpStatus(addr, value);
    BtChrUpdateSupportHidStatus(addr, value);
    BtChrUpdateChipInfo(addr, value, value, value);
    BtChrDeviceInfo deviceInfo {};
    (void)GetDeviceInfoFromMap(addr, deviceInfo);
    (void)BtChrGetBtCommonJsonStr(addr);
    (void)BtChrGetConnectedDeviceJsonStr();
    BtChrDelConnectedDevice(addr, value);
}

// ---- auth result queue and connection scene / calling package bookkeeping ----
void FuzzAuthAndConnScene(const std::string &addr, FuzzedDataProvider &provider)
{
    int32_t value = provider.ConsumeIntegralInRange<int32_t>(FUZZ_AUTH_VALUE_MIN, FUZZ_AUTH_VALUE_MAX);
    // six entries on one address: the product queue keeps at most five and pops the oldest
    for (int32_t i = 0; i < FUZZ_AUTH_INFO_COUNT; i++) {
        BtChrAddAuthResultInfo(addr, value + i);
    }
    (void)BtChrGetAuthResultJsonStr(addr);

    std::string pkgName = ConsumeOptionalString(provider);
    if (pkgName.empty()) {
        pkgName = "com.fuzz.btchr";
    }
    const std::string nonBrokerAddr = "00:11:22:33:44:55";
    const std::string plainAddr = "aa:bb:cc:dd:ee:ff";
    BtChrAddConnSceneInfo(addr, static_cast<BtChrPairType>(value & FUZZ_PAIR_TYPE_MASK), "broker", value);
    // the first package appends to the broker scene, the second one hits the duplicate early return
    BtChrAddCallingPackageName(addr, pkgName);
    BtChrAddCallingPackageName(addr, pkgName);
    // non-broker scene is rejected after the duplicate check, and a missing scene takes the insert path
    BtChrAddConnSceneInfo(nonBrokerAddr, static_cast<BtChrPairType>(value & FUZZ_PAIR_TYPE_MASK), "other.app", value);
    BtChrAddCallingPackageName(nonBrokerAddr, pkgName);
    BtChrAddCallingPackageName(plainAddr, pkgName);
    (void)BtChrGetConnSceneJsonStr(addr);
    (void)BtChrGetConnSceneJsonStr(nonBrokerAddr);
}

// ---- chip info, power level statistics and antenna switch snapshots ----
void FuzzChipPowerAntenna(const std::string &addr, FuzzedDataProvider &provider)
{
    int32_t value = provider.ConsumeIntegral<int32_t>();
    std::string text = ConsumeOptionalString(provider);
    BtChrUpdateGoodChannelNum(addr, value);
    BtChrUpdateAntennaStatus(addr, text);
    BtChrUpdatePowerLevel(addr, text);
    BtChrUpdateTransPerform(addr, text);
    // disconnect events read the live antenna switch snapshot instead of the chip map; cover both
    // operands of the product's OR-based real-time predicate
    (void)BtChrGetChipInfoJsonStr(addr, CHR_USER_DISCONNECT);
    (void)BtChrGetChipInfoJsonStr(addr, CHR_BLE_DISCONNECT);
    (void)BtChrGetChipInfoJsonStr(addr, "BT_OTHER");
    BtChrDelAudioChipInfo(addr);

    uint8_t powerLevel = provider.ConsumeIntegral<uint8_t>();
    int32_t durationMs = provider.ConsumeIntegral<int32_t>();
    AddPowerLevelDuration(powerLevel, std::chrono::milliseconds(durationMs));
    AddPowerLevelTimes(powerLevel);
    if (powerLevel < FUZZ_POWER_LEVEL_MAX) {
        AddPowerLevelDuration(FUZZ_POWER_LEVEL_MAX, std::chrono::milliseconds(durationMs));
        AddPowerLevelTimes(FUZZ_POWER_LEVEL_MAX);
    }
    (void)GetPowerLevelStatistics();

    uint32_t length = provider.ConsumeIntegralInRange<uint32_t>(0, FUZZ_ANTENNA_LEN_MAX);
    std::vector<uint8_t> groupIdx8(length, powerLevel);
    std::vector<uint8_t> status8(length, powerLevel);
    BtChrUpdateAntennaSwitchStatus(groupIdx8.data(), status8.data(), length);
    std::vector<uint16_t> groupIdx16(length, static_cast<uint16_t>(value));
    std::vector<uint16_t> status16(length, static_cast<uint16_t>(value));
    BtChrUpdateAudioAntennaSwitchStatus(groupIdx16.data(), status16.data(), length);
    BtChrClearAudioAntSwitchState();
}

using FuzzGroupFunc = void (*)(const std::string &, FuzzedDataProvider &);
}  // namespace

bool DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    uint8_t addrIndex = provider.ConsumeIntegralInRange<uint8_t>(0, static_cast<uint8_t>(FUZZ_ADDR_POOL_SIZE - 1));
    const std::string addr = FUZZ_ADDR_POOL[addrIndex];
    const FuzzGroupFunc groups[FUZZ_GROUP_COUNT] = {
        FuzzDeviceLifecycle, FuzzAuthAndConnScene, FuzzChipPowerAntenna,
    };
    int32_t first = provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_GROUP_COUNT - 1);
    const int32_t indexes[FUZZ_GROUPS_PER_INPUT] = {first, (first + 1) % FUZZ_GROUP_COUNT};
    for (int32_t i = 0; i < FUZZ_GROUPS_PER_INPUT; i++) {
        groups[indexes[i]](addr, provider);
    }

    // Every address in the fixed pool is released, so repeated inputs cannot grow the device/connected/
    // auth/scene/chip maps; the device-info map also has an explicit release entry.
    for (size_t i = 0; i < FUZZ_ADDR_POOL_SIZE; i++) {
        const std::string &poolAddr = FUZZ_ADDR_POOL[i];
        BtChrDelConnectedDevice(poolAddr, 0);
        (void)BtChrGetAuthResultJsonStr(poolAddr);
        (void)BtChrGetConnSceneJsonStr(poolAddr);
        BtChrDelAudioChipInfo(poolAddr);
    }
    BtChrSubEventReleaseAll({});
    BtChrBaseReleaseAll({});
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
