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

#include "bt_chr_airtime.h"

#include <sys/time.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <ctime>
#include <limits>
#include <map>
#include <mutex>
#include <utility>
#include <vector>

#include "bluetooth_log.h"
#include "bt_chr_base.h"
#include "bt_chr_util.h"
#include "securec.h"

namespace OHOS {
namespace bluetooth {

namespace {
// 各业务会话的公共字段：会话号 + 起始/激活/停止/失败时间点（开机时间 ms）
struct AirtimeSession {
    uint32_t sessionId {0};
    int64_t startTs {0};
    int64_t activeTs {0};
    int64_t stopTs {0};
    int64_t failTs {0};
    int32_t failScene {0};
};

struct BleIntervalSnapshot {
    uint16_t connInterval {0};
    bool linkEnded {false};
};

struct A2dpAirtimeRecord : AirtimeSession {
    int32_t codecIndex {-1};
    int32_t bitrateBps {0};
    int32_t status {0};
    int32_t role {0};
};

struct ScoAirtimeRecord : AirtimeSession {
    int32_t scoCodec {0};
    int32_t pktType {0};
    int32_t tScoUs {0};
    int32_t hciStatus {0};
};

struct HidAirtimeRecord : AirtimeSession, BleIntervalSnapshot {
    int64_t activeSteadyMs {0};
    int32_t reportCount {0};
    int64_t reportBytes {0};
    int32_t notifCount {0};
    int32_t status {0};
    bool isLe {false};
};

struct SocketAirtimeRecord : AirtimeSession {
    std::string addr;
    int32_t channel {0};
    int32_t serviceType {0};
    int64_t activeSteadyMs {0};
    int64_t txBytes {0};
    int32_t status {0};
};

struct GattAirtimeRecord : AirtimeSession, BleIntervalSnapshot {
    std::string pkgName;
    int64_t activeSteadyMs {0};
    int64_t txBytes {0};
    int64_t rxBytes {0};
    int32_t status {0};
};

struct AdvAirtimeRecord : AirtimeSession {
    std::string pkgName;
    int32_t advIntervalSlot {0};
    int32_t advType {0};
    int32_t payloadLenB {0};
};

std::map<std::string, uint16_t> g_bleConnIntervalMap;
std::map<std::string, std::string> g_gattPkgMap;
std::map<int32_t, std::string> g_advPkgMap;
std::map<std::string, A2dpAirtimeRecord> g_a2dpMap;
std::map<std::string, std::pair<int32_t, int32_t>> g_a2dpLastCodec;
std::map<std::string, ScoAirtimeRecord> g_scoMap;
std::map<std::string, HidAirtimeRecord> g_hidMap;
std::map<int32_t, SocketAirtimeRecord> g_socketMap;
std::map<std::string, GattAirtimeRecord> g_gattMap;
std::map<int32_t, AdvAirtimeRecord> g_advMap;
std::mutex g_airtimeMutex;

using SteadyClock = std::chrono::steady_clock;

constexpr int64_t MS_PER_SEC = 1000;
constexpr int64_t US_PER_MS = 1000;
constexpr std::size_t MAX_PKG_NAME_CACHE = 64;

constexpr int32_t ACL_PKT_TYPE_UNKNOWN = 0;
constexpr int32_t RETRY_Q10_NO_RETRANS = 1024;
constexpr int32_t RETRY_X100_NO_RETRANS = 100;
constexpr int32_t PHY_UNKNOWN = 0;
constexpr int32_t SCHED_SLOTS_UNKNOWN = 0;
constexpr int32_t A2DP_BITRATE_MAX_BPS = 2000000;
constexpr int32_t CODEC_INDEX_UNKNOWN_UINT16 = 0xFFFF;
constexpr int32_t BITS_PER_BYTE = 8;
constexpr int64_t MIN_ELAPSED_MS = 1;
constexpr int32_t SCO_T_TSCO_DEFAULT_TS = 7500;
constexpr int32_t SCO_FAIL_SCENE_CONN_FAIL = 1;
constexpr int32_t HID_FAIL_SCENE_CONN_FAIL = 1;
constexpr int32_t SOCKET_FAIL_SCENE_CONN_FAIL = 1;
constexpr int32_t GATT_FAIL_SCENE_CONN_OPEN = 1;

std::atomic_uint32_t g_airtimeSessionId {0};

int64_t NowSteadyMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        SteadyClock::now().time_since_epoch()).count();
}

uint32_t AllocSessionId()
{
    return ++g_airtimeSessionId;
}

int64_t NowBoottimeMs()
{
    return static_cast<int64_t>(GetNowTimeMs());
}

int32_t ClampToInt32(int64_t value)
{
    if (value > std::numeric_limits<int32_t>::max()) {
        HILOGW("[BtChrUe2g4] clamp overflow, value=%{public}lld", static_cast<long long>(value));
        return std::numeric_limits<int32_t>::max();
    }
    if (value < std::numeric_limits<int32_t>::min()) {
        HILOGW("[BtChrUe2g4] clamp underflow, value=%{public}lld", static_cast<long long>(value));
        return std::numeric_limits<int32_t>::min();
    }
    return static_cast<int32_t>(value);
}

// 活跃期内的平均速率（每秒），活跃起点为单调时钟
int32_t RatePerSec(int64_t amount, int64_t activeSteadyMs)
{
    if (activeSteadyMs <= 0 || amount <= 0) {
        return 0;
    }
    int64_t elapsedMs = NowSteadyMs() - activeSteadyMs;
    if (elapsedMs < MIN_ELAPSED_MS) {
        elapsedMs = MIN_ELAPSED_MS;
    }
    return ClampToInt32(amount * MS_PER_SEC / elapsedMs);
}

std::string TsStr(int64_t bootMs)
{
    if (bootMs <= 0) {
        return "";
    }
    struct timeval tv = {};
    if (gettimeofday(&tv, nullptr) != 0) {
        return "";
    }
    int64_t wallMs = bootMs + static_cast<int64_t>(tv.tv_sec) * MS_PER_SEC +
        tv.tv_usec / US_PER_MS - NowBoottimeMs();
    if (wallMs < 0) {
        return "";
    }
    time_t sec = static_cast<time_t>(wallMs / MS_PER_SEC);
    struct tm localTime = {};
    if (localtime_r(&sec, &localTime) == nullptr) {
        return "";
    }
    char timeBuf[24];
    if (strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", &localTime) == 0) {
        return "";
    }
    char result[32];
    int32_t ms = static_cast<int32_t>(wallMs % MS_PER_SEC);
    if (snprintf_s(result, sizeof(result), sizeof(result) - 1, "%s.%03d", timeBuf, ms) < 0) {
        return "";
    }
    return result;
}

void AppendTs(std::vector<BtChrEventParam> &params, const char *name, int64_t bootMs)
{
    std::string ts = TsStr(bootMs);
    if (!ts.empty()) {
        params.emplace_back(name, ts);
    }
}

void AppendInt(std::vector<BtChrEventParam> &params, const char *name, int32_t value)
{
    params.emplace_back(name, value);
}

void AppendPkg(std::vector<BtChrEventParam> &params, const std::string &pkgName)
{
    if (!pkgName.empty()) {
        params.emplace_back("PACKAGE_NAME", pkgName);
    }
}

void AppendSession(std::vector<BtChrEventParam> &params, const AirtimeSession &session)
{
    AppendInt(params, "SESSION_ID", static_cast<int32_t>(session.sessionId));
    AppendTs(params, "START_TS", session.startTs);
    AppendTs(params, "ACTIVE_TS", session.activeTs);
    AppendTs(params, "STOP_TS", session.stopTs);
    AppendTs(params, "FAIL_TS", session.failTs);
}

// 会话生命周期：start 重置并开新会话；active/data 等未收到 start 时补一个会话
template <typename Record>
void BeginSession(Record &rec)
{
    rec = Record();
    rec.sessionId = AllocSessionId();
    rec.startTs = NowBoottimeMs();
}

// 返回 true 表示本次新建了会话
bool EnsureSession(AirtimeSession &session)
{
    if (session.sessionId != 0) {
        return false;
    }
    session.sessionId = AllocSessionId();
    session.startTs = NowBoottimeMs();
    return true;
}

// 只在首次 active 时记录，避免刷新测量窗口；返回 true 表示本次首次激活
bool MarkActive(AirtimeSession &session)
{
    if (session.activeTs != 0) {
        return false;
    }
    session.activeTs = NowBoottimeMs();
    return true;
}

// 未激活即停止，按 neverActiveScene 记为失败
void MarkStopped(AirtimeSession &session, int32_t neverActiveScene)
{
    session.stopTs = NowBoottimeMs();
    if (session.activeTs == 0) {
        session.failTs = session.stopTs;
        session.failScene = neverActiveScene;
    }
}

void MarkFailed(AirtimeSession &session, int32_t failScene)
{
    session.failTs = NowBoottimeMs();
    session.failScene = failScene;
}

// 调用者需持有 g_airtimeMutex
template <typename Map>
bool TakeRecord(Map &map, const typename Map::key_type &key, typename Map::mapped_type &rec)
{
    auto it = map.find(key);
    if (it == map.end()) {
        return false;
    }
    rec = it->second;
    map.erase(it);
    return true;
}

// 调用者需持有 g_airtimeMutex；失败可能发生在 start 之前，此时补一条只有会话号的记录
template <typename Map>
typename Map::mapped_type TakeOrNewRecord(Map &map, const typename Map::key_type &key)
{
    typename Map::mapped_type rec;
    if (!TakeRecord(map, key, rec)) {
        rec.sessionId = AllocSessionId();
    }
    return rec;
}

// 锁外调用，避免持锁跨进程写事件
void WriteAirtimeUeEvent(const std::string &eventName, std::vector<BtChrEventParam> &params)
{
    BtChrCarUeEventWrite(eventName, params);
}

// Stack addresses are lowercase, whereas AdapterManager and profile services can pass uppercase addresses.
std::string PeerKey(std::string addr)
{
    for (char &ch : addr) {
        if (ch >= 'A' && ch <= 'F') {
            ch += 'a' - 'A';
        }
    }
    return addr;
}

// Accessed with g_airtimeMutex held and a normalized key.
uint16_t GetBleConnInterval(const std::string &key)
{
    auto it = g_bleConnIntervalMap.find(key);
    return it == g_bleConnIntervalMap.end() ? 0 : it->second;
}

// 调用者需持有 g_airtimeMutex
std::string GetAdvPkgName(int32_t advertiserId)
{
    auto it = g_advPkgMap.find(advertiserId);
    return it == g_advPkgMap.end() ? "" : it->second;
}

// 调用者需持有 g_airtimeMutex；会话结束时消费 GATT 包名缓存
void ConsumeGattPkgName(const std::string &addr, GattAirtimeRecord &rec)
{
    auto it = g_gattPkgMap.find(addr);
    if (it == g_gattPkgMap.end()) {
        return;
    }
    if (rec.pkgName.empty()) {
        rec.pkgName = it->second;
    }
    g_gattPkgMap.erase(it);
}

// 调用者需持有 g_airtimeMutex；缓存满时淘汰已无活跃会话的条目
template <typename PkgMap, typename SessionMap>
bool ReservePkgCacheSlot(PkgMap &pkgMap, const SessionMap &sessionMap, const typename PkgMap::key_type &key)
{
    if (pkgMap.find(key) != pkgMap.end() || pkgMap.size() < MAX_PKG_NAME_CACHE) {
        return true;
    }
    for (auto it = pkgMap.begin(); it != pkgMap.end();) {
        if (sessionMap.find(it->first) == sessionMap.end()) {
            it = pkgMap.erase(it);
        } else {
            ++it;
        }
    }
    return pkgMap.size() < MAX_PKG_NAME_CACHE;
}

bool IsValidCodecIndex(int codecIndex)
{
    return codecIndex >= 0 && codecIndex != CODEC_INDEX_UNKNOWN_UINT16;
}

// 调用者需持有 g_airtimeMutex
void ApplyLastA2dpCodec(const std::string &addr, A2dpAirtimeRecord &rec)
{
    auto it = g_a2dpLastCodec.find(addr);
    if (it != g_a2dpLastCodec.end()) {
        rec.codecIndex = it->second.first;
        rec.bitrateBps = it->second.second;
    }
}

void UpdateA2dpCodec(A2dpAirtimeRecord &rec, int codecIndex, int bitrateBps)
{
    if (IsValidCodecIndex(codecIndex)) {
        rec.codecIndex = codecIndex;
    }
    if (bitrateBps > 0) {
        rec.bitrateBps = bitrateBps;
    }
}

void ReportA2dpUeAirtime(const std::string &addr, const A2dpAirtimeRecord &rec)
{
    HILOGI("[BtChrUe2g4] a2dp airtime report addr=%{public}s role=%{public}d failScene=%{public}d",
        GET_ENCRYPT_ADDR(addr), rec.role, rec.failScene);
    int32_t bitrateBps = rec.bitrateBps;
    if (bitrateBps < 0 || (bitrateBps > 0 && (rec.codecIndex < 0 || bitrateBps > A2DP_BITRATE_MAX_BPS))) {
        HILOGW("[BtChrUe2g4] a2dp airtime invalid bitrate %{public}d codec %{public}d, reset to 0",
            bitrateBps, rec.codecIndex);
        bitrateBps = 0;
    }
    std::vector<BtChrEventParam> params;
    AppendSession(params, rec);
    AppendInt(params, "CODEC_INDEX", rec.codecIndex);
    AppendInt(params, "BITRATE_BPS", bitrateBps);
    AppendInt(params, "ACL_PKT_TYPE", ACL_PKT_TYPE_UNKNOWN);
    AppendInt(params, "RETRY_FACTOR_Q10", RETRY_Q10_NO_RETRANS);
    AppendInt(params, "STATUS", rec.status);
    AppendInt(params, "FAIL_SCENE", rec.failScene);
    AppendInt(params, "ROLE", rec.role);
    WriteAirtimeUeEvent(CHR_UE_BT_2G4_A2DP_AIRTIME, params);
}

void ReportScoUeAirtime(const std::string &addr, const ScoAirtimeRecord &rec)
{
    HILOGI("[BtChrUe2g4] sco airtime report addr=%{public}s failScene=%{public}d",
        GET_ENCRYPT_ADDR(addr), rec.failScene);
    std::vector<BtChrEventParam> params;
    AppendSession(params, rec);
    AppendInt(params, "SCO_CODEC", rec.scoCodec);
    AppendInt(params, "PKT_TYPE", rec.pktType);
    AppendInt(params, "T_SCO", rec.tScoUs > 0 ? rec.tScoUs : SCO_T_TSCO_DEFAULT_TS);
    AppendInt(params, "RETRY_FACTOR_Q10", RETRY_Q10_NO_RETRANS);
    AppendInt(params, "HCI_STATUS", rec.hciStatus);
    AppendInt(params, "FAIL_SCENE", rec.failScene);
    WriteAirtimeUeEvent(CHR_UE_BT_2G4_SCO_AIRTIME, params);
}

// REPORT_RATE_HZ 与 REPORT_SIZE_B 均为活跃期内的会话均值，NOTIF_COUNT 为会话总次数
void ReportHidUeAirtime(const std::string &event, const std::string &addr, const HidAirtimeRecord &rec)
{
    HILOGI("[BtChrUe2g4] hid airtime report event=%{public}s addr=%{public}s le=%{public}d failScene=%{public}d",
        event.c_str(), GET_ENCRYPT_ADDR(addr), static_cast<int>(rec.isLe), rec.failScene);
    int32_t reportRate = RatePerSec(rec.reportCount, rec.activeSteadyMs);
    int32_t reportSize = rec.reportCount > 0 ? ClampToInt32(rec.reportBytes / rec.reportCount) : 0;
    std::vector<BtChrEventParam> params;
    AppendSession(params, rec);
    if (rec.isLe) {
        AppendInt(params, "CONN_INTERVAL", rec.connInterval);
        AppendInt(params, "REPORT_RATE_HZ", reportRate);
        AppendInt(params, "REPORT_SIZE_B", reportSize);
        AppendInt(params, "NOTIF_COUNT", rec.notifCount);
        AppendInt(params, "PHY", PHY_UNKNOWN);
    } else {
        AppendInt(params, "REPORT_RATE_HZ", reportRate);
        AppendInt(params, "REPORT_SIZE_B", reportSize);
        AppendInt(params, "ACL_PKT_TYPE", ACL_PKT_TYPE_UNKNOWN);
        AppendInt(params, "BR_SCHED_SLOTS", SCHED_SLOTS_UNKNOWN);
    }
    AppendInt(params, "STATUS", rec.status);
    AppendInt(params, "FAIL_SCENE", rec.failScene);
    WriteAirtimeUeEvent(event, params);
}

void ReportSocketUeAirtime(const SocketAirtimeRecord &rec)
{
    int32_t payloadBps = RatePerSec(rec.txBytes * BITS_PER_BYTE, rec.activeSteadyMs);
    HILOGI("[BtChrUe2g4] socket airtime report addr=%{public}s ch=%{public}d svc=%{public}d failScene=%{public}d",
        GET_ENCRYPT_ADDR(rec.addr), rec.channel, rec.serviceType, rec.failScene);
    std::vector<BtChrEventParam> params;
    AppendSession(params, rec);
    AppendInt(params, "CHANNEL", rec.channel);
    AppendInt(params, "PAYLOAD_BPS", payloadBps);
    AppendInt(params, "ACL_PKT_TYPE", ACL_PKT_TYPE_UNKNOWN);
    AppendInt(params, "BR_SCHED_SLOTS", SCHED_SLOTS_UNKNOWN);
    AppendInt(params, "RETRY_FACTOR_Q10", RETRY_Q10_NO_RETRANS);
    AppendInt(params, "STATUS", rec.status);
    AppendInt(params, "FAIL_SCENE", rec.failScene);
    AppendInt(params, "SERVICE_TYPE", rec.serviceType);
    WriteAirtimeUeEvent(CHR_UE_BT_2G4_BR_SOCKET_AIRTIME, params);
}

void ReportGattUeAirtime(const std::string &addr, const GattAirtimeRecord &rec)
{
    int32_t payloadBps = RatePerSec((rec.txBytes + rec.rxBytes) * BITS_PER_BYTE, rec.activeSteadyMs);
    HILOGI("[BtChrUe2g4] gatt airtime report addr=%{public}s payloadBps=%{public}d failScene=%{public}d",
        GET_ENCRYPT_ADDR(addr), payloadBps, rec.failScene);
    std::vector<BtChrEventParam> params;
    AppendSession(params, rec);
    AppendInt(params, "CONN_INTERVAL", rec.connInterval);
    AppendInt(params, "PHY", PHY_UNKNOWN);
    AppendInt(params, "TX_BYTES", ClampToInt32(rec.txBytes));
    AppendInt(params, "RX_BYTES", ClampToInt32(rec.rxBytes));
    AppendInt(params, "PAYLOAD_BPS", payloadBps);
    AppendInt(params, "RETRY_FACTOR_X100", RETRY_X100_NO_RETRANS);
    AppendInt(params, "STATUS", rec.status);
    AppendPkg(params, rec.pkgName);
    AppendInt(params, "FAIL_SCENE", rec.failScene);
    WriteAirtimeUeEvent(CHR_UE_BT_2G4_BLE_GATT_AIRTIME, params);
}

void ReportAdvUeAirtime(int32_t advertiserId, const AdvAirtimeRecord &rec)
{
    HILOGI("[BtChrUe2g4] ble adv airtime report advId=%{public}d failScene=%{public}d",
        advertiserId, rec.failScene);
    std::vector<BtChrEventParam> params;
    AppendSession(params, rec);
    AppendInt(params, "ADV_INTERVAL", rec.advIntervalSlot);
    AppendInt(params, "ADV_TYPE", rec.advType);
    AppendInt(params, "PAYLOAD_LEN_B", rec.payloadLenB);
    AppendPkg(params, rec.pkgName);
    AppendInt(params, "PHY", PHY_UNKNOWN);
    WriteAirtimeUeEvent(CHR_UE_BT_2G4_BLE_ADV_AIRTIME, params);
}

// HID 的 BR 与 BLE HOGP 共用同一张表，按 isLe 区分归属
void HidStart(const std::string &addr, bool isLe)
{
    const auto key = PeerKey(addr);
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    HidAirtimeRecord &rec = g_hidMap[key];
    BeginSession(rec);
    rec.isLe = isLe;
    if (isLe) {
        rec.connInterval = GetBleConnInterval(key);
    }
}

void HidActive(const std::string &addr, bool isLe)
{
    const auto key = PeerKey(addr);
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    HidAirtimeRecord &rec = g_hidMap[key];
    if (EnsureSession(rec)) {
        rec.isLe = isLe;
        if (isLe) {
            rec.connInterval = GetBleConnInterval(key);
        }
    } else if (rec.isLe != isLe) {
        return;
    }
    if (MarkActive(rec)) {
        rec.activeSteadyMs = NowSteadyMs();
    }
}

void HidReportData(const std::string &addr, bool isLe, int len)
{
    if (len <= 0) {
        return;
    }
    const auto key = PeerKey(addr);
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    auto it = g_hidMap.find(key);
    if (it != g_hidMap.end() && it->second.isLe == isLe) {
        it->second.reportCount++;
        it->second.reportBytes += len;
        it->second.notifCount++;
    }
}

bool TakeHidRecord(const std::string &addr, bool isLe, HidAirtimeRecord &rec)
{
    const auto key = PeerKey(addr);
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    auto it = g_hidMap.find(key);
    if (it == g_hidMap.end() || it->second.isLe != isLe) {
        return false;
    }
    rec = it->second;
    g_hidMap.erase(it);
    return true;
}

void HidStop(const std::string &event, const std::string &addr, bool isLe, int status)
{
    HidAirtimeRecord rec;
    if (!TakeHidRecord(addr, isLe, rec)) {
        return;
    }
    MarkStopped(rec, HID_FAIL_SCENE_CONN_FAIL);
    rec.status = status;
    ReportHidUeAirtime(event, addr, rec);
}

void HidFail(const std::string &event, const std::string &addr, bool isLe, int status)
{
    HidAirtimeRecord rec;
    if (!TakeHidRecord(addr, isLe, rec)) {
        return;
    }
    MarkFailed(rec, HID_FAIL_SCENE_CONN_FAIL);
    rec.status = status;
    ReportHidUeAirtime(event, addr, rec);
}

bool TakeAdvRecord(int32_t advertiserId, AdvAirtimeRecord &rec)
{
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    if (!TakeRecord(g_advMap, advertiserId, rec)) {
        return false;
    }
    g_advPkgMap.erase(advertiserId);
    return true;
}
}  // namespace

void BtChrUe2g4BleConnInterval(const std::string &addr, uint16_t interval)
{
    if (addr.empty() || interval == 0) {
        return;
    }
    const auto key = PeerKey(addr);
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    g_bleConnIntervalMap[key] = interval;
    auto hid = g_hidMap.find(key);
    if (hid != g_hidMap.end() && hid->second.isLe && !hid->second.linkEnded) {
        hid->second.connInterval = interval;
    }
    auto gatt = g_gattMap.find(key);
    if (gatt != g_gattMap.end() && !gatt->second.linkEnded) {
        gatt->second.connInterval = interval;
    }
}

void BtChrUe2g4BleLinkDisconnected(const std::string &addr)
{
    const auto key = PeerKey(addr);
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    g_bleConnIntervalMap.erase(key);
    // Profile stops can be delivered after ACL disconnection. Freeze the old link's values.
    auto hid = g_hidMap.find(key);
    if (hid != g_hidMap.end() && hid->second.isLe) {
        hid->second.linkEnded = true;
    }
    auto gatt = g_gattMap.find(key);
    if (gatt != g_gattMap.end()) {
        gatt->second.linkEnded = true;
    }
}

void BtChrUe2g4BleGattPkgNameSet(const std::string &addr, const std::string &pkgName)
{
    if (addr.empty() || pkgName.empty()) {
        return;
    }
    const auto key = PeerKey(addr);
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    if (!ReservePkgCacheSlot(g_gattPkgMap, g_gattMap, key)) {
        HILOGW("[BtChrUe2g4] gatt pkg cache full of active sessions, skip addr=%{public}s", GET_ENCRYPT_ADDR(addr));
        return;
    }
    g_gattPkgMap[key] = pkgName;
}

void BtChrUe2g4BleAdvPkgNameSet(int advertiserId, const std::string &pkgName)
{
    if (pkgName.empty()) {
        return;
    }
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    if (!ReservePkgCacheSlot(g_advPkgMap, g_advMap, advertiserId)) {
        HILOGW("[BtChrUe2g4] adv pkg cache full of active sessions, skip advId=%{public}d", advertiserId);
        return;
    }
    g_advPkgMap[advertiserId] = pkgName;
}

// A2DP
void BtChrUe2g4A2dpStart(const std::string &addr)
{
    const auto key = PeerKey(addr);
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    A2dpAirtimeRecord &rec = g_a2dpMap[key];
    BeginSession(rec);
    ApplyLastA2dpCodec(key, rec);
}

void BtChrUe2g4A2dpActive(const std::string &addr, int codecIndex, int bitrateBps, int role)
{
    const auto key = PeerKey(addr);
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    A2dpAirtimeRecord &rec = g_a2dpMap[key];
    if (EnsureSession(rec)) {
        ApplyLastA2dpCodec(key, rec);
    }
    if (!MarkActive(rec)) {
        return;
    }
    rec.role = role;
    UpdateA2dpCodec(rec, codecIndex, bitrateBps);
}

void BtChrUe2g4A2dpSinkCodec(const std::string &addr, int codecIndex, int bitrateBps)
{
    const auto key = PeerKey(addr);
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    if (IsValidCodecIndex(codecIndex)) {
        g_a2dpLastCodec[key] = {codecIndex, bitrateBps};
    }
    A2dpAirtimeRecord &rec = g_a2dpMap[key];
    EnsureSession(rec);
    UpdateA2dpCodec(rec, codecIndex, bitrateBps);
}

void BtChrUe2g4A2dpStop(const std::string &addr)
{
    A2dpAirtimeRecord rec;
    {
        std::lock_guard<std::mutex> lock(g_airtimeMutex);
        if (!TakeRecord(g_a2dpMap, PeerKey(addr), rec)) {
            return;
        }
    }
    rec.stopTs = NowBoottimeMs();
    ReportA2dpUeAirtime(addr, rec);
}

void BtChrUe2g4A2dpFail(const std::string &addr, int status, int failScene)
{
    A2dpAirtimeRecord rec;
    {
        std::lock_guard<std::mutex> lock(g_airtimeMutex);
        rec = TakeOrNewRecord(g_a2dpMap, PeerKey(addr));
    }
    MarkFailed(rec, failScene);
    rec.status = status;
    ReportA2dpUeAirtime(addr, rec);
}

// SCO
void BtChrUe2g4ScoStart(const std::string &addr)
{
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    BeginSession(g_scoMap[PeerKey(addr)]);
}

void BtChrUe2g4ScoActive(const std::string &addr, int codec, int pktType, int tScoUs)
{
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    ScoAirtimeRecord &rec = g_scoMap[PeerKey(addr)];
    EnsureSession(rec);
    MarkActive(rec);
    if (codec > 0) {
        rec.scoCodec = codec;
    }
    if (pktType > 0) {
        rec.pktType = pktType;
    }
    if (tScoUs > 0) {
        rec.tScoUs = tScoUs;
    }
}

