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

#include "bt_chr_ue_manager_fuzzer.h"

#include <cstdint>
#include <string>
#include <vector>

#include "a2dp_parcel_codec.h"
#include "bt_chr_base.h"
#include "bt_chr_subevent_manager.h"
#include "bt_chr_ue_manager.h"
#include "bluetooth_log.h"
#include "bt_def.h"
#include "raw_address.h"
#include "btcommon/timer_manager.h"
#include "../../bt_utils/fuzztest_utils.h"
#include "fuzzer/FuzzedDataProvider.h"

namespace OHOS {
namespace bluetooth {
namespace {
constexpr size_t FUZZ_STRING_MAX_LEN = 32;
constexpr size_t FUZZ_ADDR_POOL_SIZE = 4;
// Lowercase addresses keep the sub-event map lookups (which lowercase keys) consistent and bounded.
const char *const FUZZ_ADDR_POOL[FUZZ_ADDR_POOL_SIZE] = {
    "11:22:33:44:55:66",
    "aa:bb:cc:dd:ee:ff",
    "00:11:22:33:44:55",
    "12:34:56:78:9a:bc",
};
constexpr int32_t FUZZ_GROUP_COUNT = 4;
constexpr int32_t FUZZ_GROUPS_PER_INPUT = 2;
constexpr int32_t FUZZ_GROUP_OFFSET = 2;
constexpr int32_t FUZZ_APP_WAKEUP_MAX = 3;
constexpr int32_t FUZZ_BUSINESS_TYPE_MAX = 2;

std::string ConsumeOptionalString(FuzzedDataProvider &provider)
{
    return provider.ConsumeRandomLengthString(FUZZ_STRING_MAX_LEN);
}

std::string SecondAddr(const std::string &addr)
{
    return (addr == FUZZ_ADDR_POOL[0]) ? FUZZ_ADDR_POOL[1] : FUZZ_ADDR_POOL[0];
}

// ---- device property helpers and the WriteCommonUe overload matrix ----
// Empty device, device-not-in-map and empty cur/pre-device branches live here to keep the overload
// matrix function short.
void FuzzDeviceEdgeCases(BtChrUeManager &ueManager, const std::string &event, const RawAddress &device,
    const RawAddress &secondDevice, const RawAddress &emptyDevice, const RawAddress &unknownDevice,
    int32_t value, const std::string &pkgName)
{
    ueManager.WriteCommonUe(event, emptyDevice, value, value);
    ueManager.WriteCommonUe(event, unknownDevice, value, value);
    ueManager.WriteSupportUe(event, emptyDevice, value);
    ueManager.WriteSupportUe(event, unknownDevice, value);
    ueManager.WriteSetActiveDevUe(CHR_UE_SET_A2DP_ACTIVE_DEV, device, secondDevice, value, pkgName);
    ueManager.WriteSetActiveDevUe(CHR_UE_SET_A2DP_ACTIVE_DEV, emptyDevice, device, value, pkgName);
    ueManager.WriteSetActiveDevUe(CHR_UE_SET_A2DP_ACTIVE_DEV, device, emptyDevice, value, pkgName);
}

void FuzzDeviceProperties(const std::string &addr, FuzzedDataProvider &provider)
{
    auto ueManager = BtChrUeManager::GetInstance();
    if (ueManager == nullptr) {
        return;
    }
    int32_t value = provider.ConsumeIntegral<int32_t>();
    std::string deviceName = ConsumeOptionalString(provider);
    std::string pkgName = ConsumeOptionalString(provider);
    const std::string secondAddr = SecondAddr(addr);
    BtChrUpdateDeviceInfo(addr, deviceName, value, value);
    BtChrUpdateChipInfo(addr, value, value, value);
    BtChrUpdateDeviceInfo(secondAddr, deviceName, value, value);

    RawAddress device(addr);
    RawAddress secondDevice(secondAddr);
    // default-constructed RawAddress is how the product represents an empty device
    RawAddress emptyDevice;
    // this address is never seeded into the sub-event map, so PutDeviceProperties takes the lookup-miss path
    const std::string unseededAddr = "de:ad:be:ef:00:01";
    RawAddress unknownDevice(unseededAddr);
    BtChrDeviceInfo deviceInfo {};
    deviceInfo.btDeviceName = deviceName;
    deviceInfo.btDeviceClass = value;
    const std::string event = CHR_UE_BT_START_CONN;

    // 7 WriteCommonUe overloads: 6 here plus the uuid overload below
    ueManager->WriteCommonUe(event, device, value, value);
    ueManager->WriteCommonUe(event, device, value, value, pkgName);
    ueManager->WriteCommonUe(event, addr, value, pkgName);
    ueManager->WriteCommonUe(event, value, pkgName);
    ueManager->WriteCommonUe(event, device, value, pkgName);
    // the 4th string argument selects the uuid overload; empty and non-empty uuid are both covered
    ueManager->WriteCommonUe(event, device, value, pkgName, pkgName);
    ueManager->WriteCommonUe(event, device, BtChrDeviceInfo {}, value, pkgName);
    ueManager->WriteCommonUe(event, device, deviceInfo, value, pkgName);
    ueManager->WriteCommonUe(event, emptyDevice, deviceInfo, value, pkgName);
    FuzzDeviceEdgeCases(*ueManager, event, device, secondDevice, emptyDevice, unknownDevice, value, pkgName);
    ueManager->WriteStateChangeUe(event, device, value, value, value);
    ueManager->WriteStateChangeUe(event, device, value, pkgName, value);
    ueManager->WriteCommandUe(event, device, value, value);
    ueManager->WriteCommandUe(event, device, value, value, pkgName);
    ueManager->WriteSupportUe(event, device, value);
}

// ---- A2DP play state, codec config, volume and local name ----
void FuzzAudioPlayback(const std::string &addr, FuzzedDataProvider &provider)
{
    auto ueManager = BtChrUeManager::GetInstance();
    if (ueManager == nullptr) {
        return;
    }
    int32_t value = provider.ConsumeIntegral<int32_t>();
    std::string pkgName = ConsumeOptionalString(provider);
    bool isPlaying = provider.ConsumeBool();
    uint8_t codecType = provider.ConsumeIntegral<uint8_t>();
    RawAddress device(addr);

    // both transitions: playing stores the audio start time; stopped reads it and reports the session
    ueManager->WriteA2dpPlayStateUe(device, isPlaying, codecType, pkgName);
    ueManager->WriteA2dpPlayStateUe(device, !isPlaying, codecType, pkgName);

    CodecInfo codecInfo {};
    codecInfo.codecPriority = provider.ConsumeIntegral<uint8_t>();
    codecInfo.codecType = provider.ConsumeIntegral<uint8_t>();
    codecInfo.sampleRate = provider.ConsumeIntegral<uint32_t>();
    codecInfo.bitsPerSample = provider.ConsumeIntegral<uint8_t>();
    codecInfo.channelMode = provider.ConsumeIntegral<uint8_t>();
    codecInfo.codecSpecific1 = provider.ConsumeIntegral<uint64_t>();
    codecInfo.codecSpecific2 = provider.ConsumeIntegral<uint64_t>();
    codecInfo.codecSpecific3 = provider.ConsumeIntegral<uint64_t>();
    codecInfo.codecSpecific4 = provider.ConsumeIntegral<uint64_t>();
    ueManager->WriteCodecConfigUe(device, codecInfo, pkgName);

    ueManager->WriteVolChangeUe(value, value, pkgName);
    ueManager->WriteSetMusicMuteUe(CHR_UE_SEND_MEDIA_MUTE, value, value, value);
    ueManager->WriteSetLocalNameUe(pkgName, pkgName);
    ueManager->WriteSupportUe(CHR_UE_ABS_VOL_SUPPORT, device, value);
}

// ---- switch change, SCO state machine, cloud pair and custom type ----
void FuzzSwitchScoCloud(const std::string &addr, FuzzedDataProvider &provider)
{
    auto ueManager = BtChrUeManager::GetInstance();
    if (ueManager == nullptr) {
        return;
    }
    int32_t value = provider.ConsumeIntegral<int32_t>();
    std::string pkgName = ConsumeOptionalString(provider);
    RawAddress device(addr);

    // ADAPTER_BLE returns early; ADAPTER_BREDR takes the full reporting path
    ueManager->WriteBtSwitchChangeUe(BTTransport::ADAPTER_BLE, value, value, pkgName, value);
    ueManager->WriteBtSwitchChangeUe(BTTransport::ADAPTER_BREDR, value, value, pkgName, value);
    ueManager->WriteStackScoStateChangeUe(CHR_UE_STACK_CONN_SCO, device, value, value, value);
    ueManager->WriteStackScoStateChangeUe(CHR_UE_STACK_DISCONN_SCO, device, value, value, value);
    // non-SCO names take the early-return branch
    ueManager->WriteStackScoStateChangeUe("FUZZ_BAD_SCO", device, value, value, value);
    ueManager->WriteSwitchDialogResultUe(value, value, pkgName);
    ueManager->HwChrReportFinishCloudPair(device, value, value);
    ueManager->WriteCustomTypeChangeUe(device, pkgName, value, value);
    ueManager->WriteConnecionStateChangeUe(CHR_UE_ACL_CONN_CMP, device, value, value, value);
    ueManager->ReportBandWearStateUe(CHR_UE_TWS_WEAR_STATE_SUPPORT, device, value);
    ueManager->ReportPublishProfileDisableUe(CHR_UE_BT_UI_SWITCH_CHANGE, device, pkgName, pkgName, value);
    ueManager->ReportHdapRecordOperUe(CHR_UE_BT_HDAP_OPER_EVENT, device, pkgName, value);
}

// ---- app wakeup queue and the four status-record events ----
void FuzzAppWakeup(BtChrUeManager &ueManager, FuzzedDataProvider &provider, const std::string &text)
{
    // empty queue takes the early return; non-empty queues cover empty and non-empty app names
    std::vector<AppBehaviorDataInternal> emptyQueue;
    ueManager.WriteAppWakeupUe(emptyQueue);
    int32_t queueSize = provider.ConsumeIntegralInRange<int32_t>(1, FUZZ_APP_WAKEUP_MAX);
    std::vector<AppBehaviorDataInternal> queue;
    for (int32_t i = 0; i < queueSize; i++) {
        AppBehaviorDataInternal internal {
            (i == 0) ? "" : text,
            provider.ConsumeIntegral<int64_t>(),
            provider.ConsumeIntegral<int64_t>(),
            provider.ConsumeIntegralInRange<int64_t>(0, FUZZ_BUSINESS_TYPE_MAX),
            provider.ConsumeIntegral<int64_t>(),
        };
        queue.push_back(internal);
    }
    ueManager.WriteAppWakeupUe(queue);
}

void FuzzRecordAndWakeup(const std::string &addr, FuzzedDataProvider &provider)
{
    auto ueManager = BtChrUeManager::GetInstance();
    if (ueManager == nullptr) {
        return;
    }
    int32_t value = provider.ConsumeIntegral<int32_t>();
    std::string text = ConsumeOptionalString(provider);
    const std::string secondAddr = SecondAddr(addr);

    FuzzAppWakeup(*ueManager, provider, text);
    ueManager->WriteCallMusicLinkStatusRecordUe(value, value, text, text, text);
    ueManager->WriteCallServiceStatusRecordUe(text, text, text, text);
    ContactsSynStatusRecord contactsRecord;
    contactsRecord.addr = addr;
    contactsRecord.pbapConnecting = text;
    contactsRecord.syncEnd = text;
    contactsRecord.connResult = value;
    contactsRecord.hasSyncResult = provider.ConsumeBool();
    contactsRecord.syncFailReason = value;
    ueManager->WriteContactsSynStatusRecordUe(contactsRecord);
    ueManager->WriteScanDelayUe(text, text, text);
    // device strings with and without the "_" separator take different address-splitting paths
    ueManager->WriteAbnormalStreamUe(addr + "_" + secondAddr, text, text, value, value);
    ueManager->WriteAbnormalStreamUe(addr, text, text, value, value);
    ueManager->WriteAbnormalStreamUe("", text, text, value, value);
#ifdef CONTEXTHUB_BLE_V3
    SensorhubCollaborationUe shColl {};
    shColl.sensorhubResetCnt = provider.ConsumeIntegral<uint32_t>();
    shColl.scanCollCnt = provider.ConsumeIntegral<uint32_t>();
    shColl.scanCollFailedCnt = provider.ConsumeIntegral<uint32_t>();
    shColl.scanCollStartCnt = provider.ConsumeIntegral<uint32_t>();
    shColl.scanCollAvgMs = provider.ConsumeIntegral<uint32_t>();
    shColl.scanCollMaxMs = provider.ConsumeIntegral<uint32_t>();
    shColl.shScanParam = ConsumeOptionalString(provider);
    shColl.connCollCnt = provider.ConsumeIntegral<uint32_t>();
    shColl.connCollFailedCnt = provider.ConsumeIntegral<uint32_t>();
    shColl.connCollAvgMs = provider.ConsumeIntegral<uint32_t>();
    shColl.connCollMaxMs = provider.ConsumeIntegral<uint32_t>();
    ueManager->WriteSensorhubCollaborationUe(CHR_UE_SENSORHUB_COLLABORATION_EVENT, shColl);
#endif
}

using FuzzGroupFunc = void (*)(const std::string &, FuzzedDataProvider &);
}  // namespace

bool DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    uint8_t addrIndex = provider.ConsumeIntegralInRange<uint8_t>(0, static_cast<uint8_t>(FUZZ_ADDR_POOL_SIZE - 1));
    const std::string addr = FUZZ_ADDR_POOL[addrIndex];
    const std::string secondAddr = FUZZ_ADDR_POOL[(addrIndex + 1) % FUZZ_ADDR_POOL_SIZE];
    const FuzzGroupFunc groups[FUZZ_GROUP_COUNT] = {
        FuzzDeviceProperties, FuzzAudioPlayback, FuzzSwitchScoCloud, FuzzRecordAndWakeup,
    };
    int32_t first = provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_GROUP_COUNT - 1);
    const int32_t indexes[FUZZ_GROUPS_PER_INPUT] = {first, (first + FUZZ_GROUP_OFFSET) % FUZZ_GROUP_COUNT};

    // Seed device properties so PutDeviceProperties reaches the DEV_NAME/DEV_TYPE branches; the fixed
    // pool keeps the sub-event device map bounded.
    int32_t seedValue = provider.ConsumeIntegral<int32_t>();
    std::string seedName = ConsumeOptionalString(provider);
    BtChrUpdateDeviceInfo(addr, seedName, seedValue, seedValue);
    BtChrUpdateChipInfo(addr, seedValue, seedValue, seedValue);
    BtChrUpdateDeviceInfo(secondAddr, seedName, seedValue, seedValue);

    for (int32_t i = 0; i < FUZZ_GROUPS_PER_INPUT; i++) {
        groups[indexes[i]](addr, provider);
    }
    BtChrSubEventReleaseAll({});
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
