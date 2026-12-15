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

#include "hostproxy_fuzzer.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "bluetooth_ble_peripheral_observer_stub.h"
#include "bluetooth_device_battery_info.h"
#include "bluetooth_host_observer_stub.h"
#include "bluetooth_host_proxy.h"
#include "bluetooth_oob_data_parcel.h"
#include "bluetooth_oob_observer_stub.h"
#include "bluetooth_remote_device_info.h"
#include "bluetooth_remote_device_observer_stub.h"
#include "bluetooth_resource_manager_observer_stub.h"
#include "bluetooth_sensing_info.h"
#include "bluetooth_trust_pair_device.h"
#include "bt_uuid.h"
#include "../ipc_proxy_fuzz_utils.h"
#include "../../bt_utils/fuzztest_utils.h"
#include "fuzzer/FuzzedDataProvider.h"

namespace OHOS {
namespace Bluetooth {
namespace {
constexpr uint32_t HOST_OBSERVER_CODES[] = {
    static_cast<uint32_t>(BluetoothHostObserverInterfaceCode::BT_HOST_OBSERVER_STATE_CHANGE),
    static_cast<uint32_t>(BluetoothHostObserverInterfaceCode::BT_HOST_OBSERVER_DISCOVERY_STATE_CHANGE),
    static_cast<uint32_t>(BluetoothHostObserverInterfaceCode::BT_HOST_OBSERVER_DISCOVERY_RESULT),
    static_cast<uint32_t>(BluetoothHostObserverInterfaceCode::BT_HOST_OBSERVER_PAIR_REQUESTED),
    static_cast<uint32_t>(BluetoothHostObserverInterfaceCode::BT_HOST_OBSERVER_PAIR_CONFIRMED),
    static_cast<uint32_t>(BluetoothHostObserverInterfaceCode::BT_HOST_OBSERVER_SCAN_MODE_CHANGED),
    static_cast<uint32_t>(BluetoothHostObserverInterfaceCode::BT_HOST_OBSERVER_DEVICE_NAME_CHANGED),
    static_cast<uint32_t>(BluetoothHostObserverInterfaceCode::BT_HOST_OBSERVER_DEVICE_ADDR_CHANGED),
    static_cast<uint32_t>(BluetoothHostObserverInterfaceCode::BT_HOST_OBSERVER_STATE_CHANGE_V2),
    static_cast<uint32_t>(BluetoothHostObserverInterfaceCode::BT_HOST_OBSERVER_SWITCH_ACTION_TRANSFER),
    static_cast<uint32_t>(BluetoothHostObserverInterfaceCode::BT_HOST_OBSERVER_REFUSE_POLICY_CHANGE),
};
constexpr uint32_t REMOTE_DEVICE_OBSERVER_CODES[] = {
    static_cast<uint32_t>(BluetoothRemoteDeviceObserverInterfaceCode::BT_REMOTE_DEVICE_OBSERVER_ACL_STATE),
    static_cast<uint32_t>(BluetoothRemoteDeviceObserverInterfaceCode::BT_REMOTE_DEVICE_OBSERVER_PAIR_STATUS),
    static_cast<uint32_t>(BluetoothRemoteDeviceObserverInterfaceCode::BT_REMOTE_DEVICE_OBSERVER_REMOTE_UUID),
    static_cast<uint32_t>(BluetoothRemoteDeviceObserverInterfaceCode::BT_REMOTE_DEVICE_OBSERVER_REMOTE_NAME),
    static_cast<uint32_t>(BluetoothRemoteDeviceObserverInterfaceCode::BT_REMOTE_DEVICE_OBSERVER_REMOTE_ALIAS),
    static_cast<uint32_t>(BluetoothRemoteDeviceObserverInterfaceCode::BT_REMOTE_DEVICE_OBSERVER_REMOTE_COD),
    static_cast<uint32_t>(BluetoothRemoteDeviceObserverInterfaceCode::BT_REMOTE_DEVICE_OBSERVER_REMOTE_BATTERY_LEVEL),
    static_cast<uint32_t>(
        BluetoothRemoteDeviceObserverInterfaceCode::BT_REMOTE_DEVICE_OBSERVER_REMOTE_BATTERY_INFO_REPORT),
};
constexpr uint32_t OOB_OBSERVER_CODES[] = {
    static_cast<uint32_t>(BluetoothOobObserverInterfaceCode::BT_OOB_OBSERVER_GENERATE_LOCAL_OOB_DATA),
};
constexpr uint32_t PERIPHERAL_OBSERVER_CODES[] = {
    static_cast<uint32_t>(BluetoothBlePeripheralObserverInterfaceCode::BLE_ON_READ_REMOTE_RSSI_EVENT),
    static_cast<uint32_t>(BluetoothBlePeripheralObserverInterfaceCode::BLE_PAIR_STATUS_CHANGED),
    static_cast<uint32_t>(BluetoothBlePeripheralObserverInterfaceCode::BLE_ACL_STATE_CHANGED),
};
constexpr uint32_t RESOURCE_OBSERVER_CODES[] = {
    static_cast<uint32_t>(BluetoothResourceManagerObserverInterfaceCode::SENSING_STATE_CHANGED),
    static_cast<uint32_t>(BluetoothResourceManagerObserverInterfaceCode::BLUETOOTH_RESOURCE_DECISION),
};

// Empty interface implementations: the proxies only forward AsObject() over IPC; callbacks never fire here.
class HostObserverNoop : public BluetoothHostObserverStub {
public:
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

class OobObserverNoop : public BluetoothOobObserverStub {
public:
    void OnGenerateLocalOobData(int32_t, const BluetoothOobData &) override {}
};

class RemoteDeviceObserverNoop : public BluetoothRemoteDeviceObserverstub {
public:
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

class PeripheralObserverNoop : public BluetoothBlePeripheralObserverStub {
public:
    void OnReadRemoteRssiEvent(const BluetoothRawAddress &, int, int) override {}
    void OnPairStatusChanged(const int32_t, const BluetoothRawAddress &, int, int, const std::string &) override {}
    void OnAclStateChanged(const BluetoothRawAddress &, int, unsigned int) override {}
};

class ResourceObserverNoop : public BluetoothResourceManagerObserverStub {
public:
    void OnSensingStateChanged(uint8_t, const BluetoothSensingInfo &) override {}
    void OnBluetoothResourceDecision(uint8_t, const BluetoothSensingInfo &, uint32_t &) override {}
};

struct HostArgs {
    std::string address;
    std::string text;
    std::string outText;
    std::vector<std::string> textList;
    std::vector<uint32_t> u32List;
    std::vector<BluetoothRawAddress> addressList;
    std::vector<BluetoothTrustPairDevice> cloudDevices;
    std::set<std::string> permissionSet;
    BluetoothRawAddress rawAddress;
    BluetoothOobData oobData;
    BluetoothBatteryInfo batteryInfo;
    sptr<BluetoothRawAddress> rawAddressPtr;
    std::shared_ptr<BluetoothRemoteDeviceInfo> deviceInfo;
    sptr<IBluetoothHostObserver> hostObserver;
    sptr<IBluetoothOobObserver> oobObserver;
    sptr<IBluetoothRemoteDeviceObserver> deviceObserver;
    sptr<IBluetoothBlePeripheralObserver> peripheralObserver;
    sptr<IBluetoothResourceManagerObserver> resourceObserver;
    int32_t value = 0;
    int32_t outInt = 0;
    int64_t outLong = 0;
    int64_t longValue = 0;
    uint32_t u32 = 0;
    bool flag = false;
    bool outFlag = false;
};

void FillHostArgs(HostArgs &args, FuzzedDataProvider &provider)
{
    args.address = Fuzz::ConsumeAddress(provider);
    args.text = Fuzz::ConsumeShortString(provider);
    args.value = provider.ConsumeIntegral<int32_t>();
    args.longValue = provider.ConsumeIntegral<int64_t>();
    args.u32 = provider.ConsumeIntegral<uint32_t>();
    args.flag = provider.ConsumeBool();
    args.rawAddress = BluetoothRawAddress(args.address);
    args.rawAddressPtr = new BluetoothRawAddress(args.address);
    args.deviceInfo = std::make_shared<BluetoothRemoteDeviceInfo>();
    args.u32List = Fuzz::ConsumeUint32Vector(provider);
    args.textList.push_back(args.text);
    args.addressList.push_back(args.rawAddress);
    args.cloudDevices.emplace_back();
    args.permissionSet.insert(args.text);
    args.hostObserver = new HostObserverNoop();
    args.oobObserver = new OobObserverNoop();
    args.deviceObserver = new RemoteDeviceObserverNoop();
    args.peripheralObserver = new PeripheralObserverNoop();
    args.resourceObserver = new ResourceObserverNoop();
}
} // namespace

void DriveHostProxyFirst(BluetoothHostProxy &proxy, HostArgs &args)
{
    proxy.RegisterObserver(args.hostObserver);
    proxy.DeregisterObserver(args.hostObserver);
    proxy.EnableBt();
    proxy.DisableBt(args.flag, args.text);
    proxy.SatelliteControl(args.value, args.value);
    proxy.GetProfile(args.text);
    proxy.GetBleRemote(args.text);
    proxy.BluetoothFactoryReset();
    proxy.GetBtState(args.outInt);
    proxy.GetLocalAddress(args.outText);
    proxy.GenerateLocalOobData(args.value, args.oobObserver);
    proxy.DisableBle();
    proxy.EnableBle(args.flag, args.flag, args.text);
    proxy.GetProfileList();
    proxy.GetMaxNumConnectedAudioDevices();
    proxy.GetBtConnectionState(args.outInt);
    proxy.GetBtProfileConnState(args.u32, args.outInt);
    proxy.GetLocalDeviceClass();
    proxy.SetLocalDeviceClass(args.value);
    proxy.GetLocalName(args.outText);
    proxy.SetLocalName(args.text);
}

void DriveHostProxySecond(BluetoothHostProxy &proxy, HostArgs &args)
{
    proxy.GetBtScanMode(args.outInt);
    proxy.SetBtScanMode(args.value, args.value);
    proxy.GetBondableMode(args.value);
    proxy.SetBondableMode(args.value, args.value);
    proxy.StartBtDiscovery();
    proxy.CancelBtDiscovery();
    proxy.IsBtDiscovering(args.outFlag, args.value);
    proxy.GetBtDiscoveryEndMillis();
    proxy.GetPairedDevices(args.addressList);
    proxy.RemovePair(args.value, args.rawAddressPtr);
    proxy.RemoveAllPairs();
    proxy.RegisterRemoteDeviceObserver(args.deviceObserver);
    proxy.DeregisterRemoteDeviceObserver(args.deviceObserver);
    proxy.GetBleMaxAdvertisingDataLength();
    proxy.GetConnectedBLEDevices(args.value, args.textList);
    proxy.GetDeviceType(args.value, args.address);
    proxy.GetPhonebookPermission(args.address);
    proxy.SetPhonebookPermission(args.address, args.value);
    proxy.GetMessagePermission(args.address);
    proxy.SetMessagePermission(args.address, args.value);
    proxy.GetPowerMode(args.address);
}

void DriveHostProxyThird(BluetoothHostProxy &proxy, HostArgs &args)
{
    proxy.GetDeviceName(args.value, args.address, args.outText, args.flag);
    proxy.GetDeviceAlias(args.address);
    proxy.SetDeviceAlias(args.address, args.text);
    proxy.GetRemoteDeviceBatteryInfo(args.address, args.batteryInfo);
    proxy.SetRemoteDeviceBatteryInfo(args.address, args.batteryInfo);
    proxy.GetPairState(args.value, args.address, args.outInt);
    proxy.StartPair(args.value, args.rawAddress, args.oobData);
    proxy.StartCrediblePair(args.value, args.address);
    proxy.CancelPairing(args.value, args.address);
    proxy.IsBondedFromLocal(args.value, args.address);
    proxy.IsAclConnected(args.value, args.address);
    proxy.IsAclEncrypted(args.value, args.address);
    proxy.GetDeviceClass(args.address, args.outInt);
    proxy.SetDevicePin(args.address, args.text);
    proxy.SetDevicePairingConfirmation(args.value, args.address, args.flag);
    proxy.SetDevicePasskey(args.value, args.address, args.value, args.flag);
    proxy.PairRequestReply(args.value, args.address, args.flag);
    proxy.ReadRemoteRssiValue(args.address);
    proxy.GetLocalSupportedUuids(args.textList);
    proxy.GetDeviceUuids(args.address, args.textList);
    proxy.GetLocalProfileUuids(args.textList);
}

void DriveHostProxyFourth(BluetoothHostProxy &proxy, HostArgs &args)
{
    proxy.RegisterBleAdapterObserver(args.hostObserver);
    proxy.DeregisterBleAdapterObserver(args.hostObserver);
    proxy.RegisterBlePeripheralCallback(args.peripheralObserver);
    proxy.DeregisterBlePeripheralCallback(args.peripheralObserver);
    proxy.SetFastScan(args.flag);
    proxy.GetRandomAddress(args.address, args.outText, static_cast<uint64_t>(args.value));
    proxy.GetRealAddress(args.address, args.outText);
    proxy.SyncRandomAddress(args.address, args.text);
    proxy.ConnectAllowedProfiles(args.address);
    proxy.DisconnectAllowedProfiles(args.address);
    proxy.SetDeviceCustomType(args.address, args.value);
    proxy.GetRemoteDeviceInfo(args.address, args.deviceInfo, args.value);
    proxy.RegisterBtResourceManagerObserver(args.resourceObserver);
    proxy.DeregisterBtResourceManagerObserver(args.resourceObserver);
    proxy.IsSupportVirtualAutoConnect(args.address, args.outFlag);
    proxy.SetVirtualAutoConnectType(args.address, args.value, args.value);
    proxy.SetFastScanLevel(args.value);
    proxy.UpdateVirtualDevice(args.value, args.address);
    proxy.EnableBluetoothToRestrictMode(args.text, args.flag);
    proxy.ControlDeviceAction(args.address, args.u32, args.u32, args.u32);
    proxy.GetLastConnectionTime(args.address, args.outLong);
}

void DriveHostProxyFifth(BluetoothHostProxy &proxy, HostArgs &args)
{
    proxy.UpdateCloudBluetoothDevice(args.cloudDevices);
    proxy.GetCloudBondState(args.address, args.outInt);
    proxy.GetDeviceTransport(args.address, args.outInt);
    proxy.UpdateRefusePolicy(args.value, args.value, args.longValue);
    proxy.ProcessRandomDeviceIdCommand(args.value, args.textList, args.outFlag);
    proxy.GetCarKeyDfxData(args.outText);
    proxy.SetCarKeyCardData(args.address, args.value);
    proxy.NotifyDialogResult(args.u32, args.flag);
    proxy.SetCallingPackageName(args.address, args.text);
    proxy.StartRemoteSdpSearch(args.address, args.text);
    proxy.GetRemoteServices(args.address);
    proxy.SetConnectionPriority(args.address, args.value);
    proxy.GetVirtualAddressByHash(args.value, args.text, args.outText);
    proxy.IsProfileExist(args.text, args.outFlag);
    proxy.VerifyMultiPermissions(args.flag, args.permissionSet);
    proxy.UpdateSecondaryPhonePairMode(args.value);
    proxy.SetBtChannelScan(args.flag, args.u32);
    proxy.GetBrAddressByBleAddress(args.address, args.outText);
    proxy.GetBleMacByBrMac(args.address, args.outText);
}

void DriveHostStubs(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    HostObserverNoop hostObserver;
    RemoteDeviceObserverNoop deviceObserver;
    OobObserverNoop oobObserver;
    PeripheralObserverNoop peripheralObserver;
    ResourceObserverNoop resourceObserver;
    Fuzz::DriveStubCodes(hostObserver, HOST_OBSERVER_CODES,
        sizeof(HOST_OBSERVER_CODES) / sizeof(HOST_OBSERVER_CODES[0]), provider);
    Fuzz::DriveStubCodes(deviceObserver, REMOTE_DEVICE_OBSERVER_CODES,
        sizeof(REMOTE_DEVICE_OBSERVER_CODES) / sizeof(REMOTE_DEVICE_OBSERVER_CODES[0]), provider);
    Fuzz::DriveStubCodes(oobObserver, OOB_OBSERVER_CODES,
        sizeof(OOB_OBSERVER_CODES) / sizeof(OOB_OBSERVER_CODES[0]), provider);
    Fuzz::DriveStubCodes(peripheralObserver, PERIPHERAL_OBSERVER_CODES,
        sizeof(PERIPHERAL_OBSERVER_CODES) / sizeof(PERIPHERAL_OBSERVER_CODES[0]), provider);
    Fuzz::DriveStubCodes(resourceObserver, RESOURCE_OBSERVER_CODES,
        sizeof(RESOURCE_OBSERVER_CODES) / sizeof(RESOURCE_OBSERVER_CODES[0]), provider);
}

void FuzzHostProxy(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    uint32_t seed = provider.ConsumeIntegral<uint32_t>();
    sptr<Fuzz::FuzzRemoteObject> remote =
        new Fuzz::FuzzRemoteObject(IBluetoothHost::GetDescriptor(), Fuzz::IpcDomain::HOST, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothHostProxy proxy(remoteObject);
    HostArgs args;
    FillHostArgs(args, provider);
    DriveHostProxyFirst(proxy, args);
    DriveHostProxySecond(proxy, args);
    DriveHostProxyThird(proxy, args);
    DriveHostProxyFourth(proxy, args);
    DriveHostProxyFifth(proxy, args);
    DriveHostStubs(data, size);
}
} // namespace Bluetooth
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < OHOS::FUZZ_DATA_LEN) {
        return 0;
    }
    OHOS::Bluetooth::FuzzHostProxy(data, size);
    return 0;
}
