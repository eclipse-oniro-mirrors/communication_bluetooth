/**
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
#include <functional>

#include "c_adapter_fuzz_utils.h"
#include "bluetooth_log.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "ohos_bt_gap.h"

namespace OHOS {
namespace Bluetooth {
namespace CAdapterFuzz {
namespace {

constexpr int OP_COUNT = 7;
constexpr int OPS_PER_INPUT = 3;
constexpr int TRANSPORT_MAX = 3;
constexpr int SCAN_MODE_MAX = 5;
constexpr int DURATION_MAX = 0xFFFF;
constexpr int LOCAL_NAME_MAX = OHOS_BD_NAME_LEN;
constexpr int LOCAL_MAC_LEN = 6;
constexpr int LOCAL_MAC_SHORT_LEN = 4;

// The radio switches are real device state. Run the pair once, in disable-then-enable
// order, so the adapter is left ON for the rest of the round and the enable paths get real
// coverage instead of only the "already disabled" early return.
bool g_radioSwitched = false;

void BootRadioSwitches()
{
    if (g_radioSwitched) {
        return;
    }
    g_radioSwitched = true;
    bool bleOff = DisableBle();
    bool btOff = DisableBt();
    bool bleOn = EnableBle();
    bool btOn = EnableBt();
    HILOGI("DisableBle: %{public}d DisableBt: %{public}d EnableBle: %{public}d EnableBt: %{public}d",
        bleOff, btOff, bleOn, btOn);
}

void OpRadioState(void)
{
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
    using OpHandler = std::function<void(FuzzedDataProvider &)>;
    const std::array<OpHandler, OP_COUNT> ops = {
        [](FuzzedDataProvider &) { OpRadioState(); },
        [](FuzzedDataProvider &p) { OpLocalAddr(p); },
        [](FuzzedDataProvider &p) { OpLocalName(p); },
        [](FuzzedDataProvider &p) { OpScanMode(p); },
        [](FuzzedDataProvider &p) { OpPairReply(p); },
        [](FuzzedDataProvider &p) { OpFastScan(p); },
        [](FuzzedDataProvider &p) { OpVlink(p); },
    };
    int first = provider.ConsumeIntegralInRange<int>(0, OP_COUNT - 1);
    for (int i = 0; i < OPS_PER_INPUT; i++) {
        ops[(first + i) % OP_COUNT](provider);
    }
}

bool FuzzCAdapterGap(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < MIN_INPUT_LEN) {
        return false;
    }
    FuzzedDataProvider provider(data, size);
    BootRadioSwitches();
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
