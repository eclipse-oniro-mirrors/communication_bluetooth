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

#ifndef TEST_FUZZTEST_GATT_GATT_FUZZ_HELPERS_H
#define TEST_FUZZTEST_GATT_GATT_FUZZ_HELPERS_H

#include <cstddef>
#include <cstdint>
#include <string>

#include "i_bluetooth_gatt_client_callback.h"
#include "i_bluetooth_gatt_server_callback.h"
#include "iremote_stub.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {
/**
 * @brief Rich GATT parcelables, parameter matrix and stub callbacks for the GATT client/server stubs.
 *
 * Every entry point takes the raw fuzz input and builds its own FuzzedDataProvider, so the same input is
 * re-consumed from both ends (integrals from the tail, strings from the head) independently of what the
 * legacy driver code already consumed.
 */
void FuzzGattClientHelpers(const uint8_t *data, size_t size);
void FuzzGattServerHelpers(const uint8_t *data, size_t size);

// Empty IRemoteStub implementations: the server only stores them and never calls back in the fuzz process.
class FuzzGattClientCallbackStub : public IRemoteStub<IBluetoothGattClientCallback> {
public:
    FuzzGattClientCallbackStub() = default;
    ~FuzzGattClientCallbackStub() override = default;

    void OnConnectionStateChanged(int32_t, int32_t, int32_t, const std::string &) override {}
    void OnCharacteristicChanged(const BluetoothGattCharacteristic &) override {}
    void OnCharacteristicRead(int32_t, const BluetoothGattCharacteristic &) override {}
    void OnCharacteristicWrite(int32_t, const BluetoothGattCharacteristic &, const BluetoothGattRspContext &) override
    {}
    void OnDescriptorRead(int32_t, const BluetoothGattDescriptor &) override {}
    void OnDescriptorWrite(int32_t, const BluetoothGattDescriptor &) override {}
    void OnMtuChanged(int32_t, int32_t) override {}
    void OnServicesDiscovered(int32_t) override {}
    void OnConnectionParameterChanged(int32_t, int32_t, int32_t, int32_t) override {}
    void OnServicesChanged() override {}
    void OnReadRemoteRssiValue(const bluetooth::RawAddress &, int, int) override {}
    void OnBlePhyUpdate(int32_t, int32_t, int32_t) override {}
    void OnBlePhyRead(int32_t, int32_t, int32_t) override {}
};

class FuzzGattServerCallbackStub : public IRemoteStub<IBluetoothGattServerCallback> {
public:
    FuzzGattServerCallbackStub() = default;
    ~FuzzGattServerCallbackStub() override = default;

    void OnConnectionStateChanged(const BluetoothGattDevice &, int32_t, int32_t, int32_t, const std::string &) override
    {}
    void OnAddService(int32_t, const BluetoothGattService &) override {}
    void OnCharacteristicReadRequest(const BluetoothGattDevice &, const BluetoothGattCharacteristic &) override {}
    void OnCharacteristicWriteRequest(
        const BluetoothGattDevice &, const BluetoothGattCharacteristic &, bool) override
    {}
    void OnDescriptorReadRequest(const BluetoothGattDevice &, const BluetoothGattDescriptor &) override {}
    void OnDescriptorWriteRequest(const BluetoothGattDevice &, const BluetoothGattDescriptor &) override {}
    void OnMtuChanged(const BluetoothGattDevice &, int32_t) override {}
    void OnNotifyConfirm(const BluetoothGattDevice &, const BluetoothGattCharacteristic &, int) override {}
    void OnConnectionParameterChanged(
        const BluetoothGattDevice &, int32_t, int32_t, int32_t, int32_t) override
    {}
    void OnBlePhyUpdate(const BluetoothGattDevice &, int32_t, int32_t, int32_t) override {}
    void OnBlePhyRead(int32_t, int32_t, int32_t) override {}
};
} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS

#endif // TEST_FUZZTEST_GATT_GATT_FUZZ_HELPERS_H
