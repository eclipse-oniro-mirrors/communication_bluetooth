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

#include "bt_chr_airtime_fuzzer.h"

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include "bt_chr_airtime.h"
#include "bt_chr_base.h"
#include "bt_chr_subevent_manager.h"
#include "bt_chr_ue_manager.h"
#include "bt_chr_business_event.h"
#include "bt_chr_car_key.h"
#include "bt_chr_app_behavior_reporter.h"
#include "bt_chr_switch.h"
#include "bt_chr_pkgname_manager.h"
#include "../../bt_utils/fuzztest_utils.h"
#include "bluetooth_log.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "btcommon/timer_manager.h"

namespace OHOS {
namespace bluetooth {
namespace {
constexpr size_t FUZZ_STRING_MAX_LEN = 32;
constexpr int32_t FUZZ_HANDLE_MAX = 100;
constexpr int32_t FUZZ_LEN_MIN = -1;
constexpr int32_t FUZZ_LEN_MAX = 256;
// The CHR maps are keyed by device address; a random address per input makes them grow without bound,
// so the non-airtime groups draw from this small fixed pool and the maps are released at the end of
// every input.
constexpr size_t FUZZ_ADDR_POOL_SIZE = 4;
const char *const FUZZ_ADDR_POOL[FUZZ_ADDR_POOL_SIZE] = {
    "11:22:33:44:55:66",
    "AA:BB:CC:DD:EE:FF",
    "00:11:22:33:44:55",
    "12:34:56:78:9A:BC",
};
constexpr int32_t FUZZ_GROUP_COUNT = 8;
// Number of non-airtime groups executed per input, so that one input does not replay every API
constexpr int32_t FUZZ_GROUPS_PER_INPUT = 3;
constexpr uint32_t FUZZ_ANTENNA_BUF_MAX = 8;
const char *const FUZZ_UE_EVENT_NAME = "FUZZ_UE_EVENT";
// event names that g_chrEventComDataMap (bt_chr_base.cpp) knows; random names stop at the miss check
// in BtChrEventWrite and never reach the sub-event / HiSysEvent paths
const char *const FUZZ_CHR_EVENTS[] = {
    CHR_USER_DISCONNECT, CHR_BT_EXCEPTION_NEW, CHR_BT_PAIR_EXCEPTION, CHR_BLE_DISCONNECT,
    CHR_A2DP_CONNECT_EXCEPTION, CHR_A2DP_AUDIO_EXCEPTION, CHR_HFP_RFCOMM_EXCEPTION,
    CHR_AVRCP_CONNECT_EXCEPTION, CHR_HFP_AUDIO_EXCEPTION, CHR_SNIFF_EXCEPTION,
    CHR_HID_EXCEPTION, CHR_BT_SOCKET_EXCEPTION, CHR_BT_WATCH_CONNECT, CHR_BT_WATCH_REMOVE_PAIR,
    CHR_BT_WATCH_SPP_CONNECT, CHR_BT_WATCH_SPP_DISCONNECT, CHR_HDAP_AUDIO_EXCEPTION,
    CHR_UNION_HISI_COMMON_INFO, CHR_BLE_ADV_RESOURCE_REACHING_MAX,
};
constexpr int32_t FUZZ_CHR_EVENT_COUNT = 19;
// names the product's parameter gates look for, plus the per-event write parameter names
const char *const FUZZ_CHR_PARAMS[] = {
    "DISCONNECTREASON", CHR_ERRCODE, "REMOVEPAIRRESULT", "GTSOCKETSTATUS", "CONNHANDLE",
    "REACHING_MAX_PACKAGE_ARRAY", "PKGNAME", "SUBERRCODE", "ENCRYPTIONSTATUS",
};
constexpr int32_t FUZZ_CHR_PARAM_COUNT = 9;
// CarKeyCardAction: 0 = DELETE, 1 = ADD; 2..9 all fall into the default (read-only) branch
constexpr int32_t FUZZ_CAR_KEY_INVALID_ACTION_MIN = 2;
constexpr int32_t FUZZ_CAR_KEY_INVALID_ACTION_RANGE = 7;
constexpr uint8_t FUZZ_PAIR_TYPE_MASK = 0x0F;
constexpr int32_t FUZZ_BUSINESS_TYPE_MAX = 2;
// Offsets used to pick the other members of the shared address pool.
constexpr size_t FUZZ_GROUP_OFFSET_A = 3;
constexpr size_t FUZZ_GROUP_OFFSET_B = 5;

std::string ConsumeOptionalString(FuzzedDataProvider &provider)
{
    return provider.ConsumeRandomLengthString(FUZZ_STRING_MAX_LEN);
}

// BLE scan and classic discovery airtime points were removed together with the car UE API rewrite,
// so only the remaining 2G4 airtime entry points are fuzzed here.
void FuzzMediaAirtime(const std::string &addr, FuzzedDataProvider &provider)
{
    int32_t codecIndex = provider.ConsumeIntegral<int32_t>();
    int32_t bitrateBps = provider.ConsumeIntegral<int32_t>();
    int32_t role = provider.ConsumeIntegral<int32_t>();
    int32_t status = provider.ConsumeIntegral<int32_t>();
    int32_t failScene = provider.ConsumeIntegral<int32_t>();
    int32_t codec = provider.ConsumeIntegral<int32_t>();
    int32_t pktType = provider.ConsumeIntegral<int32_t>();
    int32_t tScoUs = provider.ConsumeIntegral<int32_t>();
    BtChrUe2g4BleConnInterval(addr, provider.ConsumeIntegral<uint16_t>());
    BtChrUe2g4A2dpStart(addr);
    BtChrUe2g4A2dpActive(addr, codecIndex, bitrateBps, role);
    BtChrUe2g4A2dpSinkCodec(addr, codecIndex, bitrateBps);
    BtChrUe2g4A2dpStop(addr);
    BtChrUe2g4A2dpFail(addr, status, failScene);
    BtChrUe2g4ScoStart(addr);
    BtChrUe2g4ScoActive(addr, codec, pktType, tScoUs);
    BtChrUe2g4ScoStop(addr, status, failScene);
    BtChrUe2g4ScoFail(addr, status, failScene);
}

void FuzzHidAirtime(const std::string &addr, FuzzedDataProvider &provider)
{
    int32_t status = provider.ConsumeIntegral<int32_t>();
    int32_t len = provider.ConsumeIntegralInRange<int32_t>(FUZZ_LEN_MIN, FUZZ_LEN_MAX);
    BtChrUe2g4BrHidStart(addr);
    BtChrUe2g4BrHidActive(addr);
    BtChrUe2g4BrHidReportData(addr, len);
    BtChrUe2g4BrHidStop(addr, status);
    BtChrUe2g4BrHidFail(addr, status);
    BtChrUe2g4BleHogpStart(addr);
    BtChrUe2g4BleHogpActive(addr);
    BtChrUe2g4BleHogpReportData(addr, len);
    BtChrUe2g4BleHogpStop(addr, status);
    BtChrUe2g4BleHogpFail(addr, status);
}

void FuzzSocketAirtime(const std::string &addr, FuzzedDataProvider &provider)
{
    int32_t handle = provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_HANDLE_MAX);
    int32_t channel = provider.ConsumeIntegral<int32_t>();
    int32_t serviceType = provider.ConsumeIntegral<int32_t>();
    int32_t status = provider.ConsumeIntegral<int32_t>();
    int32_t failScene = provider.ConsumeIntegral<int32_t>();
    int32_t len = provider.ConsumeIntegralInRange<int32_t>(FUZZ_LEN_MIN, FUZZ_LEN_MAX);
    BtChrUe2g4BrSocketStart(handle, addr, channel, serviceType);
    BtChrUe2g4BrSocketActive(handle, addr);
    BtChrUe2g4BrSocketData(handle, len);
    BtChrUe2g4BrSocketStop(handle, status);
    BtChrUe2g4BrSocketFail(handle, addr, status, failScene);
}

void FuzzGattAirtime(const std::string &addr, FuzzedDataProvider &provider)
{
    int32_t status = provider.ConsumeIntegral<int32_t>();
    int32_t failScene = provider.ConsumeIntegral<int32_t>();
    int32_t len = provider.ConsumeIntegralInRange<int32_t>(FUZZ_LEN_MIN, FUZZ_LEN_MAX);
    std::string pkgName = ConsumeOptionalString(provider);
    BtChrUe2g4BleGattPkgNameSet(addr, pkgName);
    BtChrUe2g4BleGattStart(addr, pkgName);
    BtChrUe2g4BleGattActive(addr);
    BtChrUe2g4BleGattTx(addr, len);
    BtChrUe2g4BleGattRx(addr, len);
    BtChrUe2g4BleGattStop(addr, status);
    BtChrUe2g4BleGattFail(addr, status, failScene);
}

void FuzzAdvAirtime(FuzzedDataProvider &provider)
{
    int32_t handle = provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_HANDLE_MAX);
    int32_t interval = provider.ConsumeIntegral<int32_t>();
    int32_t advType = provider.ConsumeIntegral<int32_t>();
    int32_t payloadLen = provider.ConsumeIntegral<int32_t>();
    int32_t failScene = provider.ConsumeIntegral<int32_t>();
    std::string pkgName = ConsumeOptionalString(provider);
    BtChrUe2g4BleAdvPkgNameSet(handle, pkgName);
    BtChrUe2g4BleAdvStart(handle, interval, advType, payloadLen, pkgName);
    BtChrUe2g4BleAdvActive(handle);
    BtChrUe2g4BleAdvStop(handle);
    BtChrUe2g4BleAdvFail(handle, failScene);
}

// ---- sub event statistics and per-device json assembly ----
void FuzzSubEvent(const std::string &addr, FuzzedDataProvider &provider)
{
    int32_t value = provider.ConsumeIntegral<int32_t>();
    uint8_t level = provider.ConsumeIntegral<uint8_t>();
    std::string text = ConsumeOptionalString(provider);
    std::vector<char> deviceName(text.begin(), text.end());
    deviceName.push_back('\0');
    BtChrSetLocalDeviceName(deviceName.data());
    BtChrAddConnectedDevice(addr);
    BtChrUpdateDeviceInfo(addr, text, value, value);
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
    BtChrAddAuthResultInfo(addr, value);
    (void)BtChrGetAuthResultJsonStr(addr);
    // BtChrPairType only defines 0..0xF
    BtChrAddConnSceneInfo(addr, static_cast<BtChrPairType>(value & FUZZ_PAIR_TYPE_MASK), text, value);
    (void)BtChrGetConnSceneJsonStr(addr);
    BtChrAddCallingPackageName(addr, text);
    (void)BtChrGetChipInfoJsonStr(addr, text);
    BtChrUpdateGoodChannelNum(addr, value);
    BtChrUpdateAntennaStatus(addr, text);
    BtChrUpdatePowerLevel(addr, text);
    BtChrUpdateTransPerform(addr, text);
    AddPowerLevelDuration(level, std::chrono::milliseconds(value));
    AddPowerLevelTimes(level);
    (void)GetPowerLevelStatistics();
    BtChrClearAudioAntSwitchState();
    // switch status arrays: length is taken from the input but bounded by a fixed buffer
    uint32_t len = provider.ConsumeIntegralInRange<uint32_t>(0, FUZZ_ANTENNA_BUF_MAX);
    std::vector<uint8_t> antGroupIdx(len, level);
    std::vector<uint8_t> antStatus(len, level);
    BtChrUpdateAntennaSwitchStatus(antGroupIdx.data(), antStatus.data(), len);
    std::vector<uint16_t> antGroupIdx16(len, static_cast<uint16_t>(value));
    std::vector<uint16_t> antStatus16(len, static_cast<uint16_t>(value));
    BtChrUpdateAudioAntennaSwitchStatus(antGroupIdx16.data(), antStatus16.data(), len);
    BtChrDelAudioChipInfo(addr);
    BtChrDelConnectedDevice(addr, value);
}

// ---- user experience (UE) events ----
// Address/state/command writers that share the common UE parameter set.
void FuzzUeCommonWriters(BtChrUeManager &ueManager, const std::string &eventName, const std::string &addr,
    const RawAddress &device, int32_t value, const std::string &pkgName, const std::string &extra)
{
    ueManager.WriteCommonUe(eventName, device, value, value);
    ueManager.WriteCommonUe(eventName, device, value, value, pkgName);
    ueManager.WriteCommonUe(eventName, addr, value, pkgName);
    ueManager.WriteCommonUe(eventName, value, pkgName);
    ueManager.WriteCommonUe(eventName, device, value, pkgName);
    ueManager.WriteCommonUe(eventName, device, value, extra, pkgName);
    BtChrDeviceInfo deviceInfo {};
    deviceInfo.btDeviceName = pkgName;
    ueManager.WriteCommonUe(eventName, device, deviceInfo, value, pkgName);
    ueManager.WriteSetActiveDevUe(eventName, device, device, value, pkgName);
    ueManager.WriteStateChangeUe(eventName, device, value, value, value);
    ueManager.WriteStateChangeUe(eventName, device, value, pkgName, value);
    ueManager.WriteCommandUe(eventName, device, value, value);
    ueManager.WriteCommandUe(eventName, device, value, value, pkgName);
    ueManager.WriteSupportUe(eventName, device, value);
    ueManager.WriteVolChangeUe(value, value, pkgName);
    ueManager.WriteSetLocalNameUe(extra, pkgName);
}

// Media/codec/record writers, split out to keep both functions short.
void FuzzUeMediaWriters(BtChrUeManager &ueManager, FuzzedDataProvider &provider, const std::string &eventName,
    const std::string &addr, const RawAddress &device, int32_t value, const std::string &pkgName,
    const std::string &extra)
{
    // one provider call per statement: argument evaluation order is unspecified
    bool playing = provider.ConsumeBool();
    uint8_t codecType = provider.ConsumeIntegral<uint8_t>();
    ueManager.WriteA2dpPlayStateUe(device, playing, codecType, pkgName);
    ueManager.WriteBtSwitchChangeUe(BTTransport::ADAPTER_BREDR, value, value, pkgName, value);
    CodecInfo codecInfo {};
    codecInfo.codecType = provider.ConsumeIntegral<uint8_t>();
    codecInfo.sampleRate = provider.ConsumeIntegral<uint32_t>();
    ueManager.WriteCodecConfigUe(device, codecInfo, pkgName);
    ueManager.ReportBandWearStateUe(eventName, device, value);
    ueManager.WriteCustomTypeChangeUe(device, pkgName, value, value);
    ueManager.WriteConnecionStateChangeUe(eventName, device, value, value, value);
    // this API only continues for the two stack SCO event names
    const char *scoEvent = (provider.ConsumeBool()) ? CHR_UE_STACK_CONN_SCO : CHR_UE_STACK_DISCONN_SCO;
    ueManager.WriteStackScoStateChangeUe(scoEvent, device, value, value, value);
    ueManager.ReportPublishProfileDisableUe(eventName, device, extra, pkgName, value);
    ueManager.ReportHdapRecordOperUe(eventName, device, pkgName, value);
    ueManager.WriteSwitchDialogResultUe(value, value, pkgName);
    ueManager.HwChrReportFinishCloudPair(device, value, value);
    ueManager.WriteSetMusicMuteUe(eventName, value, value, value);
    ueManager.WriteAbnormalStreamUe(addr, extra, pkgName, value, value);
    ueManager.WriteCallMusicLinkStatusRecordUe(value, value, pkgName, extra, pkgName);
    ueManager.WriteCallServiceStatusRecordUe(pkgName, extra, pkgName, extra);
    ContactsSynStatusRecord contactsRecord;
    contactsRecord.addr = addr;
    contactsRecord.pbapConnecting = pkgName;
    contactsRecord.pbapConnected = extra;
    contactsRecord.syncStart = pkgName;
    contactsRecord.syncEnd = extra;
    contactsRecord.pbapDisconnected = pkgName;
    ueManager.WriteContactsSynStatusRecordUe(contactsRecord);
    ueManager.WriteScanDelayUe(pkgName, extra, pkgName);
}

void FuzzUeManager(const std::string &addr, FuzzedDataProvider &provider)
{
    auto ueManager = BtChrUeManager::GetInstance();
    if (ueManager == nullptr) {
        return;
    }
    const std::string eventName = FUZZ_UE_EVENT_NAME;
    int32_t value = provider.ConsumeIntegral<int32_t>();
    std::string pkgName = ConsumeOptionalString(provider);
    std::string extra = ConsumeOptionalString(provider);
    // the address type of this target has no FromString; the explicit string constructor is the way in
    RawAddress device(addr);
    FuzzUeCommonWriters(*ueManager, eventName, addr, device, value, pkgName, extra);
    FuzzUeMediaWriters(*ueManager, provider, eventName, addr, device, value, pkgName, extra);
}

// ---- business event parameter bookkeeping ----
void FuzzBusinessEvent(const std::string &addr, FuzzedDataProvider &provider)
{
    int32_t value = provider.ConsumeIntegral<int32_t>();
    // known event/parameter names: only these reach the parameter assignment bodies
    int32_t eventIndex = provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_CHR_EVENT_COUNT - 1);
    int32_t paramIndex = provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_CHR_PARAM_COUNT - 1);
    std::string eventName = FUZZ_CHR_EVENTS[eventIndex];
    std::string paramName = FUZZ_CHR_PARAMS[paramIndex];
    std::string paramValue = ConsumeOptionalString(provider);
    BtChrBusinessEvent &event = BtChrBusinessEvent::GetInstance();
    event.SetOffloadFlag(value);
    event.SetVolumeParams(value, value);
    event.SetAbsolutVolumeParams(value, value);
    event.SetAudioDeviceParams(paramValue, value);
    event.SetAudioStartTime(paramValue);
    (void)event.IsAbsolutVolume();
    (void)event.GetAbsolutVolumeStatus();
    (void)event.GetAudioDevicePkg();
    (void)event.GetActiveDeviceResult();
    (void)event.GetAudioStartTime();
    (void)event.GetOffloadFlag();
    (void)event.GetVolumeType();
    (void)event.GetVolumeValue();
    event.SavePkgName(paramValue);
    (void)event.GetSavedPkgName();
    BtChrBusinessEvent businessEvent;
    BtChrAssignIntParam(paramName, value, &businessEvent);
    BtChrAssignStringParam(paramName, paramValue, &businessEvent);
    (void)BtChrBusinessEventHandler(eventName, addr, paramName, value);
    (void)BtChrBusinessEventHandler(eventName, addr, paramName, paramValue);
    (void)BtChrBusinessFillAllParam(addr, eventName, paramName);
    (void)BtChrFillWatchConnectParam(addr, eventName, paramName);
    BtChrFillWatchConnectParams(addr, eventName, businessEvent);
    (void)BtChrFillWatchRemovePairParam(addr, eventName, paramName);
}

