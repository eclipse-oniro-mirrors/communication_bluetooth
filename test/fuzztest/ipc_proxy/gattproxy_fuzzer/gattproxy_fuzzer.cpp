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

#include "gattproxy_fuzzer.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "bluetooth_gatt_characteristic_parcel.h"
#include "bluetooth_gatt_client_callback_stub.h"
#include "bluetooth_gatt_client_proxy.h"
#include "bluetooth_gatt_descriptor_parcel.h"
#include "bluetooth_gatt_device.h"
#include "bluetooth_gatt_server_callback_stub.h"
#include "bluetooth_gatt_server_proxy.h"
#include "bluetooth_gatt_service_parcel.h"
#include "bluetooth_raw_address.h"
#include "bt_uuid.h"
#include "../ipc_proxy_fuzz_utils.h"
#include "../../bt_utils/fuzztest_utils.h"
#include "fuzzer/FuzzedDataProvider.h"

namespace OHOS {
namespace Bluetooth {
namespace {
constexpr uint32_t GATT_CLIENT_CALLBACK_CODES[] = {
    static_cast<uint32_t>(
        BluetoothGattClientCallbackInterfaceCode::BT_GATT_CLIENT_CALLBACK_CONNECT_STATE_CHANGE),
    static_cast<uint32_t>(
        BluetoothGattClientCallbackInterfaceCode::BT_GATT_CLIENT_CALLBACK_CHARACTER_CHANGE),
    static_cast<uint32_t>(
        BluetoothGattClientCallbackInterfaceCode::BT_GATT_CLIENT_CALLBACK_CHARACTER_READ),
    static_cast<uint32_t>(
        BluetoothGattClientCallbackInterfaceCode::BT_GATT_CLIENT_CALLBACK_CHARACTER_WRITE),
    static_cast<uint32_t>(
        BluetoothGattClientCallbackInterfaceCode::BT_GATT_CLIENT_CALLBACK_DESCRIPTOR_READ),
    static_cast<uint32_t>(
        BluetoothGattClientCallbackInterfaceCode::BT_GATT_CLIENT_CALLBACK_DESCRIPTOR_WRITE),
    static_cast<uint32_t>(
        BluetoothGattClientCallbackInterfaceCode::BT_GATT_CLIENT_CALLBACK_MTU_UPDATE),
    static_cast<uint32_t>(
        BluetoothGattClientCallbackInterfaceCode::BT_GATT_CLIENT_CALLBACK_SERVICES_DISCOVER),
    static_cast<uint32_t>(
        BluetoothGattClientCallbackInterfaceCode::BT_GATT_CLIENT_CALLBACK_CONNECTION_PARA_CHANGE),
    static_cast<uint32_t>(
        BluetoothGattClientCallbackInterfaceCode::BT_GATT_CLIENT_CALLBACK_SERVICES_CHANGED),
    static_cast<uint32_t>(
        BluetoothGattClientCallbackInterfaceCode::BT_GATT_CLIENT_CALLBACK_READ_REMOTE_RSSI_VALUE),
    static_cast<uint32_t>(
        BluetoothGattClientCallbackInterfaceCode::BT_GATT_CLIENT_CALLBACK_BLE_PHY_UPDATE),
    static_cast<uint32_t>(
        BluetoothGattClientCallbackInterfaceCode::BT_GATT_CLIENT_CALLBACK_BLE_PHY_READ),
    static_cast<uint32_t>(
        BluetoothGattClientCallbackInterfaceCode::BT_GATT_CLIENT_CALLBACK_CONGESTION_CHANGED),
};
constexpr uint32_t GATT_SERVER_CALLBACK_CODES[] = {
    static_cast<uint32_t>(
        BluetoothGattServerCallbackInterfaceCode::GATT_SERVER_CALLBACK_CHARACTERISTIC_READREQUEST),
    static_cast<uint32_t>(
        BluetoothGattServerCallbackInterfaceCode::GATT_SERVER_CALLBACK_CONNECTIONSTATE_CHANGED),
    static_cast<uint32_t>(
        BluetoothGattServerCallbackInterfaceCode::GATT_SERVER_CALLBACK_ADD_SERVICE),
    static_cast<uint32_t>(
        BluetoothGattServerCallbackInterfaceCode::GATT_SERVER_CALLBACK_CHARACTERISTIC_WRITE_REQUEST),
    static_cast<uint32_t>(
        BluetoothGattServerCallbackInterfaceCode::GATT_SERVER_CALLBACK_DESCRIPTOR_READ_REQUEST),
    static_cast<uint32_t>(
        BluetoothGattServerCallbackInterfaceCode::GATT_SERVER_CALLBACK_DESCRIPTOR_WRITE_REQUEST),
    static_cast<uint32_t>(
        BluetoothGattServerCallbackInterfaceCode::GATT_SERVER_CALLBACK_MTU_CHANGED),
    static_cast<uint32_t>(
        BluetoothGattServerCallbackInterfaceCode::GATT_SERVER_CALLBACK_NOTIFY_CONFIRM),
    static_cast<uint32_t>(
        BluetoothGattServerCallbackInterfaceCode::GATT_SERVER_CALLBACK_CONNECTION_PARAMETER_CHANGED),
    static_cast<uint32_t>(
        BluetoothGattServerCallbackInterfaceCode::GATT_SERVER_CALLBACK_BLE_PHY_UPDATE),
    static_cast<uint32_t>(
        BluetoothGattServerCallbackInterfaceCode::GATT_SERVER_CALLBACK_BLE_PHY_READ),
    static_cast<uint32_t>(
        BluetoothGattServerCallbackInterfaceCode::GATT_SERVER_CALLBACK_CONGESTION_CHANGED),
};

constexpr size_t GATT_VALUE_MAX_LEN = 32;
constexpr uint8_t UUID_WIDTH_COUNT = 3;
constexpr uint8_t UUID_WIDTH_16 = 0;
constexpr uint8_t UUID_WIDTH_32 = 1;

// Empty callback implementations: DriveStubCodes only exercises the stub-side parcel readers.
class GattClientCallbackNoop : public BluetoothGattClientCallbackStub {
public:
    GattClientCallbackNoop() = default;
    ~GattClientCallbackNoop() override = default;

    void OnConnectionStateChanged(int32_t, int32_t, int32_t, const std::string &) override {}
    void OnCharacteristicChanged(const BluetoothGattCharacteristic &) override {}
    void OnCharacteristicRead(int32_t, const BluetoothGattCharacteristic &) override {}
    void OnCharacteristicWrite(
        int32_t, const BluetoothGattCharacteristic &, const BluetoothGattRspContext &) override {}
    void OnDescriptorRead(int32_t, const BluetoothGattDescriptor &) override {}
    void OnDescriptorWrite(int32_t, const BluetoothGattDescriptor &) override {}
    void OnMtuChanged(int32_t, int32_t) override {}
    void OnServicesDiscovered(int32_t) override {}
    void OnConnectionParameterChanged(int32_t, int32_t, int32_t, int32_t) override {}
    void OnServicesChanged() override {}
    void OnReadRemoteRssiValue(const bluetooth::RawAddress &, int, int) override {}
    void OnBlePhyUpdate(int32_t, int32_t, int32_t) override {}
    void OnBlePhyRead(int32_t, int32_t, int32_t) override {}
    void OnCongestionChanged(bool) override {}
};

class GattServerCallbackNoop : public BluetoothGattServerCallbackStub {
public:
    GattServerCallbackNoop() = default;
    ~GattServerCallbackNoop() override = default;

    void OnConnectionStateChanged(
        const BluetoothGattDevice &, int32_t, int32_t, int32_t, const std::string &) override {}
    void OnAddService(int32_t, const BluetoothGattService &) override {}
    void OnCharacteristicReadRequest(const BluetoothGattDevice &, const BluetoothGattCharacteristic &) override {}
    void OnCharacteristicWriteRequest(
        const BluetoothGattDevice &, const BluetoothGattCharacteristic &, bool) override {}
    void OnDescriptorReadRequest(const BluetoothGattDevice &, const BluetoothGattDescriptor &) override {}
    void OnDescriptorWriteRequest(const BluetoothGattDevice &, const BluetoothGattDescriptor &) override {}
    void OnMtuChanged(const BluetoothGattDevice &, int32_t) override {}
    void OnNotifyConfirm(const BluetoothGattDevice &, const BluetoothGattCharacteristic &, int) override {}
    void OnConnectionParameterChanged(
        const BluetoothGattDevice &, int32_t, int32_t, int32_t, int32_t) override {}
    void OnBlePhyUpdate(const BluetoothGattDevice &, int32_t, int32_t, int32_t) override {}
    void OnBlePhyRead(int32_t, int32_t, int32_t) override {}
    void OnCongestionChanged(const BluetoothGattDevice &, bool) override {}
};

struct GattArgs {
    std::string address;
    std::string text;
    std::vector<uint8_t> payload;
    std::vector<uint8_t> payloadSecond;
    BluetoothRawAddress rawAddress;
    BluetoothGattDevice device;
    BluetoothGattService service;
    BluetoothGattCharacteristic characteristic;
    BluetoothGattDescriptor descriptor;
    std::vector<BluetoothGattDevice> devices;
    std::vector<BluetoothGattService> services;
    sptr<IBluetoothGattClientCallback> clientCallback;
    sptr<IBluetoothGattServerCallback> serverCallback;
    int32_t appId = 0;
    int32_t value = 0;
    int32_t phy = 0;
    int32_t outInt = 0;
    uint16_t handle = 0;
    bool flag = false;
    bool flagSecond = false;
    bool flagThird = false;
};

std::vector<uint8_t> ConsumePayload(FuzzedDataProvider &provider)
{
    size_t length = provider.ConsumeIntegralInRange<size_t>(0, GATT_VALUE_MAX_LEN);
    return provider.ConsumeBytes<uint8_t>(length);
}

bluetooth::Uuid PickUuid(FuzzedDataProvider &provider)
{
    uint8_t width = provider.ConsumeIntegral<uint8_t>() % UUID_WIDTH_COUNT;
    if (width == UUID_WIDTH_16) {
        return bluetooth::Uuid::ConvertFrom16Bits(provider.ConsumeIntegral<uint16_t>());
    }
    if (width == UUID_WIDTH_32) {
        return bluetooth::Uuid::ConvertFrom32Bits(provider.ConsumeIntegral<uint32_t>());
    }
    bluetooth::Uuid::UUID128Bit bytes {};
    for (auto &byte : bytes) {
        byte = provider.ConsumeIntegral<uint8_t>();
    }
    return bluetooth::Uuid::ConvertFrom128Bits(bytes);
}

void FillDevice(GattArgs &args, FuzzedDataProvider &provider)
{
    args.device.isEncryption_ = provider.ConsumeBool();
    args.device.role_ = provider.ConsumeIntegral<uint8_t>();
    args.device.transport_ = provider.ConsumeIntegral<uint8_t>();
    args.device.addressType_ = provider.ConsumeIntegral<uint8_t>();
    args.device.connectState_ = provider.ConsumeIntegral<int32_t>();
    args.device.addr_.SetAddress(args.address);
}

void FillDescriptor(GattArgs &args, FuzzedDataProvider &provider)
{
    args.descriptor.handle_ = provider.ConsumeIntegral<uint16_t>();
    args.descriptor.permissions_ = provider.ConsumeIntegral<int32_t>();
    args.descriptor.uuid_ = PickUuid(provider);
    if (args.payload.empty()) {
        return;
    }
    args.descriptor.length_ = args.payload.size();
    args.descriptor.value_ = std::make_unique<uint8_t[]>(args.descriptor.length_);
    std::copy(args.payload.begin(), args.payload.end(), args.descriptor.value_.get());
}

void FillCharacteristic(GattArgs &args, FuzzedDataProvider &provider)
{
    args.characteristic.handle_ = provider.ConsumeIntegral<uint16_t>();
    args.characteristic.endHandle_ = provider.ConsumeIntegral<uint16_t>();
    args.characteristic.valueHandle_ = provider.ConsumeIntegral<uint16_t>();
    args.characteristic.properties_ = provider.ConsumeIntegral<int32_t>();
    args.characteristic.permissions_ = provider.ConsumeIntegral<int32_t>();
    args.characteristic.uuid_ = PickUuid(provider);
    if (!args.payloadSecond.empty()) {
        args.characteristic.SetValue(args.payloadSecond.data(), args.payloadSecond.size());
    }
    args.characteristic.descriptors_.push_back(args.descriptor);
}

void FillService(GattArgs &args, FuzzedDataProvider &provider)
{
    args.service.isPrimary_ = provider.ConsumeBool();
    args.service.handle_ = provider.ConsumeIntegral<uint16_t>();
    args.service.startHandle_ = provider.ConsumeIntegral<uint16_t>();
    args.service.endHandle_ = provider.ConsumeIntegral<uint16_t>();
    args.service.uuid_ = PickUuid(provider);
    args.service.characteristics_.push_back(args.characteristic);
}

void FillGattArgs(GattArgs &args, FuzzedDataProvider &provider)
{
    args.address = Fuzz::ConsumeAddress(provider);
    args.text = Fuzz::ConsumeShortString(provider);
    args.appId = provider.ConsumeIntegral<int32_t>();
    args.value = provider.ConsumeIntegral<int32_t>();
    args.phy = provider.ConsumeIntegral<int32_t>();
    args.handle = provider.ConsumeIntegral<uint16_t>();
    args.flag = provider.ConsumeBool();
    args.flagSecond = provider.ConsumeBool();
    args.flagThird = provider.ConsumeBool();
    args.rawAddress.SetAddress(args.address);
    args.payload = ConsumePayload(provider);
    args.payloadSecond = ConsumePayload(provider);
    FillDevice(args, provider);
    FillDescriptor(args, provider);
    FillCharacteristic(args, provider);
    FillService(args, provider);
    args.clientCallback = new GattClientCallbackNoop();
    args.serverCallback = new GattServerCallbackNoop();
}

void DriveGattCallbacks(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    GattClientCallbackNoop clientCallback;
    GattServerCallbackNoop serverCallback;
    Fuzz::DriveStubCodes(clientCallback, GATT_CLIENT_CALLBACK_CODES,
        sizeof(GATT_CLIENT_CALLBACK_CODES) / sizeof(GATT_CLIENT_CALLBACK_CODES[0]), provider);
    Fuzz::DriveStubCodes(serverCallback, GATT_SERVER_CALLBACK_CODES,
        sizeof(GATT_SERVER_CALLBACK_CODES) / sizeof(GATT_SERVER_CALLBACK_CODES[0]), provider);
}
} // namespace

void DriveGattClientProxyFirst(BluetoothGattClientProxy &proxy, GattArgs &args)
{
    proxy.RegisterApplication(args.clientCallback, args.rawAddress, args.appId);
    proxy.RegisterApplication(args.clientCallback, args.rawAddress, args.appId, args.outInt);
    proxy.DeregisterApplication(args.appId);
    proxy.Connect(args.appId, args.flag);
    proxy.Disconnect(args.appId);
    proxy.DiscoveryServices(args.appId);
    proxy.ReadCharacteristic(args.appId, args.characteristic);
    proxy.ReadCharacteristicByUuid(args.appId, args.text, args.value, args.phy);
    proxy.WriteCharacteristic(args.appId, &args.characteristic, args.flag, args.flagSecond, args.flagThird);
    proxy.SignedWriteCharacteristic(args.appId, &args.characteristic);
}

void DriveGattClientProxySecond(BluetoothGattClientProxy &proxy, GattArgs &args)
{
    proxy.ReadDescriptor(args.appId, args.descriptor);
    proxy.WriteDescriptor(args.appId, &args.descriptor);
    proxy.RequestExchangeMtu(args.appId, args.value);
    proxy.GetAllDevice(args.devices);
    proxy.RequestConnectionPriority(args.appId, args.value);
    proxy.GetServices(args.appId, args.services);
    proxy.RequestFastestConn(args.rawAddress);
    proxy.ReadRemoteRssiValue(args.appId);
    proxy.RequestNotification(args.appId, args.handle, args.flag);
    proxy.GetConnectedState(args.text, args.outInt);
    proxy.SetPhy(args.appId, args.value, args.phy, args.value);
    proxy.ReadPhy(args.appId);
    proxy.RefreshServices(args.appId);
}

void DriveGattServerProxyFirst(BluetoothGattServerProxy &proxy, GattArgs &args)
{
    proxy.AddService(args.appId, &args.service);
    proxy.ClearServices(args.appId);
    proxy.Connect(args.appId, args.device, args.flag);
    proxy.CancelConnection(args.appId, args.device);
    proxy.RegisterApplication(args.serverCallback);
    proxy.DeregisterApplication(args.appId);
    proxy.NotifyClient(args.device, &args.characteristic, args.flag, args.flagSecond);
    proxy.RemoveService(args.appId, args.service);
}

void DriveGattServerProxySecond(BluetoothGattServerProxy &proxy, GattArgs &args)
{
    proxy.RespondCharacteristicRead(args.device, &args.characteristic, args.value);
    proxy.RespondCharacteristicWrite(args.device, args.characteristic, args.value);
    proxy.RespondDescriptorRead(args.device, &args.descriptor, args.value);
    proxy.RespondDescriptorWrite(args.device, args.descriptor, args.value);
    proxy.GetConnectedState(args.text, args.outInt);
    proxy.SetPhy(args.appId, args.text, args.value, args.phy, args.value);
    proxy.ReadPhy(args.appId, args.text);
}

void DriveGattClientProxy(FuzzedDataProvider &provider, GattArgs &args)
{
    uint32_t seed = provider.ConsumeIntegral<uint32_t>();
    sptr<Fuzz::FuzzRemoteObject> remote =
        new Fuzz::FuzzRemoteObject(IBluetoothGattClient::GetDescriptor(), Fuzz::IpcDomain::GATT_CLIENT, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothGattClientProxy proxy(remoteObject);
    DriveGattClientProxyFirst(proxy, args);
    DriveGattClientProxySecond(proxy, args);
}

void DriveGattServerProxy(FuzzedDataProvider &provider, GattArgs &args)
{
    uint32_t seed = provider.ConsumeIntegral<uint32_t>();
    sptr<Fuzz::FuzzRemoteObject> remote =
        new Fuzz::FuzzRemoteObject(IBluetoothGattServer::GetDescriptor(), Fuzz::IpcDomain::GATT_SERVER, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothGattServerProxy proxy(remoteObject);
    DriveGattServerProxyFirst(proxy, args);
    DriveGattServerProxySecond(proxy, args);
}

void FuzzGattProxy(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    GattArgs args;
    FillGattArgs(args, provider);
    DriveGattClientProxy(provider, args);
    DriveGattServerProxy(provider, args);
    DriveGattCallbacks(data, size);
}
} // namespace Bluetooth
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < OHOS::FUZZ_DATA_LEN) {
        return 0;
    }
    OHOS::Bluetooth::FuzzGattProxy(data, size);
    return 0;
}
