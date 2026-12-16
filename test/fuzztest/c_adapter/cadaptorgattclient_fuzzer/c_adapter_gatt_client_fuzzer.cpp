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
#define LOG_TAG "bt_fuzz_c_adapter_gattc"
#endif

#include "c_adapter_gatt_client_fuzzer.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

#include "c_adapter_fuzz_utils.h"
#include "bluetooth_log.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "ohos_bt_gatt_client.h"

namespace OHOS {
namespace Bluetooth {
namespace CAdapterFuzz {
namespace {

constexpr int OP_COUNT = 10;
constexpr int OPS_PER_INPUT = 4;
constexpr int INVALID_CLIENT_ID = -1;
constexpr int TRANSPORT_MAX = 2;
constexpr int PRIORITY_MAX = 2;
constexpr int MTU_MAX = 517;
constexpr int VALUE_LEN_MAX = MAX_CHARACTERISTIC_VALUE_LEN;

int RegisterClient(FuzzedDataProvider &provider)
{
    std::string text = MakeUuidString(provider);
    BtUuid appUuid = MakeBtUuid(text);
    int clientId = BleGattcRegister(appUuid);
    HILOGI("BleGattcRegister clientId: %{public}d", clientId);
    return clientId;
}

struct CharacteristicStorage {
    std::string serviceText;
    std::string characteristicText;
    BtGattCharacteristic value {};
};

struct DescriptorStorage {
    CharacteristicStorage characteristic;
    std::string descriptorText;
    BtGattDescriptor value {};
};

void FillCharacteristic(FuzzedDataProvider &provider, CharacteristicStorage &storage)
{
    bool validUuid = provider.ConsumeBool();
    storage.serviceText = validUuid ? MakeUuidString(provider) : MakeInvalidUuidString(provider);
    storage.characteristicText = validUuid ? MakeUuidString(provider) : MakeInvalidUuidString(provider);
    storage.value.serviceUuid = MakeBtUuid(storage.serviceText);
    storage.value.characteristicUuid = MakeBtUuid(storage.characteristicText);
}

void FillDescriptor(FuzzedDataProvider &provider, DescriptorStorage &storage)
{
    FillCharacteristic(provider, storage.characteristic);
    storage.descriptorText = provider.ConsumeBool() ? MakeUuidString(provider) : MakeInvalidUuidString(provider);
    storage.value.characteristic = storage.characteristic.value;
    storage.value.descriptorUuid = MakeBtUuid(storage.descriptorText);
}

void OpConnect(FuzzedDataProvider &provider, int clientId)
{
    BdAddr addr = MakeBdAddr(provider);
    bool isAutoConnect = provider.ConsumeBool();
    int transport = provider.ConsumeIntegralInRange<int>(0, TRANSPORT_MAX);
    // While BLE is on a real page would target a random peer; stay on the validation path.
    int connectClientId = IsBleEnabled() ? INVALID_CLIENT_ID : clientId;
    int ret = BleGattcConnect(connectClientId, &ClientCallbacks(), &addr, isAutoConnect,
        static_cast<BtTransportType>(transport));
    int nullRet = BleGattcConnect(connectClientId, nullptr, &addr, isAutoConnect,
        static_cast<BtTransportType>(transport));
    HILOGI("BleGattcConnect ret: %{public}d null: %{public}d", ret, nullRet);
}

void OpPriorityAndFastest(FuzzedDataProvider &provider, int clientId)
{
    BdAddr addr = MakeBdAddr(provider);
    bool fastest = provider.ConsumeBool();
    int priority = provider.ConsumeIntegralInRange<int>(0, PRIORITY_MAX);
    int fastestRet = BleGattcSetFastestConn(clientId, fastest);
    int priorityRet = BleGattcSetPriority(clientId, &addr, static_cast<BtGattPriority>(priority));
    int invalidRet = BleGattcSetFastestConn(INVALID_CLIENT_ID, fastest);
    HILOGI("gattc fastest: %{public}d priority: %{public}d invalid: %{public}d",
        fastestRet, priorityRet, invalidRet);
}

void OpSearchAndGetService(FuzzedDataProvider &provider, int clientId)
{
    int searchRet = BleGattcSearchServices(clientId);
    std::string text = provider.ConsumeBool() ? MakeUuidString(provider) : MakeInvalidUuidString(provider);
    BtUuid uuid = MakeBtUuid(text);
    bool found = BleGattcGetService(clientId, uuid);
    int invalidRet = BleGattcSearchServices(INVALID_CLIENT_ID);
    HILOGI("gattc search: %{public}d getService: %{public}d invalid: %{public}d", searchRet, found, invalidRet);
}

void OpReadCharacteristic(FuzzedDataProvider &provider, int clientId)
{
    CharacteristicStorage storage;
    FillCharacteristic(provider, storage);
    int ret = BleGattcReadCharacteristic(clientId, storage.value);
    int invalidRet = BleGattcReadCharacteristic(INVALID_CLIENT_ID, storage.value);
    HILOGI("BleGattcReadCharacteristic ret: %{public}d invalid: %{public}d", ret, invalidRet);
}

void OpWriteCharacteristic(FuzzedDataProvider &provider, int clientId)
{
    CharacteristicStorage storage;
    FillCharacteristic(provider, storage);
    std::array<char, VALUE_LEN_MAX> value {};
    size_t len = provider.ConsumeIntegralInRange<size_t>(0, VALUE_LEN_MAX);
    auto bytes = provider.ConsumeBytes<char>(len);
    for (size_t i = 0; i < bytes.size(); i++) {
        value[i] = bytes[i];
    }
    int writeType = provider.ConsumeIntegralInRange<int>(OHOS_GATT_WRITE_NO_RSP, OHOS_GATT_WRITE_SIGNED);
    int ret = BleGattcWriteCharacteristic(clientId, storage.value,
        static_cast<BtGattWriteType>(writeType), static_cast<int>(bytes.size()), value.data());
    HILOGI("BleGattcWriteCharacteristic ret: %{public}d len: %{public}zu", ret, bytes.size());
}

void OpDescriptor(FuzzedDataProvider &provider, int clientId)
{
    DescriptorStorage storage;
    FillDescriptor(provider, storage);
    int readRet = BleGattcReadDescriptor(clientId, storage.value);
    std::array<char, VALUE_LEN_MAX> value {};
    size_t len = provider.ConsumeIntegralInRange<size_t>(0, VALUE_LEN_MAX);
    auto bytes = provider.ConsumeBytes<char>(len);
    for (size_t i = 0; i < bytes.size(); i++) {
        value[i] = bytes[i];
    }
    int writeRet = BleGattcWriteDescriptor(clientId, storage.value,
        static_cast<int>(bytes.size()), value.data());
    int invalidRet = BleGattcReadDescriptor(INVALID_CLIENT_ID, storage.value);
    HILOGI("gattc descriptor read: %{public}d write: %{public}d invalid: %{public}d",
        readRet, writeRet, invalidRet);
}

void OpMtuAndNotify(FuzzedDataProvider &provider, int clientId)
{
    CharacteristicStorage storage;
    FillCharacteristic(provider, storage);
    int mtu = provider.ConsumeIntegralInRange<int>(0, MTU_MAX);
    bool enable = provider.ConsumeBool();
    int mtuRet = BleGattcConfigureMtuSize(clientId, mtu);
    int notifyRet = BleGattcRegisterNotification(clientId, storage.value, enable);
    int invalidRet = BleGattcConfigureMtuSize(INVALID_CLIENT_ID, mtu);
    HILOGI("gattc mtu: %{public}d notify: %{public}d invalid: %{public}d", mtuRet, notifyRet, invalidRet);
}

void CleanupClient(int clientId)
{
    if (clientId < 0) {
        return;
    }
    int disconnectRet = BleGattcDisconnect(clientId);
    int unregisterRet = BleGattcUnRegister(clientId);
    HILOGI("gattc cleanup disconnect: %{public}d unregister: %{public}d", disconnectRet, unregisterRet);
}

}  // namespace

void RunClientOps(FuzzedDataProvider &provider)
{
    int clientId = RegisterClient(provider);
    using OpHandler = std::function<void(FuzzedDataProvider &)>;
    const std::array<OpHandler, OP_COUNT> ops = {
        [clientId](FuzzedDataProvider &p) { OpConnect(p, clientId); },
        [clientId](FuzzedDataProvider &p) { OpPriorityAndFastest(p, clientId); },
        [clientId](FuzzedDataProvider &p) { OpSearchAndGetService(p, clientId); },
        [clientId](FuzzedDataProvider &p) { OpReadCharacteristic(p, clientId); },
        [clientId](FuzzedDataProvider &p) { OpWriteCharacteristic(p, clientId); },
        [clientId](FuzzedDataProvider &p) { OpDescriptor(p, clientId); },
        [clientId](FuzzedDataProvider &p) { OpMtuAndNotify(p, clientId); },
        [](FuzzedDataProvider &p) { OpSearchAndGetService(p, INVALID_CLIENT_ID); },
        [](FuzzedDataProvider &p) { OpDescriptor(p, INVALID_CLIENT_ID); },
        [](FuzzedDataProvider &p) { OpMtuAndNotify(p, INVALID_CLIENT_ID); },
    };
    int first = provider.ConsumeIntegralInRange<int>(0, OP_COUNT - 1);
    for (int i = 0; i < OPS_PER_INPUT; i++) {
        ops[(first + i) % OP_COUNT](provider);
    }
    CleanupClient(clientId);
}

bool FuzzCAdapterGattClient(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < MIN_INPUT_LEN) {
        return false;
    }
    FuzzedDataProvider provider(data, size);
    RegisterAllCallbacks();
    RunClientOps(provider);
    UnregisterAllCallbacks();
    return true;
}

}  // namespace CAdapterFuzz
}  // namespace Bluetooth
}  // namespace OHOS

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    OHOS::Bluetooth::CAdapterFuzz::Initialize(true);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    OHOS::Bluetooth::CAdapterFuzz::FuzzCAdapterGattClient(data, size);
    return 0;
}
