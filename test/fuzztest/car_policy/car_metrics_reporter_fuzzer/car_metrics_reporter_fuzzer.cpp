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

#include "car_metrics_reporter_fuzzer.h"

#include "car_metrics_reporter.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "../../bt_utils/fuzztest_utils.h"

using namespace OHOS::bluetooth;

namespace OHOS {
namespace {
constexpr size_t FUZZ_STR_LEN_MAX = 32;
constexpr size_t FUZZ_SCO_SWITCH_LEN_MAX = 64;
constexpr int FUZZ_PROFILE_TYPE_MIN = 0;
constexpr int FUZZ_PROFILE_TYPE_MAX = 1;
constexpr int FUZZ_RECONNECT_MIN = 0;
constexpr int FUZZ_RECONNECT_MAX = 1;
}  // namespace

bool DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    CarMetricsReporter reporter;

    // 通话记录上报：fuzz 三个时点串与 SCO 切换拼接串
    std::string callIncoming = provider.ConsumeRandomLengthString(FUZZ_STR_LEN_MAX);
    std::string callStart = provider.ConsumeRandomLengthString(FUZZ_STR_LEN_MAX);
    std::string callEnd = provider.ConsumeRandomLengthString(FUZZ_STR_LEN_MAX);
    std::string scoSwitch = provider.ConsumeRandomLengthString(FUZZ_SCO_SWITCH_LEN_MAX);
    reporter.ReportCallRecord(callIncoming, callStart, callEnd, scoSwitch);

    // PBAP 同步上报：fuzz 五个时点串（空串覆盖"缺失时点"语义）与失败原因
    PbapSyncRecord pbapRecord;
    pbapRecord.connecting = provider.ConsumeRandomLengthString(FUZZ_STR_LEN_MAX);
    pbapRecord.connected = provider.ConsumeRandomLengthString(FUZZ_STR_LEN_MAX);
    pbapRecord.syncStart = provider.ConsumeRandomLengthString(FUZZ_STR_LEN_MAX);
    pbapRecord.syncEnd = provider.ConsumeRandomLengthString(FUZZ_STR_LEN_MAX);
    pbapRecord.connFailReason = provider.ConsumeIntegral<int>();
    pbapRecord.syncFailed = provider.ConsumeBool();
    pbapRecord.syncFailReason = provider.ConsumeIntegral<int>();
    std::string pbapAddr = provider.ConsumeRandomLengthString(FUZZ_STR_LEN_MAX);
    std::string disconnected = provider.ConsumeRandomLengthString(FUZZ_STR_LEN_MAX);
    reporter.ReportPbapSync(pbapAddr, pbapRecord, disconnected);
    // Profile 链路上报：profileType(0=HFP 1=A2DP_SINK)、reconnect(1=车机策略回连)
    int profileType = provider.ConsumeIntegralInRange<int>(FUZZ_PROFILE_TYPE_MIN, FUZZ_PROFILE_TYPE_MAX);
    int reconnect = provider.ConsumeIntegralInRange<int>(FUZZ_RECONNECT_MIN, FUZZ_RECONNECT_MAX);
    std::string linkConnecting = provider.ConsumeRandomLengthString(FUZZ_STR_LEN_MAX);
    std::string linkConnected = provider.ConsumeRandomLengthString(FUZZ_STR_LEN_MAX);
    std::string linkDisconnected = provider.ConsumeRandomLengthString(FUZZ_STR_LEN_MAX);
    reporter.ReportProfileLinkRecord(profileType, reconnect, linkConnecting, linkConnected, linkDisconnected);

    // 扫描延迟上报：fuzz 三个时点串
    std::string scanStart = provider.ConsumeRandomLengthString(FUZZ_STR_LEN_MAX);
    std::string scanFound = provider.ConsumeRandomLengthString(FUZZ_STR_LEN_MAX);
    std::string scanFinished = provider.ConsumeRandomLengthString(FUZZ_STR_LEN_MAX);
    reporter.ReportScanDelay(scanStart, scanFound, scanFinished);
    return true;
}
}  // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < OHOS::FUZZ_DATA_LEN) {
        return 0;
    }
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}
