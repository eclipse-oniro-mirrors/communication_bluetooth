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
#include "interface_adapter_manager.h"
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
constexpr size_t HEX_DIGIT_COUNT = sizeof(HEX_DIGITS) - 1;
// 8-4-4-4-12 textual UUID form.
constexpr size_t UUID_STRING_LEN = 36;
constexpr size_t UUID_HYPHEN_POS_1 = 8;
constexpr size_t UUID_HYPHEN_POS_2 = 13;
constexpr size_t UUID_HYPHEN_POS_3 = 18;
constexpr size_t UUID_HYPHEN_POS_4 = 23;
constexpr uint8_t ADDRESS_VARIANT_COUNT = 3;
constexpr uint8_t MAX_MULTI_PERM = 4;
constexpr size_t HASH_HEX_LEN = 32;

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
    sptr<FuzzOobObserverStub> oobObserver = new FuzzOobObserverStub();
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
        hex.push_back(HEX_DIGITS[provider.ConsumeIntegral<uint8_t>() % HEX_DIGIT_COUNT]);
    }
    return hex;
}

std::string PickUuidString(FuzzedDataProvider &provider)
{
    // 8-4-4-4-12 hex digits, the format the SDP search path expects.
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

// Runtime evidence for the "no adapter in the fuzz process" premise. The probe writes nothing;
// constructing AdapterManager may still read/clean preferences (pre-existing side effect).
void LogAdapterProbeOnce()
{
    static bool probed = false;
    if (probed) {
        return;
    }
    probed = true;
    auto adapterManager = bluetooth::IAdapterManager::GetInstance();
    HILOGI("pr6 probe: ble=%{public}d classic=%{public}d bleState=%{public}d brState=%{public}d",
        adapterManager->GetBleAdapterInterface() != nullptr ? 1 : 0,
        adapterManager->GetClassicAdapterInterface() != nullptr ? 1 : 0,
        static_cast<int>(adapterManager->GetState(bluetooth::BTTransport::ADAPTER_BLE)),
        static_cast<int>(adapterManager->GetState(bluetooth::BTTransport::ADAPTER_BREDR)));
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
                uuids.push_back(PickHex(provider, UUID_STRING_LEN));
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
        RunHostOp(provider.ConsumeIntegralInRange<uint8_t>(0, HOST_OP_COUNT - 1), provider, stubs);
    }
}

// One payload shape per BluetoothHostInterfaceCode, taken from the matching stub Inner read order.
enum class HostShape : uint8_t {
    NONE,
    STR,
    STR_STR,
    STR_INT,
    STR_INT_INT,
    INT,
    INT_INT,
    INT_INT64,
    INT_STR,
    INT_STR_BOOL,
    INT_STR_INT_BOOL,
    BOOL,
    BOOL_STR,
    BOOL_U32,
    U32_BOOL,
    INT_REMOTE,
    STR_INT64,
    STR_U32_U32_U32,
    START_PAIR,
    REMOVE_PAIR,
    CLOUD,
    BATTERY,
    MULTI_PERM,
    RANDOM_DEVICE_ID,
    REMOTE_OBJ,
    REMOTE_OBJ_PAIR,
    SKIP,
};

struct HostCodeSpec {
    uint32_t code;
    HostShape shape;
};

using Code = BluetoothHostInterfaceCode;

const HostCodeSpec HOST_CODE_SPECS[] = {
    {Code::BT_REGISTER_OBSERVER, HostShape::REMOTE_OBJ_PAIR},
    {Code::BT_DEREGISTER_OBSERVER, HostShape::REMOTE_OBJ},
    {Code::BT_ENABLE, HostShape::NONE},
    {Code::BT_DISABLE, HostShape::BOOL_STR},
    {Code::BT_GETSTATE, HostShape::NONE},
    {Code::BT_GETPROFILE, HostShape::STR},
    {Code::BT_GET_BLE, HostShape::STR},
    {Code::BT_FACTORY_RESET, HostShape::NONE},
    {Code::BT_DISABLE_BLE, HostShape::NONE},
    {Code::BT_ENABLE_BLE, HostShape::SKIP},
    {Code::DEPRECATED_CODE_3, HostShape::NONE},
    {Code::DEPRECATED_CODE_4, HostShape::NONE},
    {Code::BT_GET_PROFILE_LIST, HostShape::NONE},
    {Code::BT_GET_MAXNUM_CONNECTED_AUDIODEVICES, HostShape::NONE},
    {Code::BT_GET_BT_STATE, HostShape::NONE},
    {Code::BT_GET_BT_PROFILE_CONNSTATE, HostShape::INT},
    {Code::BT_GET_LOCAL_DEVICE_CLASS, HostShape::NONE},
    {Code::BT_SET_LOCAL_DEVICE_CLASS, HostShape::INT},
    {Code::BT_GET_LOCAL_ADDRESS, HostShape::NONE},
    {Code::BT_GET_LOCAL_NAME, HostShape::NONE},
    {Code::BT_SET_LOCAL_NAME, HostShape::STR},
    {Code::BT_GENERATE_LOCAL_OOB_DATA, HostShape::INT_REMOTE},
    {Code::BT_GET_BT_SCAN_MODE, HostShape::NONE},
    {Code::BT_SET_BT_SCAN_MODE, HostShape::INT_INT},
    {Code::BT_GET_BONDABLE_MODE, HostShape::INT},
    {Code::BT_SET_BONDABLE_MODE, HostShape::INT_INT},
    {Code::BT_START_BT_DISCOVERY, HostShape::NONE},
    {Code::BT_CANCEL_BT_DISCOVERY, HostShape::NONE},
    {Code::BT_IS_BT_DISCOVERING, HostShape::INT},
    {Code::BT_GET_BT_DISCOVERY_END_MILLIS, HostShape::NONE},
    {Code::BT_GET_PAIRED_DEVICES, HostShape::NONE},
    {Code::BT_REMOVE_PAIR, HostShape::REMOVE_PAIR},
    {Code::BT_REMOVE_ALL_PAIRS, HostShape::NONE},
    {Code::BT_REGISTER_REMOTE_DEVICE_OBSERVER, HostShape::REMOTE_OBJ_PAIR},
    {Code::BT_DEREGISTER_REMOTE_DEVICE_OBSERVER, HostShape::REMOTE_OBJ},
    {Code::BT_GET_BLE_MAX_ADVERTISING_DATALENGTH, HostShape::NONE},
    {Code::GET_DEVICE_TYPE, HostShape::INT_STR},
    {Code::GET_PHONEBOOK_PERMISSION, HostShape::STR},
    {Code::SET_PHONEBOOK_PERMISSION, HostShape::STR_INT},
    {Code::GET_MESSAGE_PERMISSION, HostShape::STR},
    {Code::SET_MESSAGE_PERMISSION, HostShape::STR_INT},
    {Code::GET_POWER_MODE, HostShape::STR},
    {Code::GET_DEVICE_NAME, HostShape::INT_STR_BOOL},
    {Code::GET_DEVICE_ALIAS, HostShape::STR},
    {Code::SET_DEVICE_ALIAS, HostShape::STR_STR},
    {Code::GET_DEVICE_BATTERY_INFO, HostShape::STR},
    {Code::SET_DEVICE_BATTERY_INFO, HostShape::BATTERY},
    {Code::GET_PAIR_STATE, HostShape::INT_STR},
    {Code::START_PAIR, HostShape::START_PAIR},
    {Code::CANCEL_PAIRING, HostShape::INT_STR},
    {Code::IS_BONDED_FROM_LOCAL, HostShape::INT_STR},
    {Code::IS_ACL_CONNECTED, HostShape::INT_STR},
    {Code::IS_ACL_ENCRYPTED, HostShape::INT_STR},
    {Code::GET_DEVICE_CLASS, HostShape::STR},
    {Code::SET_DEVICE_PIN, HostShape::STR_STR},
    {Code::SET_DEVICE_PAIRING_CONFIRMATION, HostShape::INT_STR_BOOL},
    {Code::SET_DEVICE_PASSKEY, HostShape::INT_STR_INT_BOOL},
    {Code::PAIR_REQUEST_PEPLY, HostShape::INT_STR_BOOL},
    {Code::READ_REMOTE_RSSI_VALUE, HostShape::STR},
    {Code::GET_LOCAL_SUPPORTED_UUIDS, HostShape::NONE},
    {Code::GET_DEVICE_UUIDS, HostShape::STR},
    {Code::BT_REGISTER_BLE_ADAPTER_OBSERVER, HostShape::REMOTE_OBJ_PAIR},
    {Code::BT_DEREGISTER_BLE_ADAPTER_OBSERVER, HostShape::REMOTE_OBJ},
    {Code::BT_REGISTER_BLE_PERIPHERAL_OBSERVER, HostShape::REMOTE_OBJ_PAIR},
    {Code::BT_DEREGISTER_BLE_PERIPHERAL_OBSERVER, HostShape::REMOTE_OBJ},
    {Code::GET_LOCAL_PROFILE_UUIDS, HostShape::NONE},
    {Code::BT_SET_FAST_SCAN, HostShape::BOOL},
    {Code::GET_RANDOM_ADDRESS, HostShape::STR_INT64},
    {Code::SYNC_RANDOM_ADDRESS, HostShape::STR_STR},
    {Code::START_CREDIBLE_PAIR, HostShape::INT_STR},
    {Code::DEPRECATED_CODE_1, HostShape::NONE},
    {Code::CONNECT_ALLOWED_PROFILES, HostShape::STR},
    {Code::DISCONNECT_ALLOWED_PROFILES, HostShape::STR},
    {Code::SET_CUSTOM_TYPE, HostShape::STR_INT},
    {Code::GET_DEVICE_INFO_ID, HostShape::STR_INT},
    {Code::DEPRECATED_CODE_2, HostShape::NONE},
    {Code::SATELLITE_CONTROL, HostShape::SKIP},
    {Code::BT_REGISTER_RESOURCE_MANAGER_OBSERVER, HostShape::REMOTE_OBJ_PAIR},
    {Code::BT_DEREGISTER_RESOURCE_MANAGER_OBSERVER, HostShape::REMOTE_OBJ},
    {Code::GET_VIRTUAL_AUTO_CONN_SWITCH, HostShape::STR},
    {Code::SET_VIRTUAL_AUTO_CONN_TYPE, HostShape::STR_INT_INT},
    {Code::SET_FAST_SCAN_LEVEL, HostShape::INT},
    {Code::UPDATE_VIRTUAL_DEVICE, HostShape::INT_STR},
    {Code::BT_ENABLE_BLUETOOTH_TO_RESTRICT_MODE, HostShape::SKIP},
    {Code::CTRL_DEVICE_ACTION, HostShape::STR_U32_U32_U32},
    {Code::GET_CONNECTION_TIME, HostShape::STR},
    {Code::BT_UPDATE_CLOUD_DEVICE, HostShape::CLOUD},
    {Code::GET_CLOUD_BOND_STATE, HostShape::STR},
    {Code::GET_DEVICE_TRANSPORT, HostShape::STR},
    {Code::BT_UPDATE_REFUSE_POLICY, HostShape::INT_INT64},
    {Code::PROCESS_RANDOM_DEVICE_ID_COMMAND, HostShape::RANDOM_DEVICE_ID},
    {Code::BT_GET_CAR_KEY_DFX_DATA, HostShape::NONE},
    {Code::BT_SET_CAR_KEY_CARD_DATA, HostShape::STR_INT},
    {Code::BT_NOTIFY_DIALOG_RESULT, HostShape::U32_BOOL},
    {Code::BT_SET_CALLING_PACKAGE_NAME, HostShape::STR_STR},
    {Code::BT_GET_CONNECTED_BLE_DEVICES, HostShape::INT},
    {Code::START_REMOTE_SDP_SEARCH, HostShape::STR_STR},
    {Code::GET_REMOTE_SERVICES, HostShape::STR},
    {Code::SET_CONNECTION_PRIORITY, HostShape::STR_INT},
    {Code::IS_PROFILE_EXIST, HostShape::STR},
    {Code::GET_REAL_ADDRESS, HostShape::STR},
    {Code::GET_VIRTUAL_ADDRESS_BY_HASH, HostShape::INT_STR},
    {Code::BT_VERIFY_MULTI_PERMISSIONS, HostShape::MULTI_PERM},
    {Code::BT_UPDATE_PHONE_TYPE, HostShape::INT},
    {Code::SET_BT_CHANNEL_SCAN, HostShape::BOOL_U32},
    {Code::GET_BR_ADDRESS_BY_BLE_ADDRESS, HostShape::STR},
    {Code::GET_BLE_MAC_BY_BR_MAC, HostShape::STR},
};

std::string PickAddressVariant(FuzzedDataProvider &provider)
{
    switch (provider.ConsumeIntegral<uint8_t>() % ADDRESS_VARIANT_COUNT) {
        case 0:
            return PickAddress(provider);
        case 1:
            return "";
        default:
            return "00:00:00:00:00:00";
    }
}

int32_t PickValue(FuzzedDataProvider &provider)
{
    // Covers both valid transports/levels and out-of-range values that take the default branches.
    return provider.ConsumeIntegral<int32_t>();
}

void BuildTrustPairDevice(FuzzedDataProvider &provider, BluetoothTrustPairDevice &device)
{
    device.SetMacAddress(PickAddress(provider));
    device.SetBluetoothClass(provider.ConsumeIntegral<int32_t>());
    device.SetDeviceName(PickString(provider, MAX_STRING_LEN));
    device.SetToken(PickBytes(provider, MAX_BYTES_LEN));
    std::vector<std::string> uuids;
    uuids.push_back(PickHex(provider, UUID_STRING_LEN));
    device.SetUuid(uuids);
    device.SetSecureAdvertisingInfo(PickBytes(provider, MAX_BYTES_LEN));
    device.SetProductId(PickString(provider, MAX_STRING_LEN));
}

void BuildBatteryInfo(FuzzedDataProvider &provider, BluetoothBatteryInfo &info)
{
    info.batteryLevel_ = provider.ConsumeIntegral<int32_t>();
    info.leftEarBatteryLevel_ = provider.ConsumeIntegral<int32_t>();
    info.leftEarChargeState_ = provider.ConsumeIntegral<int32_t>();
    info.rightEarBatteryLevel_ = provider.ConsumeIntegral<int32_t>();
    info.rightEarChargeState_ = provider.ConsumeIntegral<int32_t>();
    info.boxBatteryLevel_ = provider.ConsumeIntegral<int32_t>();
    info.boxChargeState_ = provider.ConsumeIntegral<int32_t>();
}

sptr<IRemoteObject> ObserverObjectForCode(uint32_t code, HostObserverStubs &stubs)
{
    if (code == Code::BT_REGISTER_REMOTE_DEVICE_OBSERVER ||
        code == Code::BT_DEREGISTER_REMOTE_DEVICE_OBSERVER) {
        return stubs.remoteDeviceObserver->AsObject();
    }
    if (code == Code::BT_REGISTER_BLE_PERIPHERAL_OBSERVER ||
        code == Code::BT_DEREGISTER_BLE_PERIPHERAL_OBSERVER) {
        return stubs.blePeripheralObserver->AsObject();
    }
    if (code == Code::BT_REGISTER_RESOURCE_MANAGER_OBSERVER ||
        code == Code::BT_DEREGISTER_RESOURCE_MANAGER_OBSERVER) {
        return stubs.resourceManagerObserver->AsObject();
    }
    return stubs.hostObserver->AsObject();
}

uint32_t DeregisterCodeForRegister(uint32_t code)
{
    switch (code) {
        case Code::BT_REGISTER_OBSERVER:
            return Code::BT_DEREGISTER_OBSERVER;
        case Code::BT_REGISTER_REMOTE_DEVICE_OBSERVER:
            return Code::BT_DEREGISTER_REMOTE_DEVICE_OBSERVER;
        case Code::BT_REGISTER_BLE_ADAPTER_OBSERVER:
            return Code::BT_DEREGISTER_BLE_ADAPTER_OBSERVER;
        case Code::BT_REGISTER_BLE_PERIPHERAL_OBSERVER:
            return Code::BT_DEREGISTER_BLE_PERIPHERAL_OBSERVER;
        default:
            return Code::BT_DEREGISTER_RESOURCE_MANAGER_OBSERVER;
    }
}

// Two-string shape: the first string depends on the interface code.
bool WriteHostStrStrPayload(uint32_t code, FuzzedDataProvider &provider, MessageParcel &datas)
{
    std::string first;
    if (code == Code::SET_DEVICE_ALIAS || code == Code::SET_DEVICE_PIN ||
        code == Code::BT_SET_CALLING_PACKAGE_NAME || code == Code::SYNC_RANDOM_ADDRESS) {
        first = PickAddressVariant(provider);
    } else if (code == Code::START_REMOTE_SDP_SEARCH) {
        first = PickAddress(provider);
    } else {
        first = PickString(provider, MAX_STRING_LEN);
    }
    std::string second = (code == Code::START_REMOTE_SDP_SEARCH) ? PickUuidString(provider)
        : PickString(provider, MAX_STRING_LEN);
    return datas.WriteString(first) && datas.WriteString(second);
}

// Shapes 0..7: scalar strings / ints.
bool WriteHostPayloadAlpha(HostShape shape, uint32_t code, FuzzedDataProvider &provider, MessageParcel &datas)
{
    switch (shape) {
        case HostShape::NONE:
            return true;
        case HostShape::STR:
            return datas.WriteString(PickAddressVariant(provider));
        case HostShape::STR_STR:
            return WriteHostStrStrPayload(code, provider, datas);
        case HostShape::STR_INT:
            return datas.WriteString(PickAddressVariant(provider)) && datas.WriteInt32(PickValue(provider));
        case HostShape::STR_INT_INT:
            return datas.WriteString(PickAddressVariant(provider)) && datas.WriteInt32(PickValue(provider)) &&
                datas.WriteInt32(PickValue(provider));
        case HostShape::INT:
            return datas.WriteInt32(PickValue(provider));
        case HostShape::INT_INT:
            return datas.WriteInt32(PickValue(provider)) && datas.WriteInt32(PickValue(provider));
        case HostShape::INT_INT64:
            return datas.WriteInt32(PickValue(provider)) && datas.WriteInt32(PickValue(provider)) &&
                datas.WriteInt64(provider.ConsumeIntegral<int64_t>());
        default:
            return false;
    }
}

// Shapes 8..16: int/string/bool mixes and the remote-object shape.
bool WriteHostPayloadBeta(HostShape shape, uint32_t code, FuzzedDataProvider &provider, HostObserverStubs &stubs,
    MessageParcel &datas)
{
    switch (shape) {
        case HostShape::INT_STR: {
            // GET_VIRTUAL_ADDRESS_BY_HASH only accepts SHA256 (0) in the stub/server.
            int32_t first = (code == Code::GET_VIRTUAL_ADDRESS_BY_HASH) ? HASH_ALGORITHM_SHA256
                                                                        : PickValue(provider);
            std::string second = (code == Code::GET_VIRTUAL_ADDRESS_BY_HASH) ? PickHex(provider, HASH_HEX_LEN)
                : PickAddressVariant(provider);
            return datas.WriteInt32(first) && datas.WriteString(second);
        }
        case HostShape::INT_STR_BOOL:
            return datas.WriteInt32(PickValue(provider)) && datas.WriteString(PickAddressVariant(provider)) &&
                datas.WriteBool(provider.ConsumeBool());
        case HostShape::INT_STR_INT_BOOL:
            return datas.WriteInt32(PickValue(provider)) && datas.WriteString(PickAddressVariant(provider)) &&
                datas.WriteInt32(PickValue(provider)) && datas.WriteBool(provider.ConsumeBool());
        case HostShape::BOOL:
            return datas.WriteBool(provider.ConsumeBool());
        case HostShape::BOOL_STR:
            return datas.WriteBool(provider.ConsumeBool()) && datas.WriteString(PickAddressVariant(provider));
        case HostShape::BOOL_U32:
            return datas.WriteBool(provider.ConsumeBool()) &&
                datas.WriteUint32(provider.ConsumeIntegral<uint32_t>());
        case HostShape::U32_BOOL:
            return datas.WriteUint32(provider.ConsumeIntegral<uint32_t>()) &&
                datas.WriteBool(provider.ConsumeBool());
        case HostShape::INT_REMOTE:
            return datas.WriteInt32(PickValue(provider)) &&
                datas.WriteRemoteObject(stubs.oobObserver->AsObject());
        case HostShape::STR_INT64:
            return datas.WriteString(PickAddressVariant(provider)) &&
                datas.WriteUint64(provider.ConsumeIntegral<uint64_t>());
        default:
            return false;
    }
}

// Shapes 17..20: single parcelable shapes.
bool WriteHostPayloadGamma(HostShape shape, FuzzedDataProvider &provider, MessageParcel &datas)
{
    switch (shape) {
        case HostShape::STR_U32_U32_U32:
            return datas.WriteString(PickAddress(provider)) &&
                datas.WriteUint32(provider.ConsumeIntegral<uint32_t>()) &&
                datas.WriteUint32(provider.ConsumeIntegral<uint32_t>()) &&
                datas.WriteUint32(provider.ConsumeIntegral<uint32_t>());
        case HostShape::START_PAIR: {
            BluetoothRawAddress device(PickAddressType(provider), PickAddress(provider));
            BluetoothOobData oobData;
            BuildOobData(provider, oobData);
            return datas.WriteInt32(PickValue(provider)) && datas.WriteParcelable(&device) &&
                datas.WriteParcelable(&oobData);
        }
        case HostShape::REMOVE_PAIR: {
            BluetoothRawAddress device(PickAddressType(provider), PickAddress(provider));
            return datas.WriteInt32(PickValue(provider)) && datas.WriteParcelable(&device);
        }
        case HostShape::CLOUD: {
            int32_t size = static_cast<int32_t>(provider.ConsumeIntegral<uint8_t>() % (MAX_CLOUD_DEVICES + 1));
            if (!datas.WriteInt32(size)) {
                return false;
            }
            for (int32_t i = 0; i < size; i++) {
                BluetoothTrustPairDevice device;
                BuildTrustPairDevice(provider, device);
                if (!datas.WriteParcelable(&device)) {
                    return false;
                }
            }
            return true;
        }
        default:
            return false;
    }
}

// Shapes 21..23: collection shapes.
bool WriteHostPayloadDelta(HostShape shape, FuzzedDataProvider &provider, MessageParcel &datas)
{
    switch (shape) {
        case HostShape::BATTERY: {
            BluetoothBatteryInfo info;
            BuildBatteryInfo(provider, info);
            return datas.WriteString(PickAddressVariant(provider)) && datas.WriteParcelable(&info);
        }
        case HostShape::MULTI_PERM: {
            int32_t size = static_cast<int32_t>(provider.ConsumeIntegral<uint8_t>() % MAX_MULTI_PERM);
            if (!datas.WriteBool(provider.ConsumeBool()) || !datas.WriteInt32(size)) {
                return false;
            }
            for (int32_t i = 0; i < size; i++) {
                if (!datas.WriteString(PickString(provider, MAX_STRING_LEN))) {
                    return false;
                }
            }
            return true;
        }
        case HostShape::RANDOM_DEVICE_ID: {
            uint32_t size = 1 + static_cast<uint32_t>(provider.ConsumeIntegral<uint8_t>() % MAX_CLOUD_DEVICES);
            if (!datas.WriteInt32(RANDOM_DEVICE_ID_COMMAND_IS_VALID) || !datas.WriteUint32(size)) {
                return false;
            }
            for (uint32_t i = 0; i < size; i++) {
                if (!datas.WriteString(PickAddress(provider))) {
                    return false;
                }
            }
            return true;
        }
        default:
            return false;
    }
}

bool WriteHostPayload(HostShape shape, uint32_t code, FuzzedDataProvider &provider, HostObserverStubs &stubs,
    MessageParcel &datas)
{
    if (shape <= HostShape::INT_INT64) {
        return WriteHostPayloadAlpha(shape, code, provider, datas);
    }
    if (shape <= HostShape::STR_INT64) {
        return WriteHostPayloadBeta(shape, code, provider, stubs, datas);
    }
    if (shape <= HostShape::CLOUD) {
        return WriteHostPayloadGamma(shape, provider, datas);
    }
    return WriteHostPayloadDelta(shape, provider, datas);
}

void RunHostMatrixCode(const HostCodeSpec &spec, FuzzedDataProvider &provider, HostObserverStubs &stubs)
{
    if (spec.shape == HostShape::SKIP) {
        return;
    }
    if (spec.shape == HostShape::REMOTE_OBJ_PAIR) {
        RegisterAndDeregister(spec.code, DeregisterCodeForRegister(spec.code), ObserverObjectForCode(spec.code, stubs));
        return;
    }
    MessageParcel datas;
    datas.WriteInterfaceToken(BluetoothHostStub::GetDescriptor());
    if (spec.shape == HostShape::REMOTE_OBJ) {
        if (!datas.WriteRemoteObject(ObserverObjectForCode(spec.code, stubs))) {
            return;
        }
    } else if (!WriteHostPayload(spec.shape, spec.code, provider, stubs, datas)) {
        return;
    }
    MessageParcel reply;
    MessageOption option;
    BluetoothHostServer::GetInstance()->OnRemoteRequest(spec.code, datas, reply, option);
}

void FuzzHostMatrix(const uint8_t *data, size_t size)
{
    LogAdapterProbeOnce();
    uint32_t skippedCodes = 0;
    HostObserverStubs stubs;
    for (const auto &spec : HOST_CODE_SPECS) {
        if (spec.shape == HostShape::SKIP) {
            skippedCodes++;
            continue;
        }
        // One provider per code: integrals are consumed from the tail and strings from the head, so every
        // code sees the whole input instead of the leftovers of the previous code's payload. The stub
        // objects are reused; each observer code registers and deregisters the same object in one call.
        FuzzedDataProvider provider(data, size);
        RunHostMatrixCode(spec, provider, stubs);
    }
    HILOGI("host matrix done, skipped destructive codes: %{public}u", skippedCodes);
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

void FuzzHostFullMatrix(const uint8_t *data, size_t size)
{
    if (data == nullptr) {
        return;
    }
    FuzzHostMatrix(data, size);
}
} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS
