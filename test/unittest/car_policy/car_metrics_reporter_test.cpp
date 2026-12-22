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

#include <gtest/gtest.h>
#include <memory>

#include "bt_chr_ue_manager.h"
#include "interface_profile_pbap_pce.h"
#include "log.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::bluetooth;

namespace OHOS {
namespace bluetooth {

// GetCurrentTimeMs() 格式："YYYY-MM-DD HH:MM:SS.mmm"
static const char *TS_1 = "2026-09-07 10:00:00.000";
static const char *TS_2 = "2026-09-07 10:00:01.500";
static const char *TS_3 = "2026-09-07 10:00:03.000";
static const char *TS_4 = "2026-09-07 10:00:05.200";
static const char *TS_5 = "2026-09-07 10:00:10.123";
static const char *PBAP_ADDR = "00:11:22:33:44:55";

// profileType: 0=HFP, 1=A2DP_SINK；reconnect: 1=车机策略回连, 0=其他

class CarMetricsReporterTest : public testing::Test {
public:
    static void SetUpTestCase(void)
    {
        HILOGI("CarMetricsReporterTest::SetUpTestCase start");
    }
    static void TearDownTestCase(void)
    {
        HILOGI("CarMetricsReporterTest::TearDownTestCase");
    }
    void SetUp() override
    {
        HILOGI("CarMetricsReporterTest::SetUp start");
        reporter_ = std::make_unique<CarMetricsReporter>();
    }
    void TearDown() override
    {
        HILOGI("CarMetricsReporterTest::TearDown start");
        reporter_ = nullptr;
    }

protected:
    std::unique_ptr<CarMetricsReporter> reporter_;
};

/**
 * @tc.name: Car_metrics_reporter_ReportCallRecord_Normal_001
 * @tc.desc: 通话记录上报，正常参数不崩溃
 * @tc.type: FUNC
 */
HWTEST_F(CarMetricsReporterTest, Car_metrics_reporter_ReportCallRecord_Normal_001, TestSize.Level0)
{
    HILOGI("Car_metrics_reporter_ReportCallRecord_Normal_001 enter");
    reporter_->ReportCallRecord(TS_1, TS_2, TS_3, "[1:3, 0:8, 1:15]");
    SUCCEED();
    HILOGI("Car_metrics_reporter_ReportCallRecord_Normal_001 end");
}

/**
 * @tc.name: Car_metrics_reporter_ReportCallRecord_MissingIncoming_002
 * @tc.desc: 通话记录上报，incoming 缺失不崩溃
 * @tc.type: FUNC
 */
HWTEST_F(CarMetricsReporterTest, Car_metrics_reporter_ReportCallRecord_MissingIncoming_002, TestSize.Level0)
{
    HILOGI("Car_metrics_reporter_ReportCallRecord_MissingIncoming_002 enter");
    reporter_->ReportCallRecord("", TS_1, TS_2, "[0:5]");
    SUCCEED();
    HILOGI("Car_metrics_reporter_ReportCallRecord_MissingIncoming_002 end");
}

/**
 * @tc.name: Car_metrics_reporter_ReportCallRecord_EmptySco_003
 * @tc.desc: 通话记录上报，SCO 列表为空不崩溃
 * @tc.type: FUNC
 */
HWTEST_F(CarMetricsReporterTest, Car_metrics_reporter_ReportCallRecord_EmptySco_003, TestSize.Level0)
{
    HILOGI("Car_metrics_reporter_ReportCallRecord_EmptySco_003 enter");
    reporter_->ReportCallRecord(TS_1, TS_2, TS_3, "[]");
    SUCCEED();
    HILOGI("Car_metrics_reporter_ReportCallRecord_EmptySco_003 end");
}

/**
 * @tc.name: Car_metrics_reporter_ReportPbapSync_Normal_004
 * @tc.desc: PBAP 连接与同步成功，保留所有时点和结果字段
 * @tc.type: FUNC
 */
HWTEST_F(CarMetricsReporterTest, Car_metrics_reporter_ReportPbapSync_Normal_004, TestSize.Level0)
{
    HILOGI("Car_metrics_reporter_ReportPbapSync_Normal_004 enter");
    PbapSyncRecord record;
    record.connecting = TS_1;
    record.connected = TS_2;
    record.syncStart = TS_3;
    record.syncEnd = TS_4;
    const auto report = CarMetricsReporter::BuildPbapSyncReport(PBAP_ADDR, record, TS_5);
    EXPECT_EQ(report.addr, PBAP_ADDR);
    EXPECT_EQ(report.pbapConnecting, TS_1);
    EXPECT_EQ(report.pbapConnected, TS_2);
    EXPECT_EQ(report.syncStart, TS_3);
    EXPECT_EQ(report.syncEnd, TS_4);
    EXPECT_EQ(report.pbapDisconnected, TS_5);
    EXPECT_EQ(report.connResult, 1);
    EXPECT_EQ(report.connFailReason, PBAP_PCE_CONN_FAIL_NONE);
    EXPECT_TRUE(report.hasSyncResult);
    EXPECT_EQ(report.syncResult, 1);
    EXPECT_EQ(report.syncFailReason, PBAP_PCE_SYNC_FAIL_NONE);
    HILOGI("Car_metrics_reporter_ReportPbapSync_Normal_004 end");
}

/**
 * @tc.name: Car_metrics_reporter_ReportPbapSync_PartialMissing_005
 * @tc.desc: PBAP 连接失败且未开始同步，不带同步结果
 * @tc.type: FUNC
 */
HWTEST_F(CarMetricsReporterTest, Car_metrics_reporter_ReportPbapSync_PartialMissing_005, TestSize.Level0)
{
    HILOGI("Car_metrics_reporter_ReportPbapSync_PartialMissing_005 enter");
    PbapSyncRecord record;
    record.connecting = TS_1;
    record.connFailReason = PBAP_PCE_CONN_FAIL_TIMEOUT;
    const auto report = CarMetricsReporter::BuildPbapSyncReport(PBAP_ADDR, record, TS_2);
    EXPECT_EQ(report.pbapConnecting, TS_1);
    EXPECT_EQ(report.pbapDisconnected, TS_2);
    EXPECT_EQ(report.connResult, 0);
    EXPECT_EQ(report.connFailReason, PBAP_PCE_CONN_FAIL_TIMEOUT);
    EXPECT_TRUE(report.pbapConnected.empty());
    EXPECT_TRUE(report.syncStart.empty());
    EXPECT_TRUE(report.syncEnd.empty());
    EXPECT_FALSE(report.hasSyncResult);

    PbapSyncRecord cancelled;
    cancelled.connecting = TS_1;
    const auto cancelledReport = CarMetricsReporter::BuildPbapSyncReport(PBAP_ADDR, cancelled, TS_2);
    EXPECT_EQ(cancelledReport.connResult, 0);
    EXPECT_EQ(cancelledReport.connFailReason, PBAP_PCE_CONN_FAIL_NONE);
    HILOGI("Car_metrics_reporter_ReportPbapSync_PartialMissing_005 end");
}

/**
 * @tc.name: Car_metrics_reporter_ReportPbapSync_AllEmpty_006
 * @tc.desc: PBAP 同步上报，全空参数不崩溃
 * @tc.type: FUNC
 */
HWTEST_F(CarMetricsReporterTest, Car_metrics_reporter_ReportPbapSync_AllEmpty_006, TestSize.Level0)
{
    HILOGI("Car_metrics_reporter_ReportPbapSync_AllEmpty_006 enter");
    reporter_->ReportPbapSync("", PbapSyncRecord(), "");
    SUCCEED();
    HILOGI("Car_metrics_reporter_ReportPbapSync_AllEmpty_006 end");
}

/**
 * @tc.name: Car_metrics_reporter_ReportPbapSync_SyncFailed_013
 * @tc.desc: 验证同步失败、同步中断开、开始时点缺失的字段
 * @tc.type: FUNC
 */
HWTEST_F(CarMetricsReporterTest, Car_metrics_reporter_ReportPbapSync_SyncFailed_013, TestSize.Level0)
{
    HILOGI("Car_metrics_reporter_ReportPbapSync_SyncFailed_013 enter");
    PbapSyncRecord failed;
    failed.connecting = TS_1;
    failed.connected = TS_2;
    failed.syncStart = TS_3;
    failed.syncEnd = "Failed to add account";
    failed.syncFailed = true;
    failed.syncFailReason = PBAP_PCE_SYNC_FAIL_DB_TIMEOUT;
    const auto failedReport = CarMetricsReporter::BuildPbapSyncReport(PBAP_ADDR, failed, TS_5);
    EXPECT_EQ(failedReport.connResult, 1);
    EXPECT_TRUE(failedReport.hasSyncResult);
    EXPECT_EQ(failedReport.syncResult, 0);
    EXPECT_EQ(failedReport.syncFailReason, PBAP_PCE_SYNC_FAIL_DB_TIMEOUT);
    EXPECT_EQ(failedReport.syncEnd, "Failed to add account");

    PbapSyncRecord interrupted;
    interrupted.connecting = TS_1;
    interrupted.connected = TS_2;
    interrupted.syncStart = TS_3;
    const auto interruptedReport = CarMetricsReporter::BuildPbapSyncReport(PBAP_ADDR, interrupted, TS_5);
    EXPECT_TRUE(interruptedReport.hasSyncResult);
    EXPECT_EQ(interruptedReport.syncResult, 0);
    EXPECT_EQ(interruptedReport.syncFailReason, PBAP_PCE_SYNC_FAIL_DISCONNECT);
    EXPECT_TRUE(interruptedReport.syncEnd.empty());

    PbapSyncRecord failedBeforeStart;
    failedBeforeStart.connecting = TS_1;
    failedBeforeStart.connected = TS_2;
    failedBeforeStart.syncEnd = "Failed to add account";
    failedBeforeStart.syncFailed = true;
    failedBeforeStart.syncFailReason = PBAP_PCE_SYNC_FAIL_LOCAL_SESSION;
    const auto failedBeforeStartReport = CarMetricsReporter::BuildPbapSyncReport(PBAP_ADDR, failedBeforeStart, TS_5);
    EXPECT_TRUE(failedBeforeStartReport.syncStart.empty());
    EXPECT_TRUE(failedBeforeStartReport.hasSyncResult);
    EXPECT_EQ(failedBeforeStartReport.syncResult, 0);
    EXPECT_EQ(failedBeforeStartReport.syncFailReason, PBAP_PCE_SYNC_FAIL_LOCAL_SESSION);
    HILOGI("Car_metrics_reporter_ReportPbapSync_SyncFailed_013 end");
}

/**
 * @tc.name: Car_metrics_reporter_ReportProfileLinkRecord_HfpReconnect_007
 * @tc.desc: profile 链路记录上报，HFP 车机策略回连不崩溃
 * @tc.type: FUNC
 */
HWTEST_F(CarMetricsReporterTest, Car_metrics_reporter_ReportProfileLinkRecord_HfpReconnect_007, TestSize.Level0)
{
    HILOGI("Car_metrics_reporter_ReportProfileLinkRecord_HfpReconnect_007 enter");
    reporter_->ReportProfileLinkRecord(0, 1, TS_1, TS_2, TS_3);
    SUCCEED();
    HILOGI("Car_metrics_reporter_ReportProfileLinkRecord_HfpReconnect_007 end");
}

/**
 * @tc.name: Car_metrics_reporter_ReportProfileLinkRecord_A2dpNoReconnect_008
 * @tc.desc: profile 链路记录上报，A2DP 非策略回连不崩溃
 * @tc.type: FUNC
 */
HWTEST_F(CarMetricsReporterTest, Car_metrics_reporter_ReportProfileLinkRecord_A2dpNoReconnect_008, TestSize.Level0)
{
    HILOGI("Car_metrics_reporter_ReportProfileLinkRecord_A2dpNoReconnect_008 enter");
    reporter_->ReportProfileLinkRecord(1, 0, TS_1, TS_2, "");
    SUCCEED();
    HILOGI("Car_metrics_reporter_ReportProfileLinkRecord_A2dpNoReconnect_008 end");
}

/**
 * @tc.name: Car_metrics_reporter_ReportProfileLinkRecord_NoConnected_009
 * @tc.desc: profile 链路记录上报，连接未成功就断开（connected 为空）不崩溃
 * @tc.type: FUNC
 */
HWTEST_F(CarMetricsReporterTest, Car_metrics_reporter_ReportProfileLinkRecord_NoConnected_009, TestSize.Level0)
{
    HILOGI("Car_metrics_reporter_ReportProfileLinkRecord_NoConnected_009 enter");
    reporter_->ReportProfileLinkRecord(0, 1, TS_1, "", TS_2);
    SUCCEED();
    HILOGI("Car_metrics_reporter_ReportProfileLinkRecord_NoConnected_009 end");
}

/**
 * @tc.name: Car_metrics_reporter_ReportScanDelay_Normal_010
 * @tc.desc: 扫描时延上报，正常参数不崩溃
 * @tc.type: FUNC
 */
HWTEST_F(CarMetricsReporterTest, Car_metrics_reporter_ReportScanDelay_Normal_010, TestSize.Level0)
{
    HILOGI("Car_metrics_reporter_ReportScanDelay_Normal_010 enter");
    reporter_->ReportScanDelay(TS_1, TS_2, TS_3);
    SUCCEED();
    HILOGI("Car_metrics_reporter_ReportScanDelay_Normal_010 end");
}

/**
 * @tc.name: Car_metrics_reporter_ReportScanDelay_FoundNotFinished_011
 * @tc.desc: 扫描时延上报，扫描发现设备但未结束不崩溃
 * @tc.type: FUNC
 */
HWTEST_F(CarMetricsReporterTest, Car_metrics_reporter_ReportScanDelay_FoundNotFinished_011, TestSize.Level0)
{
    HILOGI("Car_metrics_reporter_ReportScanDelay_FoundNotFinished_011 enter");
    reporter_->ReportScanDelay(TS_1, TS_2, "");
    SUCCEED();
    HILOGI("Car_metrics_reporter_ReportScanDelay_FoundNotFinished_011 end");
}

/**
 * @tc.name: Car_metrics_reporter_ReportScanDelay_AllEmpty_012
 * @tc.desc: 扫描时延上报，全空参数不崩溃
 * @tc.type: FUNC
 */
HWTEST_F(CarMetricsReporterTest, Car_metrics_reporter_ReportScanDelay_AllEmpty_012, TestSize.Level0)
{
    HILOGI("Car_metrics_reporter_ReportScanDelay_AllEmpty_012 enter");
    reporter_->ReportScanDelay("", "", "");
    SUCCEED();
    HILOGI("Car_metrics_reporter_ReportScanDelay_AllEmpty_012 end");
}
}  // namespace bluetooth
}  // namespace OHOS
