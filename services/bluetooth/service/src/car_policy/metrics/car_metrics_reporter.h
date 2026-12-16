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

#ifndef CAR_METRICS_REPORTER_H
#define CAR_METRICS_REPORTER_H

#include <string>

namespace OHOS {
namespace bluetooth {

struct ContactsSynStatusRecord;

/// 单次 PBAP 会话的通讯录同步采集数据（CONTACTS_SYN_STATUS_RECORD）。
/// 时点为 GetCurrentTimeMs() 格式化串，缺失为空串。
struct PbapSyncRecord {
    std::string connecting;
    std::string connected;
    std::string syncStart;
    std::string syncEnd;
    int connFailReason {0};   ///< PbapPceConnFailReason，NONE 表示连接成功
    bool syncFailed {false};
    int syncFailReason {0};   ///< PbapPceSyncFailReason，仅 syncFailed 时有效
};

/// 数据上报门面：封装通话记录、扫描延迟、PBAP 同步等指标上报，通过 BtChrUeManager 写入 UE 事件。
/// 薄包装 BtChrUeManager，提供语义化 API 供 CarPolicyManager 调用。
class CarMetricsReporter {
public:
    CarMetricsReporter() = default;
    ~CarMetricsReporter() = default;

    /// 通话记录上报（BT_CALL_SERVICE_STATUS_RECORD）。
    /// 时间为 GetCurrentTimeMs() 格式化串；scoSwitch 为 "[1:3, 0:8]" 形式拼接串。
    void ReportCallRecord(const std::string &callIncoming, const std::string &callStart,
                          const std::string &callEnd, const std::string &scoSwitch);

    /// PBAP 通讯录同步上报（CONTACTS_SYN_STATUS_RECORD），在 PBAP 断开时调用。
    /// 同步开始或结束过才上报 SYNCRESULT：未收到完成且未收到失败视为同步中被断开。
    void ReportPbapSync(const std::string &addr, const PbapSyncRecord &record, const std::string &disconnected);
    static ContactsSynStatusRecord BuildPbapSyncReport(
        const std::string &addr, const PbapSyncRecord &record, const std::string &disconnected);

    /// Profile 链路上报（BT_CALL_MUSIC_LINK_STATUS_RECORD）。
    /// @param profileType 0=HFP 1=A2DP_SINK  @param reconnect 1=车机策略回连
    void ReportProfileLinkRecord(int profileType, int reconnect, const std::string &connecting,
                                 const std::string &connected, const std::string &disconnected);

    /// 扫描延迟上报（BT_SCAN_DELAY）。三个时点为 GetCurrentTimeMs() 格式化串，缺失传空串。
    void ReportScanDelay(const std::string &startTime, const std::string &foundTime,
                         const std::string &finishedTime);
};

}  // namespace bluetooth
}  // namespace OHOS

#endif  // CAR_METRICS_REPORTER_H
