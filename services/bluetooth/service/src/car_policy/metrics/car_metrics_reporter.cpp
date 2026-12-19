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

#include "car_metrics_reporter.h"

#ifndef LOG_TAG
#define LOG_TAG "bt_service_car_policy_metrics"
#endif
#include "log.h"

#include "bt_chr_ue_manager.h"
#include "interface_profile_pbap_pce.h"

namespace OHOS {
namespace bluetooth {
namespace {
constexpr int32_t CONTACTS_RESULT_FAIL = 0;
constexpr int32_t CONTACTS_RESULT_SUCCESS = 1;

void FillPbapSyncResult(const PbapSyncRecord &record, ContactsSynStatusRecord &out)
{
    // 即使未采集到开始时点，也保留已知的同步结束结果。
    if (record.syncStart.empty() && record.syncEnd.empty()) {
        return;
    }
    out.hasSyncResult = true;
    if (!record.syncFailed && !record.syncEnd.empty()) {
        out.syncResult = CONTACTS_RESULT_SUCCESS;
        out.syncFailReason = PBAP_PCE_SYNC_FAIL_NONE;
        return;
    }
    int reason = record.syncFailed ? record.syncFailReason : PBAP_PCE_SYNC_FAIL_DISCONNECT;
    out.syncResult = CONTACTS_RESULT_FAIL;
    out.syncFailReason = (reason > PBAP_PCE_SYNC_FAIL_NONE) ? reason : PBAP_PCE_SYNC_FAIL_OBEX_ERR;
}
}  // namespace

void CarMetricsReporter::ReportCallRecord(const std::string &callIncoming, const std::string &callStart,
                                          const std::string &callEnd, const std::string &scoSwitch)
{
    auto ue = BtChrUeManager::GetInstance();
    if (ue == nullptr) {
        HILOGW("BtChrUeManager null, skip ReportCallRecord");
        return;
    }
    ue->WriteCallServiceStatusRecordUe(callIncoming, callStart, callEnd, scoSwitch);
}

void CarMetricsReporter::ReportPbapSync(const std::string &addr, const PbapSyncRecord &record,
                                        const std::string &disconnected)
{
    auto ue = BtChrUeManager::GetInstance();
    if (ue == nullptr) {
        HILOGW("BtChrUeManager null, skip ReportPbapSync");
        return;
    }
    ue->WriteContactsSynStatusRecordUe(BuildPbapSyncReport(addr, record, disconnected));
}

ContactsSynStatusRecord CarMetricsReporter::BuildPbapSyncReport(
    const std::string &addr, const PbapSyncRecord &record, const std::string &disconnected)
{
    ContactsSynStatusRecord out;
    out.addr = addr;
    out.pbapConnecting = record.connecting;
    out.pbapConnected = record.connected;
    out.syncStart = record.syncStart;
    out.syncEnd = record.syncEnd;
    out.pbapDisconnected = disconnected;
    bool connSucceeded = !record.connected.empty() && record.connFailReason == PBAP_PCE_CONN_FAIL_NONE;
    out.connResult = connSucceeded ? CONTACTS_RESULT_SUCCESS : CONTACTS_RESULT_FAIL;
    out.connFailReason = record.connFailReason;
    FillPbapSyncResult(record, out);
    return out;
}

void CarMetricsReporter::ReportProfileLinkRecord(int profileType, int reconnect,
                                                 const std::string &connecting, const std::string &connected,
                                                 const std::string &disconnected)
{
    auto ue = BtChrUeManager::GetInstance();
    if (ue == nullptr) {
        HILOGW("BtChrUeManager null, skip ReportProfileLinkRecord");
        return;
    }
    ue->WriteCallMusicLinkStatusRecordUe(profileType, reconnect, connecting, connected, disconnected);
}

void CarMetricsReporter::ReportScanDelay(const std::string &startTime, const std::string &foundTime,
                                         const std::string &finishedTime)
{
    auto ue = BtChrUeManager::GetInstance();
    if (ue == nullptr) {
        HILOGW("BtChrUeManager null, skip ReportScanDelay");
        return;
    }
    ue->WriteScanDelayUe(startTime, foundTime, finishedTime);
}

}  // namespace bluetooth
}  // namespace OHOS
