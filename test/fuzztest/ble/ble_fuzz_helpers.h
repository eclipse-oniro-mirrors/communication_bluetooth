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

#ifndef TEST_FUZZTEST_BLE_BLE_FUZZ_HELPERS_H
#define TEST_FUZZTEST_BLE_BLE_FUZZ_HELPERS_H

#include <cstddef>
#include <cstdint>
#include <vector>

#include "bluetooth_ble_central_manager_server.h"
#include "bt_def.h"
#include "bt_uuid.h"
#include "i_bluetooth_ble_advertise_callback.h"
#include "i_bluetooth_ble_central_manager_callback.h"
#include "iremote_stub.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {
/**
 * @brief Helpers shared by BleAdvertiserFuzzTest and BleCentralManagerFuzzTest.
 *
 * Every entry point takes the raw fuzz input and builds its own FuzzedDataProvider, so the
 * same input is re-consumed from both ends (integrals from the tail, strings from the head)
 * independently of what the legacy driver code already consumed.
 */
void FuzzBleAdvertiserHelpers(const uint8_t *data, size_t size);
void FuzzBleCentralHelpers(const uint8_t *data, size_t size);

/**
 * @brief Process-lifetime BluetoothBleCentralManagerServer for the fuzz process.
 *
 * Constructing this server registers a SensorhubCollaboration observer in the process-wide
 * SensorhubCollaborationService list; the product destructor deliberately never deregisters it
 * (bluetooth_sensorhub_collaboration.cpp), so a per-input stack instance would leave one dangling
 * entry per input behind. The first call constructs the instance lazily; it is intentionally
 * never deleted to avoid static destruction order problems.
 */
BluetoothBleCentralManagerServer &BleCentralFuzzServer();

class FuzzBleAdvertiseCallbackStub : public IRemoteStub<IBluetoothBleAdvertiseCallback> {
public:
    FuzzBleAdvertiseCallbackStub() = default;
    ~FuzzBleAdvertiseCallbackStub() override = default;

    void OnAutoStopAdvEvent(int32_t) override {}
    void OnStartResultEvent(int32_t, int32_t, int32_t) override {}
    void OnEnableResultEvent(int32_t, int32_t) override {}
    void OnDisableResultEvent(int32_t, int32_t) override {}
    void OnStopResultEvent(int32_t, int32_t) override {}
    void OnSetAdvDataEvent(int32_t, int32_t, bluetooth::SetAdvDataType) override {}
    void OnChangeAdvResultEvent(int32_t, int32_t) override {}
};

class FuzzBleCentralManagerCallbackStub : public IRemoteStub<IBluetoothBleCentralManagerCallback> {
public:
    FuzzBleCentralManagerCallbackStub() = default;
    ~FuzzBleCentralManagerCallbackStub() override = default;

    void OnScanCallback(const BluetoothBleScanResult &, uint8_t) override {}
    void OnBleBatchScanResultsEvent(std::vector<BluetoothBleScanResult> &) override {}
    void OnStartOrStopScanEvent(int, bool) override {}
    void OnNotifyMsgReportFromLpDevice(const bluetooth::Uuid &, int, const std::vector<uint8_t> &) override {}
};
} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS

#endif // TEST_FUZZTEST_BLE_BLE_FUZZ_HELPERS_H