// ---- car key process log ----
// SetCardChrInfo's ADD/DELETE both persist to car_key_card.xml, GetChrData deletes entries from
// car_key_dfx.xml, and RecordWalletChr/CarKeyProcessLogReport can persist once cards are known.
// Only the read-only paths are driven: the invalid-action branch, the in-memory card info rebuild and
// the wallet predicate. The writing paths are deliberately left uncovered (project red line).
void FuzzCarKey(const std::string &addr, FuzzedDataProvider &provider)
{
    // never 0 (DELETE) or 1 (ADD): the default branch does not touch preferences
    int32_t action = FUZZ_CAR_KEY_INVALID_ACTION_MIN +
        provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_CAR_KEY_INVALID_ACTION_RANGE);
    std::string text = ConsumeOptionalString(provider);
    int32_t paramValue = provider.ConsumeIntegral<int32_t>();
    BtChrEventParam param(text, paramValue);
    CarKey::SetCardChrInfo(addr, action);
    CarKey::InitCardInfo();
    (void)CarKey::IsWalletDftEvent(text, param);
}

// ---- app behaviour reporting (previously a zero-coverage file) ----
void FuzzAppBehaviorReporter(const std::string &addr, FuzzedDataProvider &provider)
{
    // The reporter only drains its queue from a 30 minute timer, and pushes while the screen is off and
    // the device is not charging; calling it once per process keeps the queue bounded.
    static bool reportedOnce = false;
    AppBehaviorData data;
    data.appName = ConsumeOptionalString(provider);
    data.appUid = provider.ConsumeIntegral<int64_t>();
    data.appPid = provider.ConsumeIntegral<int64_t>();
    data.businessType = provider.ConsumeIntegralInRange<int64_t>(0, FUZZ_BUSINESS_TYPE_MAX);
    if (!reportedOnce) {
        reportedOnce = true;
        (void)BtChrAppBehaviorReporter::GetInstance().ReportAppBehavior(data);
    }
    AppBehaviorDataInternal internal {data.appName, data.appUid, data.appPid, data.businessType, 1};
    (void)IsSameAppBehavior(internal, data);
    std::vector<AppBehaviorDataInternal> queue = {internal};
    queue.push_back(internal);
    auto ueManager = BtChrUeManager::GetInstance();
    if (ueManager != nullptr) {
        ueManager->WriteAppWakeupUe(queue);
    }
    (void)addr;
}

// ---- bluetooth switch events (previously a zero-coverage file) ----
// BtChrWriteSwitchEvent persists the pending switch action into
// persist.bluetooth.last_bluetooth_switch_action: its first call runs CheckBluetoothCrash, its Init does so
// for a non-empty calling name, and the valid event types go through Clear() which always writes. Only the
// HiSysEvent writer (no persisted state) is driven here; the switch state machine stays uncovered by
// design (project red line: no device configuration writes).
void FuzzSwitchEvent(const std::string &addr, FuzzedDataProvider &provider)
{
    int errCode = provider.ConsumeIntegral<int>();
    int action = provider.ConsumeIntegral<int>();
    int64_t actionTs = provider.ConsumeIntegral<int64_t>();
    std::string text = ConsumeOptionalString(provider);
    BtChrWriteHiSysEvent(errCode, text, addr, action, actionTs);
}

// ---- rendering package name manager (previously a zero-coverage file) ----
void FuzzPkgNameManager(const std::string &addr, FuzzedDataProvider &provider)
{
    std::string bundleName = ConsumeOptionalString(provider);
    int type = provider.ConsumeIntegralInRange<int>(0, static_cast<int>(BUSINESS_TYPE_MAX_VALUE));
    uint32_t streamId = provider.ConsumeIntegral<uint32_t>();
    bool running = provider.ConsumeBool();
    BtChrPkgNameManager &manager = BtChrPkgNameManager::GetInstance();
    manager.UpdateRenderPkgName(bundleName, running, static_cast<BtChrBusinessType>(type), streamId);
    (void)manager.GetRenderPkgName(BUSINESS_TYPE_CALL);
    (void)manager.GetRenderPkgName(BUSINESS_TYPE_MEDIA);
    manager.UpdateRenderPkgName(bundleName, !running, static_cast<BtChrBusinessType>(type), streamId);
    (void)addr;
}

