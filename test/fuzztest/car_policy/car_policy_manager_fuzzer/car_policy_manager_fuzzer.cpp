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

#include "car_policy_manager_fuzzer.h"

#include "car_policy_manager.h"
#include "guard/car_connection_guard.h"
#include "reconnect/reconnect_predicates.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "../../bt_utils/fuzztest_utils.h"

using namespace OHOS::bluetooth;

namespace OHOS {
namespace {
constexpr size_t FUZZ_STR_LEN_MAX = 32;
constexpr int FUZZ_OP_COUNT_MIN = 1;
constexpr int FUZZ_OP_COUNT_MAX = 20;
constexpr int FUZZ_ACL_REASON_MAX = 20;
constexpr int FUZZ_PROFILE_TYPE_MAX = 2;
constexpr int FUZZ_RECONNECT_REASON_MAX = 2;
constexpr int FUZZ_STATE_MIN = 0;
constexpr int FUZZ_STATE_MAX = 4;
constexpr int FUZZ_STATUS_MIN = -1;
constexpr int FUZZ_STATUS_MAX = 2;
constexpr int FUZZ_SMART_CALL_MIN = -3;
constexpr int FUZZ_SMART_CALL_MAX = 10;
constexpr int FUZZ_OUTPUT_PATH_MAX = 9;
constexpr int FUZZ_BOND_STATE_MAX = 12;
constexpr int FUZZ_DISCOVERY_STATE_MAX = 4;
constexpr int FUZZ_CALL_STATE_MAX = 6;
constexpr int FUZZ_SCO_SWITCH_MAX = 8;
constexpr int FUZZ_PBAP_CONN_FAIL_MAX = 5;
constexpr int FUZZ_PBAP_SYNC_FAIL_MAX = 4;

enum FuzzOp : int {
    OP_START_RECONNECT = 0,
    OP_ACL_DISCONNECT,
    OP_PROFILE_STATE_CHANGED,
    OP_FA_STATUS_CHANGED,
    OP_BT_MUSIC_STATUS_CHANGED,
    OP_SMART_CALL_STATUS_CHANGED,
    OP_HIECHO_OUTPUT_PATH,
    OP_BOND_STATE_CHANGED,
    OP_BT_SETTINGS_UI_CHANGED,
    OP_DISCOVERY_STATE_CHANGED,
    OP_SCAN_DEVICE_FOUND,
    OP_CALL_CHANGED,
    OP_SCO_SWITCH_CHANGED,
    OP_PBAP_SYNC_STARTED,
    OP_CANCEL_PENDING_CONNECT,
    OP_IS_ALLOW_CONNECT,
    OP_PBAP_CONNECT_FAILED,
    OP_PBAP_SYNC_FINISHED,
    OP_COUNT,
};
constexpr int OP_LAST = OP_COUNT - 1;

void DispatchFirstOps(CarPolicyManager &mgr, int op, const std::string &addr, FuzzedDataProvider &provider)
{
    switch (op) {
        case OP_START_RECONNECT:
            mgr.StartReconnect(static_cast<ReconnectReason>(
                provider.ConsumeIntegralInRange<int>(0, FUZZ_RECONNECT_REASON_MAX)));
            break;
        case OP_ACL_DISCONNECT:
            mgr.OnAclDisconnect(addr, provider.ConsumeIntegralInRange<int>(0, FUZZ_ACL_REASON_MAX));
            break;
        case OP_PROFILE_STATE_CHANGED:
            mgr.OnProfileStateChanged(addr,
                static_cast<ProfileType>(provider.ConsumeIntegralInRange<int>(0, FUZZ_PROFILE_TYPE_MAX)),
                provider.ConsumeIntegralInRange<int>(FUZZ_STATE_MIN, FUZZ_STATE_MAX),
                provider.ConsumeIntegralInRange<int>(FUZZ_STATE_MIN, FUZZ_STATE_MAX));
            break;
        case OP_FA_STATUS_CHANGED:
            mgr.OnFaStatusChanged(provider.ConsumeIntegralInRange<int>(FUZZ_STATUS_MIN, FUZZ_STATUS_MAX));
            break;
        case OP_BT_MUSIC_STATUS_CHANGED:
            mgr.OnBtMusicStatusChanged(provider.ConsumeIntegralInRange<int>(FUZZ_STATUS_MIN, FUZZ_STATUS_MAX));
            break;
        case OP_SMART_CALL_STATUS_CHANGED:
            mgr.OnSmartCallTransferStatusChanged(
                provider.ConsumeIntegralInRange<int>(FUZZ_SMART_CALL_MIN, FUZZ_SMART_CALL_MAX));
            break;
        case OP_HIECHO_OUTPUT_PATH:
            mgr.OnHiechoNotifyOutputPath(provider.ConsumeIntegralInRange<int>(0, FUZZ_OUTPUT_PATH_MAX), addr);
            break;
        case OP_BOND_STATE_CHANGED:
            mgr.OnBondStateChanged(addr, provider.ConsumeIntegralInRange<int>(0, FUZZ_BOND_STATE_MAX));
            break;
        case OP_BT_SETTINGS_UI_CHANGED:
            mgr.OnBtSettingsUiChanged(provider.ConsumeIntegralInRange<int>(FUZZ_STATUS_MIN, FUZZ_STATUS_MAX));
            break;
        default:
            break;
    }
}

void DispatchSecondOps(CarPolicyManager &mgr, int op, const std::string &addr, FuzzedDataProvider &provider)
{
    switch (op) {
        case OP_DISCOVERY_STATE_CHANGED:
            mgr.OnDiscoveryStateChanged(provider.ConsumeIntegralInRange<int>(0, FUZZ_DISCOVERY_STATE_MAX));
            break;
        case OP_SCAN_DEVICE_FOUND:
            mgr.OnScanDeviceFound();
            break;
        case OP_CALL_CHANGED:
            mgr.OnCallChanged(addr, provider.ConsumeIntegralInRange<int>(0, FUZZ_CALL_STATE_MAX));
            break;
        case OP_SCO_SWITCH_CHANGED:
            mgr.OnScoSwitchChanged(addr, provider.ConsumeIntegralInRange<int>(0, FUZZ_SCO_SWITCH_MAX));
            break;
        case OP_PBAP_SYNC_STARTED:
            mgr.OnPbapSyncStarted(addr);
            break;
        case OP_CANCEL_PENDING_CONNECT:
            mgr.CancelPendingConnectOtherProfiles(addr);
            break;
        case OP_IS_ALLOW_CONNECT:
            mgr.IsAllowConnect(addr,
                static_cast<ProfileType>(provider.ConsumeIntegralInRange<int>(0, FUZZ_PROFILE_TYPE_MAX)));
            break;
        case OP_PBAP_CONNECT_FAILED:
            mgr.OnPbapConnectFailed(addr,
                provider.ConsumeIntegralInRange<int>(0, FUZZ_PBAP_CONN_FAIL_MAX));
            break;
        case OP_PBAP_SYNC_FINISHED:
            mgr.OnPbapSyncFinished(addr,
                provider.ConsumeIntegralInRange<int>(0, FUZZ_PBAP_SYNC_FAIL_MAX));
            break;
        default:
            break;
    }
}
}  // namespace

// 单例不调 Init:仅调用带 initialized_ 守卫的事件入口,未初始化时直接返回。
// OnBluetoothOn/TerminateReconnect 无守卫(会解引用未初始化组件指针),不纳入。
bool DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);

    CarPolicyManager &mgr = CarPolicyManager::GetInstance();

    // 消费 fuzz 数据驱动各事件入口不崩溃
    const int opCount = provider.ConsumeIntegralInRange<int>(FUZZ_OP_COUNT_MIN, FUZZ_OP_COUNT_MAX);
    for (int i = 0; i < opCount; ++i) {
        std::string addr = provider.ConsumeRandomLengthString(FUZZ_STR_LEN_MAX);
        const int op = provider.ConsumeIntegralInRange<int>(OP_START_RECONNECT, OP_LAST);
        if (op < OP_DISCOVERY_STATE_CHANGED) {
            DispatchFirstOps(mgr, op, addr, provider);
        } else {
            DispatchSecondOps(mgr, op, addr, provider);
        }
    }

    // 查询接口不崩溃
    mgr.IsInitialized();
    mgr.GetSessionId();
    mgr.GetBtSettingsUiActive();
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