void BtChrUe2g4ScoStop(const std::string &addr, int hciStatus, int failScene)
{
    ScoAirtimeRecord rec;
    {
        std::lock_guard<std::mutex> lock(g_airtimeMutex);
        if (!TakeRecord(g_scoMap, PeerKey(addr), rec)) {
            return;
        }
    }
    MarkStopped(rec, SCO_FAIL_SCENE_CONN_FAIL);
    rec.hciStatus = hciStatus;
    if (failScene > 0) {
        // 调用方明确失败归因时优先使用
        rec.failTs = rec.stopTs;
        rec.failScene = failScene;
    }
    ReportScoUeAirtime(addr, rec);
}

void BtChrUe2g4ScoFail(const std::string &addr, int hciStatus, int failScene)
{
    ScoAirtimeRecord rec;
    {
        std::lock_guard<std::mutex> lock(g_airtimeMutex);
        rec = TakeOrNewRecord(g_scoMap, PeerKey(addr));
    }
    MarkFailed(rec, failScene);
    rec.hciStatus = hciStatus;
    ReportScoUeAirtime(addr, rec);
}

// BR HID
void BtChrUe2g4BrHidStart(const std::string &addr)
{
    HidStart(addr, false);
}

void BtChrUe2g4BrHidActive(const std::string &addr)
{
    HidActive(addr, false);
}

void BtChrUe2g4BrHidReportData(const std::string &addr, int len)
{
    HidReportData(addr, false, len);
}

void BtChrUe2g4BrHidStop(const std::string &addr, int status)
{
    HidStop(CHR_UE_BT_2G4_BR_HID_AIRTIME, addr, false, status);
}

void BtChrUe2g4BrHidFail(const std::string &addr, int status)
{
    HidFail(CHR_UE_BT_2G4_BR_HID_AIRTIME, addr, false, status);
}

// BR socket，按句柄区分会话，避免同址多会话时按地址误取归属
void BtChrUe2g4BrSocketStart(int32_t handle, const std::string &addr, int channel, int serviceType)
{
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    SocketAirtimeRecord &rec = g_socketMap[handle];
    BeginSession(rec);
    rec.addr = addr;
    rec.channel = channel;
    rec.serviceType = serviceType;
}

void BtChrUe2g4BrSocketActive(int32_t handle, const std::string &addr)
{
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    SocketAirtimeRecord &rec = g_socketMap[handle];
    if (EnsureSession(rec)) {
        rec.addr = addr;
    }
    if (MarkActive(rec)) {
        rec.activeSteadyMs = NowSteadyMs();
    }
}

void BtChrUe2g4BrSocketData(int32_t handle, int len)
{
    if (len <= 0) {
        return;
    }
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    auto it = g_socketMap.find(handle);
    if (it != g_socketMap.end()) {
        it->second.txBytes += len;
    }
}

void BtChrUe2g4BrSocketStop(int32_t handle, int status)
{
    SocketAirtimeRecord rec;
    {
        std::lock_guard<std::mutex> lock(g_airtimeMutex);
        if (!TakeRecord(g_socketMap, handle, rec)) {
            return;
        }
    }
    MarkStopped(rec, SOCKET_FAIL_SCENE_CONN_FAIL);
    rec.status = status;
    ReportSocketUeAirtime(rec);
}

void BtChrUe2g4BrSocketFail(int32_t handle, const std::string &addr, int status, int failScene)
{
    SocketAirtimeRecord rec;
    {
        std::lock_guard<std::mutex> lock(g_airtimeMutex);
        if (!TakeRecord(g_socketMap, handle, rec)) {
            rec.addr = addr;
            rec.sessionId = AllocSessionId();
        }
    }
    MarkFailed(rec, failScene);
    rec.status = status;
    ReportSocketUeAirtime(rec);
}

// BLE HOGP
void BtChrUe2g4BleHogpStart(const std::string &addr)
{
    HidStart(addr, true);
}

void BtChrUe2g4BleHogpActive(const std::string &addr)
{
    HidActive(addr, true);
}

void BtChrUe2g4BleHogpReportData(const std::string &addr, int len)
{
    HidReportData(addr, true, len);
}

void BtChrUe2g4BleHogpStop(const std::string &addr, int status)
{
    HidStop(CHR_UE_BT_2G4_BLE_HOGP_AIRTIME, addr, true, status);
}

void BtChrUe2g4BleHogpFail(const std::string &addr, int status)
{
    HidFail(CHR_UE_BT_2G4_BLE_HOGP_AIRTIME, addr, true, status);
}

// BLE GATT
void BtChrUe2g4BleGattStart(const std::string &addr, const std::string &pkgName)
{
    const auto key = PeerKey(addr);
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    GattAirtimeRecord &rec = g_gattMap[key];
    BeginSession(rec);
    rec.connInterval = GetBleConnInterval(key);
    rec.pkgName = pkgName;
}

void BtChrUe2g4BleGattActive(const std::string &addr)
{
    const auto key = PeerKey(addr);
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    GattAirtimeRecord &rec = g_gattMap[key];
    if (EnsureSession(rec)) {
        rec.connInterval = GetBleConnInterval(key);
    }
    if (MarkActive(rec)) {
        rec.activeSteadyMs = NowSteadyMs();
    }
}

void BtChrUe2g4BleGattTx(const std::string &addr, int len)
{
    if (len <= 0) {
        return;
    }
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    auto it = g_gattMap.find(PeerKey(addr));
    if (it != g_gattMap.end()) {
        it->second.txBytes += len;
    }
}

void BtChrUe2g4BleGattRx(const std::string &addr, int len)
{
    if (len <= 0) {
        return;
    }
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    auto it = g_gattMap.find(PeerKey(addr));
    if (it != g_gattMap.end()) {
        it->second.rxBytes += len;
    }
}

void BtChrUe2g4BleGattStop(const std::string &addr, int status)
{
    const auto key = PeerKey(addr);
    GattAirtimeRecord rec;
    {
        std::lock_guard<std::mutex> lock(g_airtimeMutex);
        if (!TakeRecord(g_gattMap, key, rec)) {
            return;
        }
        ConsumeGattPkgName(key, rec);
    }
    MarkStopped(rec, GATT_FAIL_SCENE_CONN_OPEN);
    rec.status = status;
    ReportGattUeAirtime(addr, rec);
}

void BtChrUe2g4BleGattFail(const std::string &addr, int status, int failScene)
{
    const auto key = PeerKey(addr);
    GattAirtimeRecord rec;
    {
        std::lock_guard<std::mutex> lock(g_airtimeMutex);
        if (!TakeRecord(g_gattMap, key, rec)) {
            rec.sessionId = AllocSessionId();
            rec.connInterval = GetBleConnInterval(key);
        }
        ConsumeGattPkgName(key, rec);
    }
    MarkFailed(rec, failScene);
    rec.status = status;
    ReportGattUeAirtime(addr, rec);
}

// BLE advertise
void BtChrUe2g4BleAdvStart(int advertiserId, int advIntervalSlot, int advType,
    int payloadLenB, const std::string &pkgName)
{
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    AdvAirtimeRecord &rec = g_advMap[advertiserId];
    BeginSession(rec);
    rec.advIntervalSlot = advIntervalSlot;
    rec.advType = advType;
    rec.payloadLenB = payloadLenB;
    rec.pkgName = pkgName.empty() ? GetAdvPkgName(advertiserId) : pkgName;
}

void BtChrUe2g4BleAdvActive(int advertiserId)
{
    std::lock_guard<std::mutex> lock(g_airtimeMutex);
    AdvAirtimeRecord &rec = g_advMap[advertiserId];
    if (EnsureSession(rec)) {
        rec.pkgName = GetAdvPkgName(advertiserId);
    }
    MarkActive(rec);
}

void BtChrUe2g4BleAdvStop(int advertiserId)
{
    AdvAirtimeRecord rec;
    if (!TakeAdvRecord(advertiserId, rec)) {
        return;
    }
    rec.stopTs = NowBoottimeMs();
    ReportAdvUeAirtime(advertiserId, rec);
}

void BtChrUe2g4BleAdvFail(int advertiserId, int failScene)
{
    AdvAirtimeRecord rec;
    if (!TakeAdvRecord(advertiserId, rec)) {
        return;
    }
    MarkFailed(rec, failScene);
    ReportAdvUeAirtime(advertiserId, rec);
}

}  // namespace bluetooth
}  // namespace OHOS