// ---- generic CHR event writers ----
void FuzzBaseEvent(const std::string &addr, FuzzedDataProvider &provider)
{
    int32_t value = provider.ConsumeIntegral<int32_t>();
    int32_t eventIndex = provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_CHR_EVENT_COUNT - 1);
    int32_t paramIndex = provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_CHR_PARAM_COUNT - 1);
    std::string eventName = FUZZ_CHR_EVENTS[eventIndex];
    std::string paramName = FUZZ_CHR_PARAMS[paramIndex];
    std::string text = ConsumeOptionalString(provider);
    uint8_t statType = provider.ConsumeIntegral<uint8_t>();
    uint8_t resetType = provider.ConsumeIntegral<uint8_t>();
    BtChrEventWriteInt(eventName, addr, paramName, value);
    BtChrEventWriteStr(eventName, addr, paramName, text);
    BtChrEventWriteTime(eventName, addr, paramName);
    std::vector<BtChrEventParam> params;
    params.emplace_back(paramName, value);
    BtChrUeEventWrite(eventName, params);
    BtChrStaticticsEventWrite(statType, text);
    BtChrResetEventWrite(resetType, text);
    BtChrEventWriteParams(eventName, addr, params);
}

using FuzzGroupFunc = void (*)(const std::string &, FuzzedDataProvider &);

// Pick FUZZ_GROUPS_PER_INPUT of the eight groups from the input: offsets keep the three picks distinct
void RunSelectedGroups(const std::string &addr, FuzzedDataProvider &provider)
{
    const FuzzGroupFunc groups[FUZZ_GROUP_COUNT] = {
        FuzzSubEvent, FuzzUeManager, FuzzBusinessEvent, FuzzCarKey,
        FuzzAppBehaviorReporter, FuzzSwitchEvent, FuzzPkgNameManager, FuzzBaseEvent,
    };
    int32_t first = provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_GROUP_COUNT - 1);
    const int32_t indexes[FUZZ_GROUPS_PER_INPUT] = {
        first, (first + FUZZ_GROUP_OFFSET_A) % FUZZ_GROUP_COUNT,
            (first + FUZZ_GROUP_OFFSET_B) % FUZZ_GROUP_COUNT};
    for (int32_t i = 0; i < FUZZ_GROUPS_PER_INPUT; i++) {
        groups[indexes[i]](addr, provider);
    }
}
}  // namespace

bool DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    // One fixed address for every group: the CHR maps are keyed by device address and the airtime codec
    // table has no release entry, so a random address per input would grow the process without bound.
    uint8_t addrIndex = provider.ConsumeIntegralInRange<uint8_t>(0, static_cast<uint8_t>(FUZZ_ADDR_POOL_SIZE - 1));
    const std::string addr = FUZZ_ADDR_POOL[addrIndex];
    FuzzMediaAirtime(addr, provider);
    FuzzHidAirtime(addr, provider);
    FuzzSocketAirtime(addr, provider);
    FuzzGattAirtime(addr, provider);
    FuzzAdvAirtime(provider);
    RunSelectedGroups(addr, provider);
    BtChrBaseReleaseAll({});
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
