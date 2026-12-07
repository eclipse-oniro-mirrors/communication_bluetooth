/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. All rights reserved.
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

#ifndef TEST_FUZZTEST_HOST_HOST_FUZZ_HELPERS_H
#define TEST_FUZZTEST_HOST_HOST_FUZZ_HELPERS_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "i_bluetooth_ble_peripheral_observer.h"
#include "i_bluetooth_host_observer.h"
#include "i_bluetooth_oob_observer.h"
#include "i_bluetooth_remote_device_observer.h"
#include "i_bluetooth_resource_manager_observer.h"
#include "iremote_stub.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {
/**
 * @brief Parameter matrix and stub observers for BluetoothHostStub.
 *
 * Every entry point takes the raw fuzz input and builds its own FuzzedDataProvider, so the same input is
 * re-consumed from both ends (integrals from the tail, strings from the head) independently of what the
 * legacy driver code already consumed.
 */
void FuzzHostHelpers(const uint8_t *data, size_t size);

/**
 * @brief One pass over every BluetoothHostInterfaceCode with a payload shaped like its stub Inner.
 *
 * BT_ENABLE_BLE and BT_ENABLE_BLUETOOTH_TO_RESTRICT_MODE are skipped: with no adapter they wait for
 * AdapterManager initialization and then try to unload the Bluetooth system ability. SATELLITE_CONTROL is
 * skipped because its BLUETOOTH_SWITCH mode writes /data preferences and its antenna mode calls the HAL.
 */
void FuzzHostFullMatrix(const uint8_t *data, size_t size);

// Empty IRemoteStub implementations: the server only stores them and never calls back in the fuzz process.
class FuzzHostObserverStub : public IRemoteStub<IBluetoothHostObserver> {
public:
    FuzzHostObserverStub() = default;
    ~FuzzHostObserverStub() override = default;

    void OnStateChanged(int32_t, int32_t) override {}
    void OnDiscoveryStateChanged(int32_t) override {}
    void OnDiscoveryResult(const BluetoothRawAddress &, int, const std::string, int, int) override {}
    void OnPairRequested(const int32_t, const BluetoothRawAddress &) override {}
    void OnPairConfirmed(const int32_t, const BluetoothRawAddress &, int, int) override {}
    void OnScanModeChanged(int32_t) override {}
    void OnDeviceNameChanged(const std::string &) override {}
    void OnDeviceAddrChanged(const std::string &) override {}
    void OnBluetoothStateChanged(int32_t) override {}
    void OnBluetoothSwitchAction(int32_t, const std::string &) override {}
    void OnRefusePolicyChanged(const int32_t, const int64_t) override {}
};

class FuzzOobObserverStub : public IRemoteStub<IBluetoothOobObserver> {
public:
    FuzzOobObserverStub() = default;
    ~FuzzOobObserverStub() override = default;

    void OnGenerateLocalOobData(int32_t, const BluetoothOobData &) override {}
};

class FuzzRemoteDeviceObserverStub : public IRemoteStub<IBluetoothRemoteDeviceObserver> {
public:
    FuzzRemoteDeviceObserverStub() = default;
    ~FuzzRemoteDeviceObserverStub() override = default;

    void OnAclStateChanged(const BluetoothRawAddress &, int32_t, uint32_t) override {}
    void OnPairStatusChanged(const int32_t, const BluetoothRawAddress &, int32_t, int32_t, const std::string &) override
    {}
    void OnRemoteUuidChanged(const BluetoothRawAddress &, const std::vector<bluetooth::Uuid>) override {}
    void OnRemoteNameChanged(const BluetoothRawAddress &, const std::string) override {}
    void OnRemoteAliasChanged(const BluetoothRawAddress &, const std::string) override {}
    void OnRemoteCodChanged(const BluetoothRawAddress &, int32_t) override {}
    void OnRemoteBatteryChanged(const BluetoothRawAddress &, const BluetoothBatteryInfo &) override {}
    void OnRemoteDeviceCommonInfoReport(const BluetoothRawAddress &, const std::vector<uint8_t> &) override {}
};

class FuzzBlePeripheralObserverStub : public IRemoteStub<IBluetoothBlePeripheralObserver> {
public:
    FuzzBlePeripheralObserverStub() = default;
    ~FuzzBlePeripheralObserverStub() override = default;

    void OnReadRemoteRssiEvent(const BluetoothRawAddress &, int, int) override {}
    void OnPairStatusChanged(const int32_t, const BluetoothRawAddress &, int, int, const std::string &) override {}
    void OnAclStateChanged(const BluetoothRawAddress &, int, unsigned int) override {}
};

class FuzzResourceManagerObserverStub : public IRemoteStub<IBluetoothResourceManagerObserver> {
public:
    FuzzResourceManagerObserverStub() = default;
    ~FuzzResourceManagerObserverStub() override = default;

    void OnSensingStateChanged(uint8_t, const BluetoothSensingInfo &) override {}
    void OnBluetoothResourceDecision(uint8_t, const BluetoothSensingInfo &, uint32_t &) override {}
};
} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS

#endif // TEST_FUZZTEST_HOST_HOST_FUZZ_HELPERS_H
