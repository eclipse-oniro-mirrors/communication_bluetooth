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

#ifndef LOG_TAG
#define LOG_TAG "bt_fuzz_c_adapter_gap"
#endif

#include "c_adapter_gap_fuzzer.h"

#include <array>
#include <cstddef>
#include <cstdint>

#include "c_adapter_fuzz_utils.h"
#include "bluetooth_log.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "ohos_bt_gap.h"

namespace OHOS {
namespace Bluetooth {
namespace CAdapterFuzz {
namespace {

constexpr int OP_COUNT = 8;
constexpr int OPS_PER_INPUT = 3;
constexpr int TRANSPORT_MAX = 3;
constexpr int SCAN_MODE_MAX = 5;
constexpr int DURATION_MAX = 0xFFFF;
constexpr int LOCAL_NAME_MAX = OHOS_BD_NAME_LEN;
constexpr int LOCAL_MAC_LEN = 6;
constexpr int LOCAL_MAC_SHORT_LEN = 4;

// The radio switches are real device state: run each one once per process so a 300 s
// round cannot keep toggling the adapter.
bool g_enableBleDone = false;
bool g_disableBleDone = false;
bool g_enableBtDone = false;
bool g_disableBtDone = false;

void OpRadioState(void)
{
    if (!g_enableBleDone) {
        g_enableBleDone = true;
        bool ret = EnableBle();
        HILOGI("EnableBle ret: %{public}d", ret);
    }
    if (!g_disableBleDone) {
        g_disableBleDone = true;
        bool ret = DisableBle();
        HILOGI("DisableBle ret: %{public}d", ret);
    }
    if (!g_enableBtDone) {
        g_enableBtDone = true;
        bool ret = EnableBt();
        HILOGI("EnableBt ret: %{public}d", ret);
    }
    if (!g_disableBtDone) {
        g_disableBtDone = true;
        bool ret = DisableBt();
        HILOGI("DisableBt ret: %{public}d", ret);
    }
    int state = GetBtState();
    bool bleEnabled = IsBleEnabled();
    HILOGI("GetBtState: %{public}d IsBleEnabled: %{public}d", state, bleEnabled);
}

void OpLocalAddr(FuzzedDataProvider &provider)
{
    std::array<unsigned char, LOCAL_MAC_LEN> mac {};
    bool shortLen = provider.ConsumeBool();
    unsigned int len = shortLen ? LOCAL_MAC_SHORT_LEN : LOCAL_MAC_LEN;
    bool nullRet = GetLocalAddr(nullptr, len);
    bool ret = GetLocalAddr(mac.data(), len);
    HILOGI("GetLocalAddr null: %{public}d ret: %{public}d len: %{public}u", nullRet, ret, len);
}

void OpLocalName(FuzzedDataProvider &provider)
{
    std::array<unsigned char, LOCAL_NAME_MAX> name {};
    size_t len = provider.ConsumeIntegralInRange<size_t>(0, LOCAL_NAME_MAX - 1);
    auto bytes = provider.ConsumeBytes<unsigned char>(len);
    for (size_t i = 0; i < bytes.size(); i++) {
        name[i] = bytes[i];
    }
    name[bytes.size()] = 0;
    bool ret = SetLocalName(name.data(), static_cast<unsigned char>(bytes.size()));
    bool nullRet = SetLocalName(nullptr, static_cast<unsigned char>(bytes.size()));
    HILOGI("SetLocalName ret: %{public}d null: %{public}d", ret, nullRet);
}

void OpScanMode(FuzzedDataProvider &provider)
{
    int mode = provider.ConsumeIntegralInRange<int>(0, SCAN_MODE_MAX);
    int duration = provider.ConsumeIntegralInRange<int>(0, DURATION_MAX);
    bool ret = SetBtScanMode(mode, duration);
    HILOGI("SetBtScanMode mode: %{public}d ret: %{public}d", mode, ret);
}

void OpPairReply(FuzzedDataProvider &provider)
{
    BdAddr addr = MakeBdAddr(provider);
    int transport = provider.ConsumeIntegralInRange<int>(0, TRANSPORT_MAX);
    bool accept = provider.ConsumeBool();
    bool replyRet = PairRequestReply(&addr, transport, accept);
    bool confirmRet = SetDevicePairingConfirmation(&addr, transport, accept);
    HILOGI("PairRequestReply: %{public}d SetDevicePairingConfirmation: %{public}d", replyRet, confirmRet);
}

void OpFastScan(FuzzedDataProvider &provider)
{
    bool enable = provider.ConsumeBool();
    bool ret = SetFastScan(enable);
    HILOGI("SetFastScan enable: %{public}d ret: %{public}d", enable, ret);
}

void OpVlink(FuzzedDataProvider &provider)
{
    int transport = provider.ConsumeIntegralInRange<int>(0, TRANSPORT_MAX);
    bool ret = IsBtVlinkDeviceConnectOptimScene(transport);
    HILOGI("IsBtVlinkDeviceConnectOptimScene transport: %{public}d ret: %{public}d", transport, ret);
}

}  // namespace

void RunGapOps(FuzzedDataProvider &provider)
{
    int first = provider.ConsumeIntegralInRange<int>(0, OP_COUNT - 1);
    for (int i = 0; i < OPS_PER_INPUT; i++) {
        switch ((first + i) % OP_COUNT) {
            case 0: OpRadioState(); break;
            case 1: OpLocalAddr(provider); break;
            case 2: OpLocalName(provider); break;
            case 3: OpScanMode(provider); break;
            case 4: OpPairReply(provider); break;
            case 5: OpFastScan(provider); break;
            case 6: OpVlink(provider); break;
            default: OpPairReply(provider); break;
        }
    }
}

bool FuzzCAdapterGap(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < MIN_INPUT_LEN) {
        return false;
    }
    FuzzedDataProvider provider(data, size);
    RegisterAllCallbacks();
    RunGapOps(provider);
    UnregisterAllCallbacks();
    return true;
}

}  // namespace CAdapterFuzz
}  // namespace Bluetooth
}  // namespace OHOS

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    OHOS::Bluetooth::CAdapterFuzz::Initialize(false);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    OHOS::Bluetooth::CAdapterFuzz::FuzzCAdapterGap(data, size);
    return 0;
}
