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

#include "gatt_fuzz_helpers.h"

#include <string>
#include <vector>

#include "bluetooth_errorcode.h"
#include "bluetooth_gatt_characteristic_parcel.h"
#include "bluetooth_gatt_client_server.h"
#include "bluetooth_gatt_client_stub.h"
#include "bluetooth_gatt_descriptor_parcel.h"
#include "bluetooth_gatt_device.h"
#include "bluetooth_gatt_server_server.h"
#include "bluetooth_gatt_server_stub.h"
#include "bluetooth_gatt_service_parcel.h"
#include "bluetooth_log.h"
#include "bluetooth_raw_address.h"
#include "bt_uuid.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "gatt_data.h"
#include "interface_adapter_manager.h"
#include "message_parcel.h"
#include "message_option.h"
#include "raw_address.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {

using bluetooth::Uuid;

namespace {
constexpr uint8_t GATT_CLIENT_OP_COUNT = 22;
constexpr uint8_t GATT_SERVER_OP_COUNT = 15;
constexpr uint8_t GATT_OPS_PER_INPUT = 3;
// Well below the parcel readers' own limits (characteristic value 0x400, descriptor value 0x100).
constexpr size_t MAX_CHARACTERISTIC_VALUE_LEN = 256;
constexpr size_t MAX_DESCRIPTOR_VALUE_LEN = 128;
constexpr size_t MAX_DESCRIPTORS = 4;
constexpr size_t MAX_CHARACTERISTICS = 4;
constexpr int MAX_INCLUDE_DEPTH = 2;
// First reply value: UNCHECKED depends on the fuzz process environment, NO_REPLY means the stub writes nothing.
constexpr int32_t UNCHECKED = -1;
constexpr int32_t NO_REPLY = -2;
// Set by FillGattClientOpThird for BY_UUID variants the stub rejects without writing a reply.
bool g_gattClientSkipReplyCheck = false;

// Fixed, non-zero addresses (bluetooth::IsValidAddr rejects the all-zero address).
const std::string GATT_ADDRESS_POOL[] = {
    "00:11:22:33:44:01", "00:11:22:33:44:02", "00:11:22:33:44:03", "00:11:22:33:44:04",
    "00:11:22:33:44:05", "00:11:22:33:44:06", "00:11:22:33:44:07", "00:11:22:33:44:08",
    "00:11:22:33:44:09", "00:11:22:33:44:0A", "00:11:22:33:44:0B", "00:11:22:33:44:0C",
    "00:11:22:33:44:0D", "00:11:22:33:44:0E", "00:11:22:33:44:0F", "00:11:22:33:44:10",
};
constexpr size_t GATT_ADDRESS_POOL_SIZE = sizeof(GATT_ADDRESS_POOL) / sizeof(GATT_ADDRESS_POOL[0]);
const char HEX_DIGITS[] = "0123456789abcdef";
constexpr size_t HEX_DIGIT_COUNT = sizeof(HEX_DIGITS) - 1;
constexpr int GATT_SET_PHY_PARAM_COUNT = 4;
constexpr int GATT_SERVER_SET_PHY_PARAM_COUNT = 3;
// Canonical 8-4-4-4-12 textual UUID form.
constexpr size_t UUID_STRING_LEN = 36;
constexpr size_t UUID_HYPHEN_POS_1 = 8;
constexpr size_t UUID_HYPHEN_POS_2 = 13;
constexpr size_t UUID_HYPHEN_POS_3 = 18;
constexpr size_t UUID_HYPHEN_POS_4 = 23;
constexpr uint8_t UUID_WIDTH_COUNT = 3;
constexpr uint8_t MAX_INCLUDE_SERVICES = 3;
constexpr uint16_t GATT_HANDLE_MAX = 0xFFFF;
constexpr uint16_t GATT_HANDLE_SECOND = 2;
constexpr uint16_t GATT_HANDLE_RANGE = 0xFFFE;

// First reply value expected while no adapter is enabled in the fuzz process.
const int32_t GATT_CLIENT_OP_EXPECTED[GATT_CLIENT_OP_COUNT] = {
    BT_ERR_OBJECT_NULL,    // REGISTER_APP: profile service pointer is null
    BT_ERR_INVALID_STATE,  // CONNECT
    BT_ERR_INVALID_STATE,  // READ_CHARACTERISTIC
    BT_ERR_INVALID_STATE,  // WRITE_CHARACTERISTIC
    BT_ERR_INVALID_STATE,  // SIGNED_WRITE_CHARACTERISTIC
    BT_ERR_INVALID_STATE,  // READ_DESCRIPTOR
    BT_ERR_INVALID_STATE,  // WRITE_DESCRIPTOR
    BT_ERR_INVALID_STATE,  // REQUEST_EXCHANGE_MTU
    BT_ERR_INVALID_STATE,  // REQUEST_CONNECTION_PRIORITY
    UNCHECKED,             // REQUEST_NOTIFICATION: state gate only when enable is true
    BT_ERR_INVALID_STATE,  // SET_PHY
    BT_ERR_INVALID_STATE,  // READ_PHY
    BT_ERR_INVALID_STATE,  // READ_CHARACTERISTIC_BY_UUID (valid variant; invalid variants skip the reply check)
    BT_ERR_INVALID_STATE,  // REQUEST_FASTEST_CONNECTION
    BT_ERR_INVALID_STATE,  // GET_CONNECTED_STATE
    UNCHECKED,             // DEREGISTER_APP
    UNCHECKED,             // DISCONNECT
    UNCHECKED,             // DISCOVERY_SERVICES
    UNCHECKED,             // GET_ALL_DEVICE
    UNCHECKED,             // GET_SERVICES
    UNCHECKED,             // READ_REMOTE_RSSI_VALUE
    UNCHECKED,             // REFRESH_SERVICES
};
const int32_t GATT_SERVER_OP_EXPECTED[GATT_SERVER_OP_COUNT] = {
    BT_ERR_INVALID_STATE,  // ADD_SERVICE
    UNCHECKED,             // REGISTER: profile service pointer is null
    NO_REPLY,              // CONNECT: the stub returns the result directly
    NO_REPLY,              // CANCEL_CONNECTION: the stub returns the result directly
    BT_ERR_INVALID_STATE,  // NOTIFY_CLIENT
    BT_ERR_INTERNAL_ERROR, // REMOVE_SERVICE: profile service pointer is null
    BT_ERR_INVALID_STATE,  // RESPOND_CHARACTERISTIC_READ
    BT_ERR_INVALID_STATE,  // RESPOND_CHARACTERISTIC_WRITE
    BT_ERR_INVALID_STATE,  // RESPOND_DESCRIPTOR_READ
    BT_ERR_INVALID_STATE,  // RESPOND_DESCRIPTOR_WRITE
    BT_ERR_INVALID_STATE,  // SET_PHY
    BT_ERR_INVALID_STATE,  // READ_PHY
    BT_ERR_INVALID_STATE,  // GET_CONNECTED_STATE
    UNCHECKED,             // CLEAR_SERVICES
    UNCHECKED,             // DEREGISTER
};

enum GattClientOp : uint8_t {
    GATT_CLIENT_OP_REGISTER_APP = 0,
    GATT_CLIENT_OP_CONNECT,
    GATT_CLIENT_OP_READ_CHARACTERISTIC,
    GATT_CLIENT_OP_WRITE_CHARACTERISTIC,
    GATT_CLIENT_OP_SIGNED_WRITE_CHARACTERISTIC,
    GATT_CLIENT_OP_READ_DESCRIPTOR,
    GATT_CLIENT_OP_WRITE_DESCRIPTOR,
    GATT_CLIENT_OP_REQUEST_EXCHANGE_MTU,
    GATT_CLIENT_OP_REQUEST_CONNECTION_PRIORITY,
    GATT_CLIENT_OP_REQUEST_NOTIFICATION,
    GATT_CLIENT_OP_SET_PHY,
    GATT_CLIENT_OP_READ_PHY,
    GATT_CLIENT_OP_READ_CHARACTERISTIC_BY_UUID,
    GATT_CLIENT_OP_REQUEST_FASTEST_CONNECTION,
    GATT_CLIENT_OP_GET_CONNECTED_STATE,
    GATT_CLIENT_OP_DEREGISTER_APP,
    GATT_CLIENT_OP_DISCONNECT,
    GATT_CLIENT_OP_DISCOVERY_SERVICES,
    GATT_CLIENT_OP_GET_ALL_DEVICE,
    GATT_CLIENT_OP_GET_SERVICES,
    GATT_CLIENT_OP_READ_REMOTE_RSSI_VALUE,
    GATT_CLIENT_OP_REFRESH_SERVICES,
};

enum GattServerOp : uint8_t {
    GATT_SERVER_OP_ADD_SERVICE = 0,
    GATT_SERVER_OP_REGISTER,
    GATT_SERVER_OP_CONNECT,
    GATT_SERVER_OP_CANCEL_CONNECTION,
    GATT_SERVER_OP_NOTIFY_CLIENT,
    GATT_SERVER_OP_REMOVE_SERVICE,
    GATT_SERVER_OP_RESPOND_CHARACTERISTIC_READ,
    GATT_SERVER_OP_RESPOND_CHARACTERISTIC_WRITE,
    GATT_SERVER_OP_RESPOND_DESCRIPTOR_READ,
    GATT_SERVER_OP_RESPOND_DESCRIPTOR_WRITE,
    GATT_SERVER_OP_SET_PHY,
    GATT_SERVER_OP_READ_PHY,
    GATT_SERVER_OP_GET_CONNECTED_STATE,
    GATT_SERVER_OP_CLEAR_SERVICES,
    GATT_SERVER_OP_DEREGISTER,
};

Uuid PickUuid(FuzzedDataProvider &provider)
{
    uint8_t width = provider.ConsumeIntegral<uint8_t>() % UUID_WIDTH_COUNT;
    if (width == 0) {
        return Uuid::ConvertFrom16Bits(provider.ConsumeIntegral<uint16_t>());
    }
    if (width == 1) {
        return Uuid::ConvertFrom32Bits(provider.ConsumeIntegral<uint32_t>());
    }
    Uuid::UUID128Bit bytes {};
    for (size_t i = 0; i < bytes.size(); i++) {
        bytes[i] = provider.ConsumeIntegral<uint8_t>();
    }
    return Uuid::ConvertFrom128Bits(bytes);
}

std::string PickUuidString(FuzzedDataProvider &provider)
{
    // bluetooth::IsValidUuid requires 8-4-4-4-12 lower or upper hex digits.
    std::string uuid;
    uuid.reserve(UUID_STRING_LEN);
    for (size_t i = 0; i < UUID_STRING_LEN; i++) {
        if (i == UUID_HYPHEN_POS_1 || i == UUID_HYPHEN_POS_2 || i == UUID_HYPHEN_POS_3 ||
            i == UUID_HYPHEN_POS_4) {
            uuid.push_back('-');
        } else {
            uuid.push_back(HEX_DIGITS[provider.ConsumeIntegral<uint8_t>() % HEX_DIGIT_COUNT]);
        }
    }
    return uuid;
}

std::string PickAddress(FuzzedDataProvider &provider)
{
    return GATT_ADDRESS_POOL[provider.ConsumeIntegral<uint8_t>() % GATT_ADDRESS_POOL_SIZE];
}

std::vector<uint8_t> PickBytes(FuzzedDataProvider &provider, size_t maxLen)
{
    size_t len = static_cast<size_t>(provider.ConsumeIntegral<uint8_t>()) % (maxLen + 1);
    std::vector<uint8_t> bytes;
    bytes.reserve(len);
    for (size_t i = 0; i < len; i++) {
        bytes.push_back(provider.ConsumeIntegral<uint8_t>());
    }
    return bytes;
}

// Only the (uuid, handle, permissions, value, length) constructors are used: they accept a null or empty value.
bluetooth::Descriptor BuildDescriptor(FuzzedDataProvider &provider)
{
    Uuid uuid = PickUuid(provider);
    uint16_t handle = provider.ConsumeIntegral<uint16_t>();
    int32_t permissions = provider.ConsumeIntegral<int32_t>();
    std::vector<uint8_t> value = PickBytes(provider, MAX_DESCRIPTOR_VALUE_LEN);
    return bluetooth::Descriptor(uuid, handle, permissions, value.data(), value.size());
}

bluetooth::Characteristic BuildCharacteristic(FuzzedDataProvider &provider)
{
    Uuid uuid = PickUuid(provider);
    uint16_t handle = provider.ConsumeIntegral<uint16_t>();
    int32_t properties = provider.ConsumeIntegral<int32_t>();
    int32_t permissions = provider.ConsumeIntegral<int32_t>();
    std::vector<uint8_t> value = PickBytes(provider, MAX_CHARACTERISTIC_VALUE_LEN);
    bluetooth::Characteristic characteristic(uuid, handle, properties, permissions, value.data(), value.size());
    characteristic.endHandle_ = provider.ConsumeIntegral<uint16_t>();
    characteristic.valueHandle_ = provider.ConsumeIntegral<uint16_t>();
    uint8_t descriptorCount = provider.ConsumeIntegral<uint8_t>() % (MAX_DESCRIPTORS + 1);
    for (uint8_t i = 0; i < descriptorCount; i++) {
        characteristic.descriptors_.push_back(BuildDescriptor(provider));
    }
    return characteristic;
}

bluetooth::Service BuildService(FuzzedDataProvider &provider, int depth)
{
    Uuid uuid = PickUuid(provider);
    uint16_t handle = provider.ConsumeIntegral<uint16_t>();
    uint16_t startHandle = provider.ConsumeIntegral<uint16_t>();
    uint16_t endHandle = provider.ConsumeIntegral<uint16_t>();
    bluetooth::Service service(uuid, handle, startHandle, endHandle);
    service.isPrimary_ = provider.ConsumeBool();
    // includeServices_ is marshalled recursively and only bounded by the parcel size: cap the depth here.
    if (depth < MAX_INCLUDE_DEPTH) {
        uint8_t includeCount = provider.ConsumeIntegral<uint8_t>() % MAX_INCLUDE_SERVICES;
        for (uint8_t i = 0; i < includeCount; i++) {
            service.includeServices_.push_back(BuildService(provider, depth + 1));
        }
    }
    uint8_t characteristicCount = provider.ConsumeIntegral<uint8_t>() % (MAX_CHARACTERISTICS + 1);
    for (uint8_t i = 0; i < characteristicCount; i++) {
        service.characteristics_.push_back(BuildCharacteristic(provider));
    }
    return service;
}

bluetooth::GattDevice BuildGattDevice(FuzzedDataProvider &provider)
{
    uint8_t addressType = provider.ConsumeIntegral<uint8_t>();
    uint8_t transport = provider.ConsumeIntegral<uint8_t>();
    int32_t connectState = provider.ConsumeIntegral<int32_t>();
    return bluetooth::GattDevice(bluetooth::RawAddress(PickAddress(provider)), addressType, transport, connectState);
}

void CheckRemoteObjectRoundTrip(
    const sptr<IRemoteObject> &object, const std::u16string &descriptor, bool clientCallback)
{
    static bool checked = false;
    if (checked) {
        return;
    }
    checked = true;
    MessageParcel probe;
    probe.WriteInterfaceToken(descriptor);
    bool written = probe.WriteRemoteObject(object);
    probe.RewindRead(0);
    probe.ReadInterfaceToken();
    sptr<IRemoteObject> readBack = probe.ReadRemoteObject();
    bool castOk = false;
    if (clientCallback) {
        sptr<IBluetoothGattClientCallback> typed = iface_cast<IBluetoothGattClientCallback>(readBack);
        castOk = typed.GetRefPtr() != nullptr;
    } else {
        sptr<IBluetoothGattServerCallback> typed = iface_cast<IBluetoothGattServerCallback>(readBack);
        castOk = typed.GetRefPtr() != nullptr;
    }
    HILOGI("local remote object round trip: written %{public}d, same object %{public}d, iface_cast ok %{public}d",
        written ? 1 : 0, readBack.GetRefPtr() == object.GetRefPtr() ? 1 : 0, castOk ? 1 : 0);
}

void LogReply(uint8_t op, uint32_t code, MessageParcel &reply, const int32_t *expectedTable)
{
    int32_t expected = expectedTable[op];
    if (expected == NO_REPLY) {
        return;
    }
    int32_t result = 0;
    bool hasResult = reply.ReadInt32(result);
    if (!hasResult || (expected != UNCHECKED && result != expected)) {
        HILOGE("gatt op %{public}u (code %{public}u) replied %{public}d, expected %{public}d, hasResult %{public}d", op,
            code, result, expected, hasResult ? 1 : 0);
    }
}

void WriteDevice(MessageParcel &datas, FuzzedDataProvider &provider)
{
    bluetooth::GattDevice device = BuildGattDevice(provider);
    BluetoothGattDevice parcelDevice(device);
    datas.WriteParcelable(&parcelDevice);
}

void WriteCharacteristic(MessageParcel &datas, FuzzedDataProvider &provider)
{
    bluetooth::Characteristic characteristic = BuildCharacteristic(provider);
    BluetoothGattCharacteristic parcelCharacteristic(characteristic);
    datas.WriteParcelable(&parcelCharacteristic);
}

void WriteDescriptor(MessageParcel &datas, FuzzedDataProvider &provider)
{
    bluetooth::Descriptor descriptor = BuildDescriptor(provider);
    BluetoothGattDescriptor parcelDescriptor(descriptor);
    datas.WriteParcelable(&parcelDescriptor);
}

// Parcel shapes REGISTER_APP..SIGNED_WRITE_CHARACTERISTIC (ops 0..4).
int32_t PickAppId(FuzzedDataProvider &provider)
{
    // Negative/out-of-range ids keep the "unknown application" rejection branches reachable.
    uint8_t selector = provider.ConsumeIntegral<uint8_t>() % 8;
    if (selector == 0) {
        return -1;
    }
    if (selector == 1) {
        return INT32_MAX;
    }
    return provider.ConsumeIntegral<int32_t>();
}

// Runtime evidence that the profile service (and therefore the deep GATT path) is unavailable.
void LogGattAdapterProbeOnce()
{
    static bool probed = false;
    if (probed) {
        return;
    }
    probed = true;
    auto adapterManager = bluetooth::IAdapterManager::GetInstance();
    HILOGI("pr6 gatt probe: ble=%{public}d classic=%{public}d bleState=%{public}d brState=%{public}d",
        adapterManager->GetBleAdapterInterface() != nullptr ? 1 : 0,
        adapterManager->GetClassicAdapterInterface() != nullptr ? 1 : 0,
        static_cast<int>(adapterManager->GetState(bluetooth::BTTransport::ADAPTER_BLE)),
        static_cast<int>(adapterManager->GetState(bluetooth::BTTransport::ADAPTER_BREDR)));
}

bool FillGattClientOpFirst(uint8_t op, FuzzedDataProvider &provider, MessageParcel &datas,
    const sptr<IRemoteObject> &callback, uint32_t &code)
{
    using Code = BluetoothGattClientInterfaceCode;
    const int32_t appId = PickAppId(provider);
    if (op > GATT_CLIENT_OP_SIGNED_WRITE_CHARACTERISTIC) {
        return true;
    }
    switch (op) {
        case GATT_CLIENT_OP_REGISTER_APP:
            datas.WriteRemoteObject(callback);
            {
                BluetoothRawAddress address(static_cast<int32_t>(provider.ConsumeIntegral<uint8_t>()),
                    PickAddress(provider));
                if (!datas.WriteParcelable(&address) || !datas.WriteInt32(provider.ConsumeIntegral<int32_t>())) {
                    return false;
                }
            }
            break;
        case GATT_CLIENT_OP_CONNECT:
            datas.WriteInt32(appId);
            datas.WriteBool(provider.ConsumeBool());
            code = Code::BT_GATT_CLIENT_CONNECT;
            break;
        case GATT_CLIENT_OP_READ_CHARACTERISTIC:
        case GATT_CLIENT_OP_SIGNED_WRITE_CHARACTERISTIC:
            datas.WriteInt32(appId);
            WriteCharacteristic(datas, provider);
            code = (op == GATT_CLIENT_OP_READ_CHARACTERISTIC) ? Code::BT_GATT_CLIENT_READ_CHARACTERISTIC
                                                               : Code::BT_GATT_CLIENT_SIGNED_WRITE_CHARACTERISTIC;
            break;
        case GATT_CLIENT_OP_WRITE_CHARACTERISTIC:
            datas.WriteInt32(appId);
            WriteCharacteristic(datas, provider);
            datas.WriteBool(provider.ConsumeBool());
            datas.WriteBool(provider.ConsumeBool());
            datas.WriteBool(provider.ConsumeBool());
            code = Code::BT_GATT_CLIENT_WRITE_CHARACTERISTIC;
            break;
        default:
            break;
    }
    return true;
}

// Parcel shapes READ_DESCRIPTOR..REQUEST_NOTIFICATION (ops 5..9).
bool FillGattClientOpSecond(uint8_t op, FuzzedDataProvider &provider, MessageParcel &datas, uint32_t &code)
{
    using Code = BluetoothGattClientInterfaceCode;
    const int32_t appId = PickAppId(provider);
    if (op < GATT_CLIENT_OP_READ_DESCRIPTOR || op > GATT_CLIENT_OP_REQUEST_NOTIFICATION) {
        return true;
    }
    switch (op) {
        case GATT_CLIENT_OP_READ_DESCRIPTOR:
        case GATT_CLIENT_OP_WRITE_DESCRIPTOR:
            datas.WriteInt32(appId);
            WriteDescriptor(datas, provider);
            code = (op == GATT_CLIENT_OP_READ_DESCRIPTOR) ? Code::BT_GATT_CLIENT_READ_DESCRIPTOR
                                                           : Code::BT_GATT_CLIENT_WRITE_DESCRIPTOR;
            break;
        case GATT_CLIENT_OP_REQUEST_EXCHANGE_MTU:
            datas.WriteInt32(appId);
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            code = Code::BT_GATT_CLIENT_REQUEST_EXCHANGE_MTU;
            break;
        case GATT_CLIENT_OP_REQUEST_CONNECTION_PRIORITY:
            datas.WriteInt32(appId);
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            code = Code::BT_GATT_CLIENT_REQUEST_CONNECTION_PRIORITY;
            break;
        case GATT_CLIENT_OP_REQUEST_NOTIFICATION:
            datas.WriteInt32(appId);
            datas.WriteUint16(provider.ConsumeIntegral<uint16_t>());
            datas.WriteBool(provider.ConsumeBool());
            code = Code::BT_GATT_CLIENT_REQUEST_NOTIFICATION;
            break;
        default:
            break;
    }
    return true;
}

// Parcel shapes SET_PHY..READ_CHARACTERISTIC_BY_UUID.
bool FillGattClientOpThird(uint8_t op, int32_t appId, FuzzedDataProvider &provider, MessageParcel &datas,
    uint32_t &code)
{
    using Code = BluetoothGattClientInterfaceCode;
    if (op < GATT_CLIENT_OP_SET_PHY || op > GATT_CLIENT_OP_READ_CHARACTERISTIC_BY_UUID) {
        return true;
    }
    switch (op) {
        case GATT_CLIENT_OP_SET_PHY:
            datas.WriteInt32(appId);
            for (int i = 0; i < GATT_SET_PHY_PARAM_COUNT - 1; i++) {
                datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            }
            code = Code::BT_GATT_CLIENT_SET_PHY;
            break;
        case GATT_CLIENT_OP_READ_PHY:
            datas.WriteInt32(appId);
            code = Code::BT_GATT_CLIENT_READ_PHY;
            break;
        case GATT_CLIENT_OP_READ_CHARACTERISTIC_BY_UUID:
            datas.WriteInt32(appId);
            {
                uint8_t variant = provider.ConsumeIntegral<uint8_t>() % 8;
                datas.WriteString(variant == 0 ? std::string("not-a-uuid") : PickUuidString(provider));
                // 0x0001 <= startHandle <= endHandle <= 0xFFFF; variant 1 deliberately reverses them.
                uint16_t startHandle = 1 + provider.ConsumeIntegral<uint16_t>() % GATT_HANDLE_RANGE;
                uint16_t endHandle = static_cast<uint16_t>(startHandle + provider.ConsumeIntegral<uint16_t>() %
                    static_cast<uint16_t>(GATT_HANDLE_MAX - startHandle + 1U));
                if (variant == 1) {
                    startHandle = GATT_HANDLE_SECOND;
                    endHandle = 1;
                }
                g_gattClientSkipReplyCheck = (variant == 0 || variant == 1);
                datas.WriteInt32(static_cast<int32_t>(startHandle));
                datas.WriteInt32(static_cast<int32_t>(endHandle));
            }
            code = Code::BT_GATT_READ_CHARACTERISTIC_BY_UUID;
            break;
        default:
            break;
    }
    return true;
}

// Parcel shapes REQUEST_FASTEST_CONNECTION..REFRESH_SERVICES.
bool FillGattClientOpFourth(uint8_t op, int32_t appId, FuzzedDataProvider &provider, MessageParcel &datas,
    uint32_t &code)
{
    using Code = BluetoothGattClientInterfaceCode;
    if (op < GATT_CLIENT_OP_REQUEST_FASTEST_CONNECTION) {
        return true;
    }
    switch (op) {
        case GATT_CLIENT_OP_REQUEST_FASTEST_CONNECTION: {
            BluetoothRawAddress address(static_cast<int32_t>(provider.ConsumeIntegral<uint8_t>()),
                PickAddress(provider));
            if (!datas.WriteParcelable(&address)) {
                return false;
            }
            code = Code::BT_GATT_CLIENT_REQUEST_FASTEST_CONNECTION;
            break;
        }
        case GATT_CLIENT_OP_DEREGISTER_APP:
            datas.WriteInt32(appId);
            code = Code::BT_GATT_CLIENT_DEREGISTER_APP;
            break;
        case GATT_CLIENT_OP_DISCONNECT:
            datas.WriteInt32(appId);
            code = Code::BT_GATT_CLIENT_DIS_CONNECT;
            break;
        case GATT_CLIENT_OP_DISCOVERY_SERVICES:
            datas.WriteInt32(appId);
            code = Code::BT_GATT_CLIENT_DISCOVERY_SERVICES;
            break;
        case GATT_CLIENT_OP_GET_ALL_DEVICE:
            code = Code::BT_GATT_CLIENT_GET_ALL_DEVICE;
            break;
        case GATT_CLIENT_OP_GET_SERVICES:
            datas.WriteInt32(appId);
            code = Code::BT_GATT_CLIENT_GET_SERVICES;
            break;
        case GATT_CLIENT_OP_READ_REMOTE_RSSI_VALUE:
            datas.WriteInt32(appId);
            code = Code::BT_GATT_CLIENT_READ_REMOTE_RSSI_VALUE;
            break;
        case GATT_CLIENT_OP_REFRESH_SERVICES:
            datas.WriteInt32(appId);
            code = Code::BT_GATT_CLIENT_REFRESH_SERVICES;
            break;
        default:
            datas.WriteString(PickAddress(provider));
            code = Code::BT_GATT_CLIENT_GET_CONNECTED_STATE;
            break;
    }
    return true;
}

void RunGattClientOp(
    uint8_t op, FuzzedDataProvider &provider, BluetoothGattClientServer &server, const sptr<IRemoteObject> &callback)
{
    using Code = BluetoothGattClientInterfaceCode;
    const std::u16string descriptor = BluetoothGattClientStub::GetDescriptor();
    MessageParcel datas;
    MessageParcel reply;
    MessageOption option;
    datas.WriteInterfaceToken(descriptor);
    uint32_t code = Code::BT_GATT_CLIENT_REGISTER_APP;
    const int32_t appId = PickAppId(provider);
    g_gattClientSkipReplyCheck = false;
    if (!FillGattClientOpFirst(op, provider, datas, callback, code) ||
        !FillGattClientOpSecond(op, provider, datas, code) ||
        !FillGattClientOpThird(op, appId, provider, datas, code) ||
        !FillGattClientOpFourth(op, appId, provider, datas, code)) {
        return;
    }
    server.OnRemoteRequest(code, datas, reply, option);
    if (!g_gattClientSkipReplyCheck) {
        LogReply(op, code, reply, GATT_CLIENT_OP_EXPECTED);
    }
    g_gattClientSkipReplyCheck = false;
}

// Parcel shapes ADD_SERVICE..NOTIFY_CLIENT (ops 0..4).
bool FillGattServerOpFirst(uint8_t op, int32_t appId, uint32_t &code, FuzzedDataProvider &provider,
    MessageParcel &datas, const sptr<IRemoteObject> &callback)
{
    using Code = BluetoothGattServerInterfaceCode;
    if (op > GATT_SERVER_OP_NOTIFY_CLIENT) {
        return true;
    }
    switch (op) {
        case GATT_SERVER_OP_ADD_SERVICE:
        case GATT_SERVER_OP_REMOVE_SERVICE:
            datas.WriteInt32(appId);
            {
                bluetooth::Service service = BuildService(provider, 0);
                BluetoothGattService parcelService(service);
                if (!datas.WriteParcelable(&parcelService)) {
                    return false;
                }
            }
            code = (op == GATT_SERVER_OP_ADD_SERVICE) ? Code::GATT_SERVER_ADD_SERVICE
                                                      : Code::GATT_SERVER_REMOVE_SERVICE;
            break;
        case GATT_SERVER_OP_REGISTER:
            datas.WriteRemoteObject(callback);
            code = Code::GATT_SERVER_REGISTER;
            break;
        case GATT_SERVER_OP_CONNECT:
            datas.WriteInt32(appId);
            WriteDevice(datas, provider);
            datas.WriteBool(provider.ConsumeBool());
            code = Code::GATT_SERVER_CONNECT;
            break;
        case GATT_SERVER_OP_CANCEL_CONNECTION:
            datas.WriteInt32(appId);
            WriteDevice(datas, provider);
            code = Code::GATT_SERVER_CANCEL_CONNECTION;
            break;
        case GATT_SERVER_OP_NOTIFY_CLIENT:
            WriteDevice(datas, provider);
            WriteCharacteristic(datas, provider);
            datas.WriteBool(provider.ConsumeBool());
            datas.WriteBool(provider.ConsumeBool());
            code = Code::GATT_SERVER_NOTIFY_CLIENT;
            break;
        default:
            break;
    }
    return true;
}

// RESPOND_DESCRIPTOR_READ/WRITE 共用一套 device+descriptor+status 参数。
uint32_t FillGattServerRespondDescriptor(uint8_t op, FuzzedDataProvider &provider, MessageParcel &datas)
{
    using Code = BluetoothGattServerInterfaceCode;
    WriteDevice(datas, provider);
    WriteDescriptor(datas, provider);
    datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
    return (op == GATT_SERVER_OP_RESPOND_DESCRIPTOR_READ) ? Code::GATT_SERVER_RESPOND_DESCRIPTOR_READ
                                                          : Code::GATT_SERVER_RESPOND_DESCRIPTOR_WRITE;
}

// Parcel shapes RESPOND_CHARACTERISTIC_READ..DEREGISTER.
bool FillGattServerOpSecond(uint8_t op, int32_t appId, uint32_t &code, FuzzedDataProvider &provider,
    MessageParcel &datas)
{
    using Code = BluetoothGattServerInterfaceCode;
    if (op < GATT_SERVER_OP_RESPOND_CHARACTERISTIC_READ) {
        return true;
    }
    switch (op) {
        case GATT_SERVER_OP_RESPOND_CHARACTERISTIC_READ:
        case GATT_SERVER_OP_RESPOND_CHARACTERISTIC_WRITE:
            WriteDevice(datas, provider);
            WriteCharacteristic(datas, provider);
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            code = (op == GATT_SERVER_OP_RESPOND_CHARACTERISTIC_READ)
                ? Code::GATT_SERVER_RESPOND_CHARACTERISTIC_READ
                : Code::GATT_SERVER_RESPOND_CHARACTERISTIC_WRITE;
            break;
        case GATT_SERVER_OP_RESPOND_DESCRIPTOR_READ:
        case GATT_SERVER_OP_RESPOND_DESCRIPTOR_WRITE:
            code = FillGattServerRespondDescriptor(op, provider, datas);
            break;
        case GATT_SERVER_OP_SET_PHY:
            datas.WriteInt32(appId);
            datas.WriteString(PickAddress(provider));
            for (int i = 0; i < GATT_SERVER_SET_PHY_PARAM_COUNT; i++) {
                datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            }
            code = Code::GATT_SERVER_SET_PHY;
            break;
        case GATT_SERVER_OP_READ_PHY:
            datas.WriteInt32(appId);
            datas.WriteString(PickAddress(provider));
            code = Code::GATT_SERVER_READ_PHY;
            break;
        case GATT_SERVER_OP_CLEAR_SERVICES:
            datas.WriteInt32(appId);
            code = Code::GATT_SERVER_CLEAR_SERVICES;
            break;
        case GATT_SERVER_OP_DEREGISTER:
            datas.WriteInt32(appId);
            code = Code::GATT_SERVER_DEREGISTER;
            break;
        default:
            datas.WriteString(PickAddress(provider));
            code = Code::GATT_SERVER_GET_CONNECTED_STATE;
            break;
    }
    return true;
}

void RunGattServerOp(
    uint8_t op, FuzzedDataProvider &provider, BluetoothGattServerServer &server, const sptr<IRemoteObject> &callback)
{
    using Code = BluetoothGattServerInterfaceCode;
    const std::u16string descriptor = BluetoothGattServerStub::GetDescriptor();
    MessageParcel datas;
    MessageParcel reply;
    MessageOption option;
    datas.WriteInterfaceToken(descriptor);
    uint32_t code = Code::GATT_SERVER_ADD_SERVICE;
    const int32_t appId = PickAppId(provider);
    if (!FillGattServerOpFirst(op, appId, code, provider, datas, callback) ||
        !FillGattServerOpSecond(op, appId, code, provider, datas)) {
        return;
    }
    server.OnRemoteRequest(code, datas, reply, option);
    LogReply(op, code, reply, GATT_SERVER_OP_EXPECTED);
}

} // namespace

void FuzzGattClientHelpers(const uint8_t *data, size_t size)
{
    if (data == nullptr) {
        return;
    }
    LogGattAdapterProbeOnce();
    FuzzedDataProvider provider(data, size);
    // The server's constructor/destructor pair is balanced, so a per-call stack instance is safe here.
    // The stub is heap allocated and held by an sptr: a stack RefBase must never enter an sptr.
    BluetoothGattClientServer server;
    sptr<FuzzGattClientCallbackStub> callback = new FuzzGattClientCallbackStub();
    sptr<IRemoteObject> callbackObject = callback->AsObject();
    CheckRemoteObjectRoundTrip(callbackObject, BluetoothGattClientStub::GetDescriptor(), true);
    for (uint8_t round = 0; round < GATT_OPS_PER_INPUT && provider.remaining_bytes() > 0; round++) {
        RunGattClientOp(static_cast<uint8_t>(
            provider.ConsumeIntegralInRange<uint8_t>(0, GATT_CLIENT_OP_COUNT - 1)), provider, server, callbackObject);
    }
}

void FuzzGattServerHelpers(const uint8_t *data, size_t size)
{
    if (data == nullptr) {
        return;
    }
    LogGattAdapterProbeOnce();
    FuzzedDataProvider provider(data, size);
    BluetoothGattServerServer server;
    sptr<FuzzGattServerCallbackStub> callback = new FuzzGattServerCallbackStub();
    sptr<IRemoteObject> callbackObject = callback->AsObject();
    CheckRemoteObjectRoundTrip(callbackObject, BluetoothGattServerStub::GetDescriptor(), false);
    for (uint8_t round = 0; round < GATT_OPS_PER_INPUT && provider.remaining_bytes() > 0; round++) {
        RunGattServerOp(static_cast<uint8_t>(
            provider.ConsumeIntegralInRange<uint8_t>(0, GATT_SERVER_OP_COUNT - 1)), provider, server, callbackObject);
    }
}
} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS
