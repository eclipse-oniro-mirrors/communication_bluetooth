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

#include "inner_gatt_fuzzer.h"

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "bluetooth_gatt_characteristic.h"
#include "bluetooth_gatt_client.h"
#include "bluetooth_gatt_descriptor.h"
#include "bluetooth_gatt_manager.h"
#include "bluetooth_gatt_server.h"
#include "bluetooth_gatt_service.h"
#include "bluetooth_host.h"
#include "bluetooth_log.h"
#include "bluetooth_remote_device.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "inner_api_fuzz_utils.h"

namespace OHOS {
namespace Bluetooth {
namespace {
using Fuzz::ConsumeAddress;
using Fuzz::ConsumeBytes;
using Fuzz::ConsumeUuidString;
using Fuzz::UseResult;


constexpr int32_t TRANSPORT_MAX = 3;
constexpr int32_t HANDLE_MAX = 0xFFFF;
constexpr int32_t PERMISSION_MAX = 0xFF;
constexpr int32_t PROPERTY_MAX = 0xFF;
constexpr int32_t WRITE_TYPE_MAX = 2;
constexpr int32_t MTU_MAX = 0x1000;
constexpr int32_t PHY_MAX = 8;
constexpr int32_t STATE_MAX = 8;
constexpr int32_t GATT_STATE_NUM = 4;

UUID MakeUuid(FuzzedDataProvider &provider)
{
    return UUID::FromString(ConsumeUuidString(provider));
}

BluetoothRemoteDevice MakeDevice(FuzzedDataProvider &provider)
{
    return BluetoothRemoteDevice(ConsumeAddress(provider),
        provider.ConsumeIntegralInRange<int32_t>(0, TRANSPORT_MAX));
}

void FillCharacteristic(GattCharacteristic &characteristic, FuzzedDataProvider &provider)
{
    std::vector<uint8_t> value = ConsumeBytes(provider);
    characteristic.SetValue(value.data(), value.size());
    UseResult(characteristic.SetWriteType(provider.ConsumeIntegralInRange<int32_t>(0, WRITE_TYPE_MAX)));
}

void BuildServiceTree(FuzzedDataProvider &provider, GattService &service)
{
    UUID charUuid = MakeUuid(provider);
    GattCharacteristic characteristic(charUuid,
        provider.ConsumeIntegralInRange<int32_t>(0, HANDLE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, PERMISSION_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, PROPERTY_MAX));
    FillCharacteristic(characteristic, provider);
    GattDescriptor descriptor(MakeUuid(provider),
        provider.ConsumeIntegralInRange<int32_t>(0, HANDLE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, PERMISSION_MAX));
    std::vector<uint8_t> value = ConsumeBytes(provider);
    descriptor.SetValue(value.data(), value.size());
    characteristic.AddDescriptor(descriptor);
    service.AddCharacteristic(characteristic);
}

void ExerciseDataClasses(FuzzedDataProvider &provider)
{
    UUID serviceUuid = MakeUuid(provider);
    GattService service(serviceUuid,
        provider.ConsumeIntegralInRange<int32_t>(0, HANDLE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, HANDLE_MAX),
        GattServiceType::PRIMARY);
    BuildServiceTree(provider, service);
    GattService included(MakeUuid(provider), GattServiceType::SECONDARY);
    service.AddService(included);
    UseResult(static_cast<int64_t>(service.GetCharacteristics().size()));
    UseResult(static_cast<int64_t>(service.GetIncludedServices().size()));
    UseResult(service.GetHandle());
    UseResult(service.IsPrimary());
    UseResult(static_cast<int64_t>(service.GetCharacteristic(serviceUuid) != nullptr));
    GattCharacteristic *characteristic = service.GetCharacteristic(
        static_cast<uint16_t>(provider.ConsumeIntegralInRange<int32_t>(0, HANDLE_MAX)));
    if (characteristic == nullptr) {
        return;
    }
    size_t size = 0;
    UseResult(static_cast<int64_t>(characteristic->GetValue(&size) != nullptr));
    UseResult(characteristic->GetPermissions());
    UseResult(characteristic->GetProperties());
    UseResult(characteristic->GetWriteType());
    UseResult(characteristic->GetUuid().CompareTo(serviceUuid));
    UseResult(static_cast<int64_t>(characteristic->GetDescriptors().size()));
    GattDescriptor *descriptor = characteristic->GetDescriptor(serviceUuid);
    if (descriptor == nullptr) {
        return;
    }
    UseResult(descriptor->GetHandle());
    UseResult(descriptor->GetPermissions());
    UseResult(static_cast<int64_t>(descriptor->GetValue(&size) != nullptr));
    UseResult(static_cast<int64_t>(descriptor->GetCharacteristic() != nullptr));
}

void ConnectWithFakeCallback(std::shared_ptr<GattClient> &client, FuzzedDataProvider &provider)
{
    UseResult(client->Init());
    std::weak_ptr<GattClientCallback> callback;
    UseResult(client->Connect(callback, provider.ConsumeBool(),
        provider.ConsumeIntegralInRange<int32_t>(0, TRANSPORT_MAX)));
    // 通过已注册的 callback stub 把 connectionState_ 置为 CONNECTED，否则深路径全部被门禁挡住。
    Fuzz::TriggerGattClientConnected();
}

void OpClientConnect(FuzzedDataProvider &provider)
{
    auto client = std::make_shared<GattClient>(MakeDevice(provider));
    ConnectWithFakeCallback(client, provider);
    UseResult(client->RequestConnectionPriority(provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX)));
    UseResult(client->RequestFastestConn());
    UseResult(client->DiscoverServices());
    Fuzz::TriggerGattClientServicesDiscovered();
    UseResult(client->RefreshServices());
    int state = 0;
    UseResult(client->GetConnectedState(state));
}

void OpClientRead(FuzzedDataProvider &provider)
{
    auto client = std::make_shared<GattClient>(MakeDevice(provider));
    ConnectWithFakeCallback(client, provider);
    GattService service(MakeUuid(provider), GattServiceType::PRIMARY);
    BuildServiceTree(provider, service);
    GattCharacteristic characteristic(MakeUuid(provider),
        provider.ConsumeIntegralInRange<int32_t>(0, HANDLE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, PERMISSION_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, PROPERTY_MAX));
    FillCharacteristic(characteristic, provider);
    UseResult(client->GetService(characteristic.GetUuid()).has_value());
    UseResult(static_cast<int64_t>(client->GetService().size()));
    UseResult(client->ReadCharacteristic(characteristic));
    UseResult(client->ReadCharacteristicByUuid(characteristic.GetUuid().ToString()));
    GattDescriptor descriptor(MakeUuid(provider),
        provider.ConsumeIntegralInRange<int32_t>(0, HANDLE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, PERMISSION_MAX));
    UseResult(client->ReadDescriptor(descriptor));
    UseResult(client->ReadRemoteRssiValue());
}

void OpClientWrite(FuzzedDataProvider &provider)
{
    auto client = std::make_shared<GattClient>(MakeDevice(provider));
    ConnectWithFakeCallback(client, provider);
    GattCharacteristic characteristic(MakeUuid(provider),
        provider.ConsumeIntegralInRange<int32_t>(0, HANDLE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, PERMISSION_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, PROPERTY_MAX));
    FillCharacteristic(characteristic, provider);
    UseResult(client->SetNotifyCharacteristic(characteristic, provider.ConsumeBool()));
    UseResult(client->SetNotifyCharacteristicV2(characteristic, provider.ConsumeBool()));
    UseResult(client->SetIndicateCharacteristic(characteristic, provider.ConsumeBool()));
    std::vector<uint8_t> value = ConsumeBytes(provider);
    UseResult(client->WriteCharacteristic(characteristic, value, provider.ConsumeBool(),
        provider.ConsumeBool()));
    GattDescriptor descriptor(MakeUuid(provider),
        provider.ConsumeIntegralInRange<int32_t>(0, HANDLE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, PERMISSION_MAX));
    UseResult(client->WriteDescriptor(descriptor));
}

void OpClientState(FuzzedDataProvider &provider)
{
    auto client = std::make_shared<GattClient>(MakeDevice(provider));
    ConnectWithFakeCallback(client, provider);
    int state = 0;
    UseResult(client->GetConnectedState(state));
    UseResult(client->RequestBleMtuSize(provider.ConsumeIntegralInRange<int32_t>(0, MTU_MAX)));
    UseResult(client->SetPhy(provider.ConsumeIntegralInRange<int32_t>(0, PHY_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, PHY_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, PHY_MAX)));
    UseResult(client->ReadPhy());
    UseResult(client->Disconnect());
    UseResult(client->Close());
}

void OpServerService(FuzzedDataProvider &provider)
{
    std::shared_ptr<GattServer> server = GattServer::CreateInstance(nullptr);
    if (server == nullptr) {
        return;
    }
    GattService service(MakeUuid(provider), GattServiceType::PRIMARY);
    BuildServiceTree(provider, service);
    UseResult(server->AddService(service));
    UseResult(static_cast<int64_t>(server->GetServices().size()));
    std::list<GattService> services;
    UseResult(server->GetServices(services));
    UseResult(server->GetService(service.GetUuid(), true).has_value());
    GattService outService(MakeUuid(provider), GattServiceType::SECONDARY);
    UseResult(server->GetService(service.GetUuid(), true, outService));
    UseResult(server->RemoveGattService(service));
    UseResult(server->ClearServices());
}

void OpServerNotify(FuzzedDataProvider &provider)
{
    std::shared_ptr<GattServer> server = GattServer::CreateInstance(nullptr);
    if (server == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    GattCharacteristic characteristic(MakeUuid(provider),
        provider.ConsumeIntegralInRange<int32_t>(0, HANDLE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, PERMISSION_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, PROPERTY_MAX));
    FillCharacteristic(characteristic, provider);
    UseResult(server->NotifyCharacteristicChanged(device, characteristic, provider.ConsumeBool(),
        provider.ConsumeBool()));
    UseResult(server->SendResponse(device, provider.ConsumeIntegralInRange<int32_t>(0, HANDLE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, HANDLE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, HANDLE_MAX), nullptr, 0));
}

void OpServerConnect(FuzzedDataProvider &provider)
{
    std::shared_ptr<GattServer> server = GattServer::CreateInstance(nullptr);
    if (server == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    UseResult(server->Connect(device, provider.ConsumeBool()));
    UseResult(server->CancelConnection(device));
    std::string deviceId = device.GetDeviceAddr();
    int state = 0;
    UseResult(server->GetConnectedState(deviceId, state));
    UseResult(server->SetPhy(deviceId, provider.ConsumeIntegralInRange<int32_t>(0, PHY_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, PHY_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, PHY_MAX)));
    UseResult(server->ReadPhy(deviceId));
    UseResult(server->Close());
}

void OpManager(FuzzedDataProvider &provider)
{
    GattManager manager;
    std::array<int, GATT_STATE_NUM> states = {
        provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX),
    };
    UseResult(static_cast<int64_t>(manager.GetDevicesByStates(states).size()));
    UseResult(static_cast<int64_t>(manager.GetConnectedDevices().size()));
}

void RunDataOp(FuzzedDataProvider &provider)
{
    ExerciseDataClasses(provider);
    UUID uuid = MakeUuid(provider);
    UseResult(uuid.ToString().size());
    UseResult(uuid.CompareTo(MakeUuid(provider)));
    UseResult(uuid.GetLeastSignificantBits());
    UseResult(uuid.GetMostSignificantBits());
    UseResult(static_cast<int64_t>(uuid.ConvertTo128Bits().size()));
    UseResult(UUID::ConvertFrom128Bits(uuid.ConvertTo128Bits()).ToString().size());
}

using OpFunc = void (*)(FuzzedDataProvider &);

constexpr OpFunc OPS[] = {
    OpClientConnect, OpClientRead, OpClientWrite, OpClientState, OpServerService, OpServerNotify,
    OpServerConnect, OpManager, RunDataOp,
};
constexpr uint32_t OP_TOTAL = sizeof(OPS) / sizeof(OPS[0]);
} // namespace

bool InnerGattFuzzTest(const uint8_t *data, size_t size)
{
    if (data == nullptr || size == 0) {
        return false;
    }
    Fuzz::SeedFakeRemotes();
    FuzzedDataProvider provider(data, size);
    Fuzz::SetFakeBtState(Fuzz::FUZZ_BT_STATE_ON);
    uint32_t op = provider.ConsumeIntegralInRange<uint32_t>(0, OP_TOTAL - 1);
    OPS[op](provider);
    Fuzz::ResetFakeRemotes();
    return true;
}
} // namespace Bluetooth
} // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr || size == 0) {
        return 0;
    }
    OHOS::Bluetooth::InnerGattFuzzTest(data, size);
    return 0;
}
