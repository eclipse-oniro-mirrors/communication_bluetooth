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

#include "host_fuzz_helpers.h"

#include <string>
#include <vector>

#include "bluetooth_device_battery_info.h"
#include "bluetooth_errorcode.h"
#include "bluetooth_host_server.h"
#include "bluetooth_host_stub.h"
#include "bluetooth_log.h"
#include "bluetooth_oob_data_parcel.h"
#include "bluetooth_raw_address.h"
#include "bluetooth_trust_pair_device.h"
#include "bt_def.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "message_parcel.h"
#include "message_option.h"
#include "raw_address.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {

namespace {
constexpr uint8_t HOST_OP_COUNT = 25;
constexpr uint8_t HOST_OPS_PER_INPUT = 2;
constexpr size_t MAX_BYTES_LEN = 16;
constexpr size_t MAX_STRING_LEN = 24;
constexpr size_t MAX_CLOUD_DEVICES = 3;
// BluetoothHostStub::HASH_ALGORITHM_SHA256 is private; the stub only accepts this value.
constexpr int32_t HASH_ALGORITHM_SHA256 = 0;
constexpr int32_t RANDOM_DEVICE_ID_COMMAND_IS_VALID = 4;  // bluetooth::RandomDeviceIdCommand::IS_VALID
// Only the first reply value is checked. UNCHECKED means the value depends on the fuzz process environment.
constexpr int32_t UNCHECKED = -1;

// Fixed, non-zero addresses only (bluetooth::IsValidAddr rejects the all-zero address): StartPair and
// StartCrediblePair record connect scenes per address, so random addresses would grow that map without bound.
const std::string HOST_ADDRESS_POOL[] = {
    "00:11:22:33:44:01", "00:11:22:33:44:02", "00:11:22:33:44:03", "00:11:22:33:44:04",
    "00:11:22:33:44:05", "00:11:22:33:44:06", "00:11:22:33:44:07", "00:11:22:33:44:08",
    "00:11:22:33:44:09", "00:11:22:33:44:0A", "00:11:22:33:44:0B", "00:11:22:33:44:0C",
    "00:11:22:33:44:0D", "00:11:22:33:44:0E", "00:11:22:33:44:0F", "00:11:22:33:44:10",
};
constexpr size_t HOST_ADDRESS_POOL_SIZE = sizeof(HOST_ADDRESS_POOL) / sizeof(HOST_ADDRESS_POOL[0]);
const char HEX_DIGITS[] = "0123456789abcdef";

// Reply shape per operation: first value is a bool for the pairing/ACL replies that carry one.
const bool HOST_OP_REPLY_IS_BOOL[HOST_OP_COUNT] = {
    false, false, false, false, false, false, false, false, true,  true,
    true,  false, false, true,  true,  false, false, false, false, false,
    false, false, false, false, false,
};
// First reply value expected while no adapter is enabled in the fuzz process.
const int32_t HOST_OP_EXPECTED[HOST_OP_COUNT] = {
    bluetooth::INVALID_VALUE,              // GET_DEVICE_TYPE
    BT_ERR_INVALID_STATE,                  // GET_DEVICE_NAME
    BT_ERR_INVALID_STATE,                  // SET_DEVICE_ALIAS
    BT_ERR_INTERNAL_ERROR,                 // GET_PAIR_STATE
    UNCHECKED,                             // START_PAIR: invalid state, or address not exist for unmapped virtual addresses
    BT_ERR_OBJECT_NULL,                    // START_CREDIBLE_PAIR
    BT_ERR_INVALID_STATE,                  // REMOVE_PAIR
    BT_ERR_INVALID_STATE,                  // CANCEL_PAIRING
    0,                                     // IS_BONDED_FROM_LOCAL
    0,                                     // IS_ACL_CONNECTED
    0,                                     // IS_ACL_ENCRYPTED
    BT_ERR_INVALID_STATE,                  // SET_DEVICE_PIN
    BT_ERR_INVALID_STATE,                  // SET_DEVICE_PAIRING_CONFIRMATION
    0,                                     // SET_DEVICE_PASSKEY
    0,                                     // PAIR_REQUEST_REPLY
    BT_NO_ERROR,                           // SYNC_RANDOM_ADDRESS
    BT_ERR_INVALID_STATE,                  // GET_VIRTUAL_ADDRESS_BY_HASH
    BT_ERR_INVALID_STATE,                  // UPDATE_CLOUD_DEVICES
    UNCHECKED,                             // SET_REMOTE_DEVICE_BATTERY_INFO: permission failed unless called by audio server
    BT_NO_ERROR,                           // PROCESS_RANDOM_DEVICE_ID_COMMAND(IS_VALID)
    UNCHECKED, UNCHECKED, UNCHECKED, UNCHECKED, UNCHECKED,  // register/deregister pairs: nothing is written
};

enum HostOp : uint8_t {
    HOST_OP_GET_DEVICE_TYPE = 0,
    HOST_OP_GET_DEVICE_NAME,
    HOST_OP_SET_DEVICE_ALIAS,
    HOST_OP_GET_PAIR_STATE,
    HOST_OP_START_PAIR,
    HOST_OP_START_CREDIBLE_PAIR,
    HOST_OP_REMOVE_PAIR,
    HOST_OP_CANCEL_PAIRING,
    HOST_OP_IS_BONDED_FROM_LOCAL,
    HOST_OP_IS_ACL_CONNECTED,
    HOST_OP_IS_ACL_ENCRYPTED,
    HOST_OP_SET_DEVICE_PIN,
    HOST_OP_SET_DEVICE_PAIRING_CONFIRMATION,
    HOST_OP_SET_DEVICE_PASSKEY,
    HOST_OP_PAIR_REQUEST_REPLY,
    HOST_OP_SYNC_RANDOM_ADDRESS,
    HOST_OP_GET_VIRTUAL_ADDRESS_BY_HASH,
    HOST_OP_UPDATE_CLOUD_DEVICES,
    HOST_OP_SET_REMOTE_DEVICE_BATTERY_INFO,
    HOST_OP_RANDOM_DEVICE_ID_IS_VALID,
    HOST_OP_REGISTER_OBSERVER_PAIR,
    HOST_OP_REGISTER_REMOTE_DEVICE_OBSERVER_PAIR,
    HOST_OP_REGISTER_BLE_ADAPTER_OBSERVER_PAIR,
    HOST_OP_REGISTER_BLE_PERIPHERAL_CALLBACK_PAIR,
    HOST_OP_REGISTER_RESOURCE_MGR_OBSERVER_PAIR,
};

// Heap allocated and held by sptr: a stack RefBase must never enter an sptr (AsObject() increments the
// reference count and the last release deletes the object).
struct HostObserverStubs {
    sptr<FuzzHostObserverStub> hostObserver = new FuzzHostObserverStub();
    sptr<FuzzRemoteDeviceObserverStub> remoteDeviceObserver = new FuzzRemoteDeviceObserverStub();
    sptr<FuzzBlePeripheralObserverStub> blePeripheralObserver = new FuzzBlePeripheralObserverStub();
    sptr<FuzzResourceManagerObserverStub> resourceManagerObserver = new FuzzResourceManagerObserverStub();
};

std::string PickAddress(FuzzedDataProvider &provider)
{
    return HOST_ADDRESS_POOL[provider.ConsumeIntegral<uint8_t>() % HOST_ADDRESS_POOL_SIZE];
}

std::string PickString(FuzzedDataProvider &provider, size_t maxLen)
{
    return provider.ConsumeRandomLengthString(maxLen);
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

std::string PickHex(FuzzedDataProvider &provider, size_t len)
{
    std::string hex;
    hex.reserve(len);
    for (size_t i = 0; i < len; i++) {
        hex.push_back(HEX_DIGITS[provider.ConsumeIntegral<uint8_t>() % 16]);
    }
    return hex;
}

int32_t PickAddressType(FuzzedDataProvider &provider)
{
    uint8_t selector = provider.ConsumeIntegral<uint8_t>() % 3;
    if (selector == 0) {
        return bluetooth::AddressType::VIRTUAL_ADDRESS;
    }
    if (selector == 1) {
        return bluetooth::AddressType::REAL_ADDRESS;
    }
    return bluetooth::AddressType::UNSET_ADDRESS;
}

void BuildOobData(FuzzedDataProvider &provider, BluetoothOobData &oobData)
{
    oobData.SetAddressWithType(PickBytes(provider, MAX_BYTES_LEN));
    oobData.SetConfirmationHash(PickBytes(provider, MAX_BYTES_LEN));
    oobData.SetRandomizerHash(PickBytes(provider, MAX_BYTES_LEN));
    oobData.SetDeviceName(PickString(provider, MAX_STRING_LEN));
    oobData.SetOobDataType(provider.ConsumeIntegral<uint8_t>());
    oobData.SetDeviceRole(provider.ConsumeIntegral<uint8_t>());
}

void CheckRemoteObjectRoundTrip(const sptr<IRemoteObject> &object)
{
    static bool checked = false;
    if (checked) {
        return;
    }
    checked = true;
    MessageParcel probe;
    probe.WriteInterfaceToken(BluetoothHostStub::GetDescriptor());
    bool written = probe.WriteRemoteObject(object);
    probe.RewindRead(0);
    probe.ReadInterfaceToken();
    sptr<IRemoteObject> readBack = probe.ReadRemoteObject();
    sptr<IBluetoothResourceManagerObserver> observer = iface_cast<IBluetoothResourceManagerObserver>(readBack);
    HILOGI("local remote object round trip: written %{public}d, same object %{public}d, iface_cast ok %{public}d",
        written ? 1 : 0, readBack.GetRefPtr() == object.GetRefPtr() ? 1 : 0, observer.GetRefPtr() != nullptr ? 1 : 0);
}

void LogReply(uint32_t op, uint32_t code, MessageParcel &reply)
{
    int32_t result = 0;
    bool hasResult = false;
    if (HOST_OP_REPLY_IS_BOOL[op]) {
        bool value = false;
        hasResult = reply.ReadBool(value);
        result = value ? 1 : 0;
    } else {
        hasResult = reply.ReadInt32(result);
    }
    int32_t expected = HOST_OP_EXPECTED[op];
    if (!hasResult || (expected != UNCHECKED && result != expected)) {
        HILOGE("host op %{public}u (code %{public}u) replied %{public}d, expected %{public}d, hasResult %{public}d", op,
            code, result, expected, hasResult ? 1 : 0);
    }
}

void Invoke(uint8_t op, uint32_t code, MessageParcel &datas)
{
    MessageParcel reply;
    MessageOption option;
    BluetoothHostServer::GetInstance()->OnRemoteRequest(code, datas, reply, option);
    LogReply(op, code, reply);
}

void RegisterAndDeregister(uint32_t registerCode, uint32_t deregisterCode, const sptr<IRemoteObject> &object)
{
    // Paired on the process-lifetime host server: nothing stays registered after this call.
    const std::u16string descriptor = BluetoothHostStub::GetDescriptor();
    MessageParcel registerData;
    registerData.WriteInterfaceToken(descriptor);
    if (!registerData.WriteRemoteObject(object)) {
        return;
    }
    MessageParcel reply;
    MessageOption option;
    BluetoothHostServer::GetInstance()->OnRemoteRequest(registerCode, registerData, reply, option);
    MessageParcel deregisterData;
    deregisterData.WriteInterfaceToken(descriptor);
    if (!deregisterData.WriteRemoteObject(object)) {
        return;
    }
    BluetoothHostServer::GetInstance()->OnRemoteRequest(deregisterCode, deregisterData, reply, option);
}

// Builds the request exactly in the order the matching BluetoothHostStub Inner reads it.
void RunHostOp(uint8_t op, FuzzedDataProvider &provider, HostObserverStubs &stubs)
{
    using Code = BluetoothHostInterfaceCode;
    MessageParcel datas;
    datas.WriteInterfaceToken(BluetoothHostStub::GetDescriptor());
    std::string address = PickAddress(provider);
    switch (op) {
        case HOST_OP_GET_DEVICE_TYPE:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            datas.WriteString(address);
            Invoke(op, Code::GET_DEVICE_TYPE, datas);
            break;
        case HOST_OP_GET_DEVICE_NAME:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            datas.WriteString(address);
            datas.WriteBool(provider.ConsumeBool());
            Invoke(op, Code::GET_DEVICE_NAME, datas);
            break;
        case HOST_OP_SET_DEVICE_ALIAS:
            datas.WriteString(address);
            datas.WriteString(PickString(provider, MAX_STRING_LEN));
            Invoke(op, Code::SET_DEVICE_ALIAS, datas);
            break;
        case HOST_OP_GET_PAIR_STATE:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            datas.WriteString(address);
            Invoke(op, Code::GET_PAIR_STATE, datas);
            break;
        case HOST_OP_START_PAIR: {
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            BluetoothRawAddress device(PickAddressType(provider), address);
            BluetoothOobData oobData;
            BuildOobData(provider, oobData);
            if (!datas.WriteParcelable(&device) || !datas.WriteParcelable(&oobData)) {
                return;
            }
            Invoke(op, Code::START_PAIR, datas);
            break;
        }
        case HOST_OP_START_CREDIBLE_PAIR:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            datas.WriteString(address);
            Invoke(op, Code::START_CREDIBLE_PAIR, datas);
            break;
        case HOST_OP_REMOVE_PAIR:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            {
                BluetoothRawAddress device(PickAddressType(provider), address);
                if (!datas.WriteParcelable(&device)) {
                    return;
                }
            }
            Invoke(op, Code::BT_REMOVE_PAIR, datas);
            break;
        case HOST_OP_CANCEL_PAIRING:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            datas.WriteString(address);
            Invoke(op, Code::CANCEL_PAIRING, datas);
            break;
        case HOST_OP_IS_BONDED_FROM_LOCAL:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            datas.WriteString(address);
            Invoke(op, Code::IS_BONDED_FROM_LOCAL, datas);
            break;
        case HOST_OP_IS_ACL_CONNECTED:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            datas.WriteString(address);
            Invoke(op, Code::IS_ACL_CONNECTED, datas);
            break;
        case HOST_OP_IS_ACL_ENCRYPTED:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            datas.WriteString(address);
            Invoke(op, Code::IS_ACL_ENCRYPTED, datas);
            break;
        case HOST_OP_SET_DEVICE_PIN:
            datas.WriteString(address);
            datas.WriteString(PickString(provider, MAX_STRING_LEN));
            Invoke(op, Code::SET_DEVICE_PIN, datas);
            break;
        case HOST_OP_SET_DEVICE_PAIRING_CONFIRMATION:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            datas.WriteString(address);
            datas.WriteBool(provider.ConsumeBool());
            Invoke(op, Code::SET_DEVICE_PAIRING_CONFIRMATION, datas);
            break;
        case HOST_OP_SET_DEVICE_PASSKEY:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            datas.WriteString(address);
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            datas.WriteBool(provider.ConsumeBool());
            Invoke(op, Code::SET_DEVICE_PASSKEY, datas);
            break;
        case HOST_OP_PAIR_REQUEST_REPLY:
            datas.WriteInt32(provider.ConsumeIntegral<int32_t>());
            datas.WriteString(address);
            datas.WriteBool(provider.ConsumeBool());
            Invoke(op, Code::PAIR_REQUEST_PEPLY, datas);
            break;
        case HOST_OP_SYNC_RANDOM_ADDRESS:
            datas.WriteString(address);
            datas.WriteString(PickAddress(provider));
            Invoke(op, Code::SYNC_RANDOM_ADDRESS, datas);
            break;
        case HOST_OP_GET_VIRTUAL_ADDRESS_BY_HASH:
            datas.WriteInt32(HASH_ALGORITHM_SHA256);
            datas.WriteString(PickHex(provider, 32));
            Invoke(op, Code::GET_VIRTUAL_ADDRESS_BY_HASH, datas);
            break;
        case HOST_OP_UPDATE_CLOUD_DEVICES: {
            int32_t size = static_cast<int32_t>(provider.ConsumeIntegral<uint8_t>() % (MAX_CLOUD_DEVICES + 1));
            datas.WriteInt32(size);
            for (int32_t i = 0; i < size; i++) {
                BluetoothTrustPairDevice device;
                device.SetMacAddress(PickAddress(provider));
                device.SetBluetoothClass(provider.ConsumeIntegral<int32_t>());
                device.SetDeviceName(PickString(provider, MAX_STRING_LEN));
                device.SetToken(PickBytes(provider, MAX_BYTES_LEN));
                std::vector<std::string> uuids;
                uuids.push_back(PickHex(provider, 36));
                device.SetUuid(uuids);
                device.SetSecureAdvertisingInfo(PickBytes(provider, MAX_BYTES_LEN));
                device.SetProductId(PickString(provider, MAX_STRING_LEN));
                if (!datas.WriteParcelable(&device)) {
                    return;
                }
            }
            Invoke(op, Code::BT_UPDATE_CLOUD_DEVICE, datas);
            break;
        }
        case HOST_OP_SET_REMOTE_DEVICE_BATTERY_INFO: {
            datas.WriteString(address);
            BluetoothBatteryInfo info;
            info.batteryLevel_ = provider.ConsumeIntegral<int32_t>();
            info.leftEarBatteryLevel_ = provider.ConsumeIntegral<int32_t>();
            info.leftEarChargeState_ = provider.ConsumeIntegral<int32_t>();
            info.rightEarBatteryLevel_ = provider.ConsumeIntegral<int32_t>();
            info.rightEarChargeState_ = provider.ConsumeIntegral<int32_t>();
            info.boxBatteryLevel_ = provider.ConsumeIntegral<int32_t>();
            info.boxChargeState_ = provider.ConsumeIntegral<int32_t>();
            if (!datas.WriteParcelable(&info)) {
                return;
            }
            Invoke(op, Code::SET_DEVICE_BATTERY_INFO, datas);
            break;
        }
        case HOST_OP_RANDOM_DEVICE_ID_IS_VALID: {
            // Only IS_VALID is sent: ADD/DELETE persist random device ids to a file. At least one id is sent
            // because the server rejects an empty vector with BT_ERR_INVALID_PARAM.
            datas.WriteInt32(RANDOM_DEVICE_ID_COMMAND_IS_VALID);
            uint32_t size = 1 + static_cast<uint32_t>(provider.ConsumeIntegral<uint8_t>() % MAX_CLOUD_DEVICES);
            datas.WriteUint32(size);
            for (uint32_t i = 0; i < size; i++) {
                datas.WriteString(PickAddress(provider));
            }
            Invoke(op, Code::PROCESS_RANDOM_DEVICE_ID_COMMAND, datas);
            break;
        }
        case HOST_OP_REGISTER_OBSERVER_PAIR:
            RegisterAndDeregister(Code::BT_REGISTER_OBSERVER, Code::BT_DEREGISTER_OBSERVER,
                stubs.hostObserver->AsObject());
            break;
        case HOST_OP_REGISTER_REMOTE_DEVICE_OBSERVER_PAIR:
            RegisterAndDeregister(Code::BT_REGISTER_REMOTE_DEVICE_OBSERVER,
                Code::BT_DEREGISTER_REMOTE_DEVICE_OBSERVER, stubs.remoteDeviceObserver->AsObject());
            break;
        case HOST_OP_REGISTER_BLE_ADAPTER_OBSERVER_PAIR:
            RegisterAndDeregister(Code::BT_REGISTER_BLE_ADAPTER_OBSERVER,
                Code::BT_DEREGISTER_BLE_ADAPTER_OBSERVER, stubs.hostObserver->AsObject());
            break;
        case HOST_OP_REGISTER_BLE_PERIPHERAL_CALLBACK_PAIR:
            RegisterAndDeregister(Code::BT_REGISTER_BLE_PERIPHERAL_OBSERVER,
                Code::BT_DEREGISTER_BLE_PERIPHERAL_OBSERVER, stubs.blePeripheralObserver->AsObject());
            break;
        default:
            RegisterAndDeregister(Code::BT_REGISTER_RESOURCE_MANAGER_OBSERVER,
                Code::BT_DEREGISTER_RESOURCE_MANAGER_OBSERVER, stubs.resourceManagerObserver->AsObject());
            break;
    }
}

void FuzzHostOps(FuzzedDataProvider &provider)
{
    // One set of stub objects per input, never reused across inputs.
    HostObserverStubs stubs;
    CheckRemoteObjectRoundTrip(stubs.resourceManagerObserver->AsObject());
    for (uint8_t round = 0; round < HOST_OPS_PER_INPUT && provider.remaining_bytes() > 0; round++) {
        RunHostOp(static_cast<uint8_t>(provider.ConsumeIntegral<uint8_t>() % HOST_OP_COUNT), provider, stubs);
    }
}
} // namespace

void FuzzHostHelpers(const uint8_t *data, size_t size)
{
    if (data == nullptr) {
        return;
    }
    FuzzedDataProvider provider(data, size);
    FuzzHostOps(provider);
}
} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS
