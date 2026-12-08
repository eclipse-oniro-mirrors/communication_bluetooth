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

#include "inner_api_fuzz_utils.h"

#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <utility>

#include "bluetooth_errorcode.h"
#include "bluetooth_log.h"
#include "message_option.h"
#include "message_parcel.h"
#include "safe_map.h"

// 本 TU 依赖 BUILD.gn 的目标级 -Dprivate=public 访问 profileRemoteMap_；所有头文件都在该宏下编译。
#include "bluetooth_profile_manager.h"
#include "i_bluetooth_a2dp_sink.h"
#include "i_bluetooth_a2dp_src.h"
#include "i_bluetooth_audio_manager.h"
#include "i_bluetooth_avrcp_ct.h"
#include "i_bluetooth_avrcp_tg.h"
#include "i_bluetooth_ble_advertiser.h"
#include "i_bluetooth_ble_central_manager.h"
#include "i_bluetooth_gatt_client.h"
#include "i_bluetooth_gatt_client_callback.h"
#include "i_bluetooth_gatt_server.h"
#include "i_bluetooth_hfp_ag.h"
#include "i_bluetooth_hfp_hf.h"
#include "i_bluetooth_hid_device.h"
#include "i_bluetooth_hid_host.h"
#include "i_bluetooth_host.h"
#include "i_bluetooth_map_mse.h"
#include "i_bluetooth_opp.h"
#include "i_bluetooth_pan.h"
#include "i_bluetooth_pbap_pse.h"
#include "i_bluetooth_socket.h"

#include "bluetooth_a2dp_sink_proxy.h"
#include "bluetooth_a2dp_src_proxy.h"
#include "bluetooth_audio_manager_proxy.h"
#include "bluetooth_avrcp_ct_proxy.h"
#include "bluetooth_avrcp_tg_proxy.h"
#include "bluetooth_ble_advertiser_proxy.h"
#include "bluetooth_ble_central_manager_proxy.h"
#include "bluetooth_gatt_client_proxy.h"
#include "bluetooth_gatt_server_proxy.h"
#include "bluetooth_hfp_ag_proxy.h"
#include "bluetooth_hfp_hf_proxy.h"
#include "bluetooth_hid_device_proxy.h"
#include "bluetooth_hid_host_proxy.h"
#include "bluetooth_host_proxy.h"
#include "bluetooth_map_mse_proxy.h"
#include "bluetooth_opp_proxy.h"
#include "bluetooth_pan_proxy.h"
#include "bluetooth_pbap_pse_proxy.h"
#include "bluetooth_socket_proxy.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {

namespace {
enum AddressShape : int32_t {
    ADDR_VALID = 0,
    ADDR_EMPTY,
    ADDR_MALFORMED,
    ADDR_TRUNCATED,
    ADDR_SHAPE_TOTAL,
};

enum UuidShape : int32_t {
    UUID_16BIT = 0,
    UUID_32BIT,
    UUID_128BIT,
    UUID_INVALID,
    UUID_SHAPE_TOTAL,
};

enum BoundaryShape : int32_t {
    BOUNDARY_ZERO = 0,
    BOUNDARY_ONE,
    BOUNDARY_MAX_HANDLE,
    BOUNDARY_PARAM_MAX,
    BOUNDARY_NEGATIVE,
    BOUNDARY_SHAPE_TOTAL,
};

constexpr int32_t FUZZ_NEGATIVE_ONE = -1;
constexpr uint32_t FUZZ_MALFORMED_ADDR_LEN = 5;
constexpr const char *FUZZ_UUID_PREFIX = "0000";

// 每个 Proxy 类型显式注册一次：保证 iface_cast 的 proxy 分支能找到创建器。
BrokerDelegator<BluetoothHostProxy> g_hostDelegator;
BrokerDelegator<BluetoothAvrcpCtProxy> g_avrcpCtDelegator;
BrokerDelegator<BluetoothAvrcpTgProxy> g_avrcpTgDelegator;
BrokerDelegator<BluetoothGattClientProxy> g_gattClientDelegator;
BrokerDelegator<BluetoothGattServerProxy> g_gattServerDelegator;
BrokerDelegator<BluetoothBleCentralManagerProxy> g_bleCentralDelegator;
BrokerDelegator<BluetoothBleAdvertiserProxy> g_bleAdvertiserDelegator;
BrokerDelegator<BluetoothSocketProxy> g_socketDelegator;
BrokerDelegator<BluetoothA2dpSrcProxy> g_a2dpSrcDelegator;
BrokerDelegator<BluetoothA2dpSinkProxy> g_a2dpSinkDelegator;
BrokerDelegator<BluetoothHfpHfProxy> g_hfpHfDelegator;
BrokerDelegator<BluetoothHfpAgProxy> g_hfpAgDelegator;
BrokerDelegator<BluetoothHidDeviceProxy> g_hidDeviceDelegator;
BrokerDelegator<BluetoothHidHostProxy> g_hidHostDelegator;
BrokerDelegator<BluetoothOppProxy> g_oppDelegator;
BrokerDelegator<BluetoothPanProxy> g_panDelegator;
BrokerDelegator<BluetoothPbapPseProxy> g_pbapPseDelegator;
BrokerDelegator<BluetoothMapMseProxy> g_mapMseDelegator;
BrokerDelegator<BluetoothAudioManagerProxy> g_audioManagerDelegator;

sptr<FuzzRemoteObject> g_hostRemote;
std::map<std::string, sptr<FuzzRemoteObject>> g_profileRemotes;
std::mutex g_remoteInitMutex;

void AddFake(const std::string &name, const std::u16string &descriptor, FuzzRemoteKind kind)
{
    sptr<FuzzRemoteObject> remote = new (std::nothrow) FuzzRemoteObject(descriptor, kind);
    if (remote == nullptr) {
        return;
    }
    g_profileRemotes[name] = remote;
}

void BuildFakeRemotes()
{
    g_hostRemote = new (std::nothrow) FuzzRemoteObject(IBluetoothHost::GetDescriptor(), REMOTE_HOST);
    if (g_hostRemote == nullptr) {
        return;
    }
    g_hostRemote->SetBtState(FUZZ_BT_STATE_ON);
    AddFake(PROFILE_GATT_CLIENT, IBluetoothGattClient::GetDescriptor(), REMOTE_GATT_CLIENT);
    AddFake(PROFILE_GATT_SERVER, IBluetoothGattServer::GetDescriptor(), REMOTE_GATT_SERVER);
    AddFake(PROFILE_AVRCP_CT, IBluetoothAvrcpCt::GetDescriptor(), REMOTE_GENERIC);
    AddFake(PROFILE_AVRCP_TG, IBluetoothAvrcpTg::GetDescriptor(), REMOTE_GENERIC);
    AddFake(BLE_CENTRAL_MANAGER_SERVER, IBluetoothBleCentralManager::GetDescriptor(), REMOTE_BLE_CENTRAL);
    AddFake(BLE_ADVERTISER_SERVER, IBluetoothBleAdvertiser::GetDescriptor(), REMOTE_BLE_ADVERTISER);
    AddFake(PROFILE_SOCKET, IBluetoothSocket::GetDescriptor(), REMOTE_GENERIC);
    AddFake(PROFILE_A2DP_SRC, IBluetoothA2dpSrc::GetDescriptor(), REMOTE_GENERIC);
    AddFake(PROFILE_A2DP_SINK, IBluetoothA2dpSink::GetDescriptor(), REMOTE_GENERIC);
    AddFake(PROFILE_HFP_HF, IBluetoothHfpHf::GetDescriptor(), REMOTE_GENERIC);
    AddFake(PROFILE_HFP_AG, IBluetoothHfpAg::GetDescriptor(), REMOTE_GENERIC);
    AddFake(PROFILE_HID_DEVICE_SERVER, IBluetoothHidDevice::GetDescriptor(), REMOTE_GENERIC);
    AddFake(PROFILE_HID_HOST_SERVER, IBluetoothHidHost::GetDescriptor(), REMOTE_GENERIC);
    AddFake(PROFILE_OPP_SERVER, IBluetoothOpp::GetDescriptor(), REMOTE_GENERIC);
    AddFake(PROFILE_PAN_SERVER, IBluetoothPan::GetDescriptor(), REMOTE_GENERIC);
    AddFake(PROFILE_PBAP_PSE, IBluetoothPbapPse::GetDescriptor(), REMOTE_GENERIC);
    AddFake(PROFILE_MAP_MSE, IBluetoothMapMse::GetDescriptor(), REMOTE_GENERIC);
    AddFake(PROFILE_AUDIO_MANAGER, IBluetoothAudioManager::GetDescriptor(), REMOTE_GENERIC);
}

void BuildProfileNameTable()
{
    if (g_hostRemote == nullptr) {
        return;
    }
    for (const auto &entry : g_profileRemotes) {
        g_hostRemote->AddProfileRemote(entry.first, entry.second);
    }
}
} // namespace

FuzzRemoteObject::FuzzRemoteObject(const std::u16string &descriptor, FuzzRemoteKind kind)
    : IPCObjectStub(descriptor), kind_(kind)
{}

bool FuzzRemoteObject::IsProxyObject() const
{
    // 走 BrokerRegistration 的 proxy 分支，让真实 Proxy 类包住本对象。
    return true;
}

void FuzzRemoteObject::SetBtState(int32_t state)
{
    btState_ = state;
}

void FuzzRemoteObject::AddProfileRemote(const std::string &name, const sptr<IRemoteObject> &remote)
{
    profileRemotes_[name] = remote;
}

int FuzzRemoteObject::OnRemoteRequest(uint32_t code, MessageParcel &data, MessageParcel &reply,
    MessageOption &)
{
    switch (kind_) {
        case REMOTE_HOST:
            return ReplyHost(code, data, reply);
        case REMOTE_GATT_CLIENT:
            return ReplyGattClient(code, data, reply);
        case REMOTE_GATT_SERVER:
            return ReplyGattServer(code, reply);
        case REMOTE_BLE_CENTRAL:
            return ReplyBleCentral(code, reply);
        case REMOTE_BLE_ADVERTISER:
            return ReplyBleAdvertiser(code, reply);
        default:
            return ReplyDefault(reply);
    }
}

int FuzzRemoteObject::ReplyDefault(MessageParcel &reply)
{
    // 256 字节零：int32 error=0 + 全零出参，兼容 Int32/Bool/String/Vector/Parcelable 读取。
    for (size_t i = 0; i < FUZZ_REPLY_ZERO_INTS; i++) {
        if (!reply.WriteInt32(0)) {
            return BT_ERR_IPC_TRANS_FAILED;
        }
    }
    return BT_NO_ERROR;
}

sptr<IRemoteObject> FuzzRemoteObject::FindProfileRemote(MessageParcel &data)
{
    std::u16string token = data.ReadInterfaceToken();
    UseResult(static_cast<int64_t>(token.size()));
    std::string name;
    if (!data.ReadString(name)) {
        return nullptr;
    }
    auto it = profileRemotes_.find(name);
    if (it == profileRemotes_.end()) {
        return nullptr;
    }
    return it->second;
}

int FuzzRemoteObject::ReplyHost(uint32_t code, MessageParcel &data, MessageParcel &reply)
{
    switch (code) {
        case BluetoothHostInterfaceCode::BT_GETSTATE:
        case BluetoothHostInterfaceCode::BT_GET_BT_STATE: {
            if (reply.WriteInt32(BT_NO_ERROR) && reply.WriteInt32(btState_)) {
                return BT_NO_ERROR;
            }
            return BT_ERR_IPC_TRANS_FAILED;
        }
        case BluetoothHostInterfaceCode::BT_GETPROFILE:
        case BluetoothHostInterfaceCode::BT_GET_BLE: {
            sptr<IRemoteObject> remote = FindProfileRemote(data);
            if (remote != nullptr && !reply.WriteRemoteObject(remote)) {
                return BT_ERR_IPC_TRANS_FAILED;
            }
            return BT_NO_ERROR;
        }
        case BluetoothHostInterfaceCode::BT_ENABLE:
        case BluetoothHostInterfaceCode::BT_DISABLE:
        case BluetoothHostInterfaceCode::BT_ENABLE_BLE:
        case BluetoothHostInterfaceCode::BT_DISABLE_BLE:
        case BluetoothHostInterfaceCode::BT_ENABLE_BLUETOOTH_TO_RESTRICT_MODE:
            // 返回非 0：避免 BluetoothSwitchModule 留下 10s 超时任务，也避免走真实开关流程。
            return reply.WriteInt32(BT_ERR_INTERNAL_ERROR) ? BT_NO_ERROR : BT_ERR_IPC_TRANS_FAILED;
        case BluetoothHostInterfaceCode::BT_GET_BLE_MAX_ADVERTISING_DATALENGTH:
            return reply.WriteInt32(FUZZ_MAX_ADV_DATA_LEN) ? BT_NO_ERROR : BT_ERR_IPC_TRANS_FAILED;
        case BluetoothHostInterfaceCode::GET_DEVICE_TYPE:
            return reply.WriteInt32(0) ? BT_NO_ERROR : BT_ERR_IPC_TRANS_FAILED;
        default:
            return ReplyDefault(reply);
    }
}

int FuzzRemoteObject::ReplyGattClient(uint32_t code, MessageParcel &data, MessageParcel &reply)
{
    if (code == BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_REGISTER_APP) {
        std::u16string token = data.ReadInterfaceToken();
        UseResult(static_cast<int64_t>(token.size()));
        gattClientCallback_ = data.ReadRemoteObject();
        if (reply.WriteInt32(BT_NO_ERROR) && reply.WriteInt32(FUZZ_APP_ID)) {
            return BT_NO_ERROR;
        }
        return BT_ERR_IPC_TRANS_FAILED;
    }
    return ReplyDefault(reply);
}

int FuzzRemoteObject::ReplyGattServer(uint32_t code, MessageParcel &reply)
{
    if (code == BluetoothGattServerInterfaceCode::GATT_SERVER_REGISTER) {
        return reply.WriteInt32(FUZZ_APP_ID) ? BT_NO_ERROR : BT_ERR_IPC_TRANS_FAILED;
    }
    return ReplyDefault(reply);
}

int FuzzRemoteObject::ReplyBleCentral(uint32_t code, MessageParcel &reply)
{
    if (code == BluetoothBleCentralManagerInterfaceCode::BLE_REGISTER_BLE_CENTRAL_MANAGER_CALLBACK) {
        return reply.WriteInt32(FUZZ_APP_ID) ? BT_NO_ERROR : BT_ERR_IPC_TRANS_FAILED;
    }
    return ReplyDefault(reply);
}

int FuzzRemoteObject::ReplyBleAdvertiser(uint32_t code, MessageParcel &reply)
{
    if (code == BluetoothBleAdvertiserInterfaceCode::BLE_GET_ADVERTISER_HANDLE) {
        if (reply.WriteInt32(BT_NO_ERROR) && reply.WriteInt32(FUZZ_APP_ID)) {
            return BT_NO_ERROR;
        }
        return BT_ERR_IPC_TRANS_FAILED;
    }
    return ReplyDefault(reply);
}

void SeedFakeRemotes()
{
    std::lock_guard<std::mutex> lock(g_remoteInitMutex);
    BluetoothProfileManager &manager = BluetoothProfileManager::GetInstance();
    if (g_hostRemote == nullptr) {
        // 只做一次：退订真实 SA 状态回调，避免 OnRemoveSystemAbility 清掉假 remote 表。
        manager.UnSubScribeBluetoothSystemAbility();
        BuildFakeRemotes();
        BuildProfileNameTable();
    }
    ResetFakeRemotes();
}

void ResetFakeRemotes()
{
    BluetoothProfileManager &manager = BluetoothProfileManager::GetInstance();
    manager.profileRemoteMap_.Clear();
    manager.isNeedCheckBluetoothServiceOn_ = false;
    manager.isBluetoothServiceOn_ = true;
    if (g_hostRemote == nullptr) {
        return;
    }
    UseResult(manager.profileRemoteMap_.Insert(BLUETOOTH_HOST, g_hostRemote));
    for (const auto &entry : g_profileRemotes) {
        UseResult(manager.profileRemoteMap_.Insert(entry.first, entry.second));
    }
}

void SetFakeBtState(int32_t state)
{
    if (g_hostRemote != nullptr) {
        g_hostRemote->SetBtState(state);
    }
}

void FuzzRemoteObject::TriggerGattCallback(uint32_t code, MessageParcel &data)
{
    if (gattClientCallback_ == nullptr) {
        return;
    }
    MessageParcel reply;
    MessageOption option = {MessageOption::TF_SYNC};
    UseResult(gattClientCallback_->SendRequest(code, data, reply, option));
}

void TriggerGattClientConnected()
{
    auto it = g_profileRemotes.find(PROFILE_GATT_CLIENT);
    if (it == g_profileRemotes.end() || it->second == nullptr) {
        return;
    }
    MessageParcel data;
    if (!data.WriteInterfaceToken(IBluetoothGattClientCallback::GetDescriptor()) ||
        !data.WriteInt32(0) || !data.WriteInt32(static_cast<int32_t>(BTConnectState::CONNECTED)) ||
        !data.WriteInt32(0) || !data.WriteString("")) {
        return;
    }
    it->second->TriggerGattCallback(
        BluetoothGattClientCallbackInterfaceCode::BT_GATT_CLIENT_CALLBACK_CONNECT_STATE_CHANGE, data);
}

void TriggerGattClientServicesDiscovered()
{
    auto it = g_profileRemotes.find(PROFILE_GATT_CLIENT);
    if (it == g_profileRemotes.end() || it->second == nullptr) {
        return;
    }
    MessageParcel data;
    if (!data.WriteInterfaceToken(IBluetoothGattClientCallback::GetDescriptor()) ||
        !data.WriteInt32(0)) {
        return;
    }
    it->second->TriggerGattCallback(
        BluetoothGattClientCallbackInterfaceCode::BT_GATT_CLIENT_CALLBACK_SERVICES_DISCOVER, data);
}

std::string ConsumeAddress(FuzzedDataProvider &provider)
{
    const std::string validAddr = "00:11:22:33:44:55";
    int32_t shape = provider.ConsumeIntegralInRange<int32_t>(0, ADDR_SHAPE_TOTAL - 1);
    switch (static_cast<AddressShape>(shape)) {
        case ADDR_VALID:
            return validAddr;
        case ADDR_EMPTY:
            return std::string();
        case ADDR_MALFORMED:
            return provider.ConsumeRandomLengthString(FUZZ_MALFORMED_ADDR_LEN);
        default:
            return validAddr.substr(0, FUZZ_ADDRESS_LEN - 1);
    }
}

std::string ConsumeHexString(FuzzedDataProvider &provider, size_t length)
{
    constexpr const char *HEX_DIGITS = "0123456789ABCDEF";
    constexpr int32_t HEX_DIGIT_MAX = 15;
    std::string text;
    text.reserve(length);
    for (size_t i = 0; i < length; i++) {
        text.push_back(HEX_DIGITS[provider.ConsumeIntegralInRange<int32_t>(0, HEX_DIGIT_MAX)]);
    }
    return text;
}

std::string ConsumeUuidString(FuzzedDataProvider &provider)
{
    constexpr const char *UUID_TAIL = "-0000-1000-8000-00805F9B34FB";
    constexpr const char *DASH = "-";
    constexpr size_t UUID_LAST_GROUP_LEN = 12;
    int32_t shape = provider.ConsumeIntegralInRange<int32_t>(0, UUID_SHAPE_TOTAL - 1);
    switch (static_cast<UuidShape>(shape)) {
        case UUID_16BIT:
            return FUZZ_UUID_PREFIX + ConsumeHexString(provider, FUZZ_UUID16_LEN) + UUID_TAIL;
        case UUID_32BIT:
            return ConsumeHexString(provider, FUZZ_UUID32_LEN) + UUID_TAIL;
        case UUID_128BIT:
            return ConsumeHexString(provider, FUZZ_UUID32_LEN) + DASH +
                ConsumeHexString(provider, FUZZ_UUID16_LEN) + DASH +
                ConsumeHexString(provider, FUZZ_UUID16_LEN) + DASH +
                ConsumeHexString(provider, FUZZ_UUID16_LEN) + DASH +
                ConsumeHexString(provider, UUID_LAST_GROUP_LEN);
        default:
            return provider.ConsumeRandomLengthString(FUZZ_UUID128_LEN);
    }
}

int32_t ConsumeBoundaryInt(FuzzedDataProvider &provider, int32_t maxValue)
{
    int32_t shape = provider.ConsumeIntegralInRange<int32_t>(0, BOUNDARY_SHAPE_TOTAL - 1);
    switch (static_cast<BoundaryShape>(shape)) {
        case BOUNDARY_ZERO:
            return 0;
        case BOUNDARY_ONE:
            return 1;
        case BOUNDARY_MAX_HANDLE:
            return FUZZ_HANDLE_MAX;
        case BOUNDARY_PARAM_MAX:
            return maxValue;
        default:
            return FUZZ_NEGATIVE_ONE;
    }
}

static volatile int64_t g_fuzzResult = 0;

void UseResult(int64_t value)
{
    g_fuzzResult ^= value;
}

std::vector<uint8_t> ConsumeBytes(FuzzedDataProvider &provider)
{
    size_t length = provider.ConsumeIntegralInRange<size_t>(0, FUZZ_MAX_BYTES_LEN);
    return provider.ConsumeBytes<uint8_t>(length);
}

} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS
