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

#include "inner_host_fuzzer.h"

#include <cstdint>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "bluetooth_address_info.h"
#include "bluetooth_battery_info.h"
#include "bluetooth_device_class.h"
#include "bluetooth_host.h"
#include "bluetooth_log.h"
#include "bluetooth_oob_data.h"
#include "bluetooth_remote_device.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "inner_api_fuzz_utils.h"

namespace OHOS {
namespace Bluetooth {
namespace {
using Fuzz::ConsumeAddress;
using Fuzz::ConsumeUuidString;
using Fuzz::UseResult;

constexpr int32_t TRANSPORT_MAX = 3;
constexpr int32_t TRANSPORT_NONE_VALUE = -1;
constexpr int32_t PROFILE_ID_MAX = 64;
constexpr int32_t SCAN_MODE_MAX = 3;
constexpr int32_t BONDABLE_MODE_MAX = 2;
constexpr int32_t PRIORITY_MAX = 100;
constexpr int32_t DIALOG_TYPE_MAX = 16;
constexpr int32_t PERMISSION_MAX = 4;
constexpr int32_t ALIAS_MAX_LEN = 64;
constexpr int32_t PIN_MAX_LEN = 16;
constexpr int32_t PASSKEY_MAX = 1000000;
constexpr int32_t CUSTOM_TYPE_MAX = 32;
constexpr int32_t BUSINESS_TYPE_MAX = 8;
constexpr int32_t ACTION_MAX = 8;
constexpr int32_t HASH_TYPE_MAX = 4;
constexpr int32_t SECONDS_MAX = 3600;
constexpr int32_t NUM_CLASS_MAX = 0x1F00;

class FuzzOobCallback : public BluetoothOobCallback {
public:
    void OnGenerateLocalOobData(int32_t, const OobData &) override
    {}
};

void OpHostEnable(FuzzedDataProvider &provider)
{
    BluetoothHost &host = BluetoothHost::GetDefaultHost();
    UseResult(host.EnableBt());
    UseResult(host.DisableBt(provider.ConsumeRandomLengthString(ALIAS_MAX_LEN), provider.ConsumeBool()));
    UseResult(host.DisableBle());
}

void OpHostEnableBle(FuzzedDataProvider &provider)
{
    BluetoothHost &host = BluetoothHost::GetDefaultHost();
    std::string name = provider.ConsumeRandomLengthString(ALIAS_MAX_LEN);
    UseResult(host.EnableBle(name, provider.ConsumeBool()));
    UseResult(host.EnableBluetoothNoAutoConnect(name));
    UseResult(host.EnableBluetoothToRestrictMode(name, provider.ConsumeBool()));
}

void OpHostState(FuzzedDataProvider &provider)
{
    BluetoothHost &host = BluetoothHost::GetDefaultHost();
    int state = 0;
    UseResult(host.GetBtState());
    UseResult(host.GetBtState(state));
    UseResult(static_cast<int64_t>(host.GetBluetoothState()));
    UseResult(host.IsBrEnabled());
    UseResult(host.IsBleEnabled());
    UseResult(host.GetBtConnectionState());
    UseResult(host.GetBtConnectionState(state));
    uint32_t profileId = static_cast<uint32_t>(provider.ConsumeIntegralInRange<int32_t>(0, PROFILE_ID_MAX));
    UseResult(host.GetBtProfileConnState(profileId, state));
}

void OpHostLocalInfo(FuzzedDataProvider &provider)
{
    BluetoothHost &host = BluetoothHost::GetDefaultHost();
    std::string name;
    UseResult(host.GetLocalAddress(name));
    UseResult(static_cast<int64_t>(host.GetLocalName().size()));
    UseResult(host.GetLocalName(name));
    UseResult(host.SetLocalName(provider.ConsumeRandomLengthString(ALIAS_MAX_LEN)));
    std::vector<ParcelUuid> uuids;
    host.GetLocalSupportedUuids(uuids);
    std::vector<std::string> uuidStrings;
    UseResult(host.GetLocalProfileUuids(uuidStrings));
    UseResult(static_cast<int64_t>(host.GetProfileList().size()));
    UseResult(host.GetMaxNumConnectedAudioDevices());
}

void OpHostDeviceClass(FuzzedDataProvider &provider)
{
    BluetoothHost &host = BluetoothHost::GetDefaultHost();
    UseResult(static_cast<int64_t>(host.GetLocalDeviceClass().GetClassOfDevice()));
    int32_t deviceClass = provider.ConsumeIntegralInRange<int32_t>(0, NUM_CLASS_MAX);
    BluetoothDeviceClass bluetoothClass(deviceClass);
    UseResult(host.SetLocalDeviceClass(bluetoothClass));
}

void OpHostOob(FuzzedDataProvider &provider)
{
    BluetoothHost &host = BluetoothHost::GetDefaultHost();
    auto callback = std::make_shared<FuzzOobCallback>();
    UseResult(host.GenerateLocalOobData(
        provider.ConsumeIntegralInRange<int32_t>(TRANSPORT_NONE_VALUE, TRANSPORT_MAX), callback));
}

void OpHostScanMode(FuzzedDataProvider &provider)
{
    BluetoothHost &host = BluetoothHost::GetDefaultHost();
    int32_t scanMode = 0;
    UseResult(host.GetBtScanMode(scanMode));
    UseResult(host.SetBtScanMode(provider.ConsumeIntegralInRange<int32_t>(0, SCAN_MODE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, SECONDS_MAX)));
    UseResult(host.GetBondableMode(provider.ConsumeIntegralInRange<int32_t>(0, TRANSPORT_MAX)));
    UseResult(host.SetBondableMode(provider.ConsumeIntegralInRange<int32_t>(0, TRANSPORT_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, BONDABLE_MODE_MAX)));
}

void OpHostDiscovery(FuzzedDataProvider &provider)
{
    BluetoothHost &host = BluetoothHost::GetDefaultHost();
    UseResult(host.StartBtDiscovery());
    bool isDiscovering = false;
    UseResult(host.IsBtDiscovering(isDiscovering,
        provider.ConsumeIntegralInRange<int32_t>(TRANSPORT_NONE_VALUE, TRANSPORT_MAX)));
    UseResult(host.GetBtDiscoveryEndMillis());
    UseResult(host.CancelBtDiscovery());
}

void OpHostPair(FuzzedDataProvider &provider)
{
    BluetoothHost &host = BluetoothHost::GetDefaultHost();
    std::vector<BluetoothRemoteDevice> pairedDevices;
    UseResult(host.GetPairedDevices(provider.ConsumeIntegralInRange<int32_t>(0, TRANSPORT_MAX), pairedDevices));
    BluetoothRemoteDevice device(ConsumeAddress(provider),
        provider.ConsumeIntegralInRange<int32_t>(TRANSPORT_NONE_VALUE, TRANSPORT_MAX));
    UseResult(host.RemovePair(device));
    UseResult(host.RemoveAllPairs());
}

void OpHostAddressUtil(FuzzedDataProvider &provider)
{
    UseResult(BluetoothHost::IsValidBluetoothAddr(ConsumeAddress(provider)));
    std::string realAddr = ConsumeAddress(provider);
    std::string randomAddr;
    UseResult(BluetoothHost::GetDefaultHost().GetRandomAddress(realAddr, randomAddr));
    std::string realOut;
    UseResult(BluetoothHost::GetDefaultHost().GetRealAddress(randomAddr, realOut));
}

void OpHostBleInfo(FuzzedDataProvider &provider)
{
    BluetoothHost &host = BluetoothHost::GetDefaultHost();
    UseResult(host.GetBleMaxAdvertisingDataLength());
    std::vector<std::string> connectedDevices;
    UseResult(host.GetConnectedBLEDevices(
        provider.ConsumeIntegralInRange<int32_t>(0, PROFILE_ID_MAX), connectedDevices));
    UseResult(host.SetFastScan(provider.ConsumeBool()));
    UseResult(host.SetFastScanLevel(provider.ConsumeIntegralInRange<int32_t>(0, PROFILE_ID_MAX)));
}

void OpHostProfileConnect(FuzzedDataProvider &provider)
{
    BluetoothHost &host = BluetoothHost::GetDefaultHost();
    std::string address = ConsumeAddress(provider);
    UseResult(host.ConnectAllowedProfiles(address));
    UseResult(host.DisconnectAllowedProfiles(address));
    int state = 0;
    UseResult(host.GetBtConnectionState(state));
}

void OpHostVirtual(FuzzedDataProvider &provider)
{
    BluetoothHost &host = BluetoothHost::GetDefaultHost();
    std::string address = ConsumeAddress(provider);
    host.UpdateVirtualDevice(provider.ConsumeIntegralInRange<int32_t>(0, ACTION_MAX), address);
    std::string virtualAddress;
    UseResult(host.GetVirtualAddressByHash(provider.ConsumeIntegralInRange<int32_t>(0, HASH_TYPE_MAX),
        ConsumeUuidString(provider), virtualAddress));
    UseResult(host.SetConnectionPriority(address, provider.ConsumeIntegralInRange<int32_t>(0, PRIORITY_MAX)));
}

void OpHostPolicy(FuzzedDataProvider &provider)
{
    BluetoothHost &host = BluetoothHost::GetDefaultHost();
    UseResult(host.UpdateRefusePolicy(provider.ConsumeIntegralInRange<int32_t>(0, PROFILE_ID_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, PROFILE_ID_MAX),
        provider.ConsumeIntegralInRange<int64_t>(0, SECONDS_MAX)));
    UseResult(host.GetRefusePolicyProhibitedTime());
    std::vector<std::string> deviceIds;
    bool isValid = false;
    UseResult(host.ProcessRandomDeviceIdCommand(
        provider.ConsumeIntegralInRange<int32_t>(0, ACTION_MAX), deviceIds, isValid));
}

void OpHostCarKey(FuzzedDataProvider &provider)
{
    BluetoothHost &host = BluetoothHost::GetDefaultHost();
    std::string dfxData;
    UseResult(host.GetCarKeyDfxData(dfxData));
    UseResult(host.SetCarKeyCardData(ConsumeAddress(provider),
        provider.ConsumeIntegralInRange<int32_t>(0, ACTION_MAX)));
    UseResult(host.NotifyDialogResult(
        static_cast<uint32_t>(provider.ConsumeIntegralInRange<int32_t>(0, DIALOG_TYPE_MAX)),
        provider.ConsumeBool()));
    UseResult(host.SetCallingPackageName(ConsumeAddress(provider),
        provider.ConsumeRandomLengthString(ALIAS_MAX_LEN)));
}

void OpHostPermissions(FuzzedDataProvider &provider)
{
    BluetoothHost &host = BluetoothHost::GetDefaultHost();
    std::set<std::string> permissions;
    int32_t count = provider.ConsumeIntegralInRange<int32_t>(0, PERMISSION_MAX);
    for (int32_t i = 0; i < count; i++) {
        permissions.insert(provider.ConsumeRandomLengthString(ALIAS_MAX_LEN));
    }
    UseResult(host.VerifyMultiPermissions(provider.ConsumeBool(), permissions));
    UseResult(host.UpdateSecondaryPhonePairMode(provider.ConsumeIntegralInRange<int32_t>(0, ACTION_MAX)));
}

void OpHostAddressMap(FuzzedDataProvider &provider)
{
    BluetoothHost &host = BluetoothHost::GetDefaultHost();
    std::string out;
    UseResult(host.GetBrAddressByBleAddress(ConsumeAddress(provider), out));
    UseResult(host.GetBleMacByBrMac(ConsumeAddress(provider), out));
}

void OpRemoteDeviceCtor(FuzzedDataProvider &provider)
{
    BluetoothRemoteDevice defaultDevice;
    BluetoothRemoteDevice addrDevice(ConsumeAddress(provider),
        provider.ConsumeIntegralInRange<int32_t>(TRANSPORT_NONE_VALUE, TRANSPORT_MAX));
    BluetoothRemoteDevice rawDevice(provider.ConsumeIntegralInRange<int32_t>(0, TRANSPORT_MAX),
        ConsumeAddress(provider), provider.ConsumeIntegralInRange<int32_t>(TRANSPORT_NONE_VALUE, TRANSPORT_MAX));
    AddressInfo info;
    info.SetAddress(ConsumeAddress(provider));
    info.SetAddressType(provider.ConsumeIntegralInRange<int32_t>(0, TRANSPORT_MAX));
    BluetoothRemoteDevice infoDevice(info);
    UseResult(static_cast<int64_t>(defaultDevice.GetDeviceAddr().size()));
    UseResult(static_cast<int64_t>(addrDevice.GetDeviceAddr().size()));
    UseResult(static_cast<int64_t>(rawDevice.GetDeviceAddr().size()));
    UseResult(static_cast<int64_t>(infoDevice.GetDeviceAddr().size()));
}

void OpRemoteDevicePermission(FuzzedDataProvider &provider)
{
    BluetoothRemoteDevice device(ConsumeAddress(provider));
    UseResult(device.GetPhonebookPermission());
    UseResult(device.SetPhonebookPermission(provider.ConsumeIntegralInRange<int32_t>(0, PERMISSION_MAX)));
    UseResult(device.GetMessagePermission());
    UseResult(device.SetMessagePermission(provider.ConsumeIntegralInRange<int32_t>(0, PERMISSION_MAX)));
    UseResult(device.GetPowerMode());
}

void OpRemoteDeviceName(FuzzedDataProvider &provider)
{
    BluetoothRemoteDevice device(ConsumeAddress(provider));
    UseResult(static_cast<int64_t>(device.GetDeviceName().size()));
    std::string name;
    UseResult(device.GetDeviceName(name));
    UseResult(static_cast<int64_t>(device.GetDeviceAlias().size()));
    UseResult(device.SetDeviceAlias(provider.ConsumeRandomLengthString(ALIAS_MAX_LEN)));
}

void OpRemoteDevicePair(FuzzedDataProvider &provider)
{
    BluetoothRemoteDevice device(ConsumeAddress(provider));
    int pairState = 0;
    UseResult(device.GetPairState(pairState));
    OobData oobData;
    UseResult(device.StartPair());
    UseResult(device.StartPairOutOfBand(oobData));
    UseResult(device.StartCrediblePair());
    UseResult(device.CancelPairing());
    UseResult(device.IsBondedFromLocal());
    UseResult(device.SetDevicePin(provider.ConsumeRandomLengthString(PIN_MAX_LEN)));
    UseResult(device.SetDevicePairingConfirmation(provider.ConsumeBool()));
    UseResult(device.SetDevicePasskey(provider.ConsumeIntegralInRange<int32_t>(0, PASSKEY_MAX),
        provider.ConsumeBool()));
    UseResult(device.PairRequestReply(provider.ConsumeBool()));
}

void OpRemoteDeviceInfo(FuzzedDataProvider &provider)
{
    BluetoothRemoteDevice device(ConsumeAddress(provider));
    UseResult(device.IsAclConnected());
    UseResult(device.IsAclEncrypted());
    int cod = 0;
    UseResult(device.GetDeviceClass(cod));
    std::vector<std::string> uuids;
    UseResult(device.GetDeviceUuids(uuids));
    std::string productId;
    UseResult(device.GetDeviceProductId(productId));
    std::vector<uint8_t> manufacturerData;
    UseResult(device.GetDeviceManufacturerData(manufacturerData));
    UseResult(device.GetDeviceType());
    UseResult(device.GetTransportType());
    UseResult(device.IsValidBluetoothRemoteDevice());
}

void OpRemoteDeviceBattery(FuzzedDataProvider &provider)
{
    BluetoothRemoteDevice device(ConsumeAddress(provider));
    DeviceBatteryInfo batteryInfo;
    UseResult(device.GetRemoteDeviceBatteryInfo(batteryInfo));
    UseResult(device.SetRemoteDeviceBatteryInfo(batteryInfo));
    int majorClass = 0;
    int majorMinorClass = 0;
    int cod = 0;
    UseResult(device.GetDeviceProductType(cod, majorClass, majorMinorClass));
}

void OpRemoteDeviceCustom(FuzzedDataProvider &provider)
{
    BluetoothRemoteDevice device(ConsumeAddress(provider));
    int32_t customType = 0;
    UseResult(device.SetDeviceCustomType(provider.ConsumeIntegralInRange<int32_t>(0, CUSTOM_TYPE_MAX)));
    UseResult(device.GetDeviceCustomType(customType));
    uint8_t deviceOfType = 0;
    UseResult(device.GetDeviceDeviceOfType(deviceOfType));
    uint16_t vendorId = 0;
    UseResult(device.GetDeviceVendorId(vendorId));
    uint16_t productId = 0;
    UseResult(device.GetDeviceProductId(productId));
}

void OpRemoteDeviceVirtual(FuzzedDataProvider &provider)
{
    BluetoothRemoteDevice device(ConsumeAddress(provider));
    bool support = false;
    UseResult(device.IsSupportVirtualAutoConnect(support));
    UseResult(device.SetVirtualAutoConnectType(provider.ConsumeIntegralInRange<int32_t>(0, BUSINESS_TYPE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, BUSINESS_TYPE_MAX)));
    UseResult(device.ControlDeviceAction(
        static_cast<uint32_t>(provider.ConsumeIntegralInRange<int32_t>(0, ACTION_MAX)),
        static_cast<uint32_t>(provider.ConsumeIntegralInRange<int32_t>(0, ACTION_MAX)),
        static_cast<uint32_t>(provider.ConsumeIntegralInRange<int32_t>(0, ACTION_MAX))));
}

void OpRemoteDeviceConnInfo(FuzzedDataProvider &provider)
{
    BluetoothRemoteDevice device(ConsumeAddress(provider));
    int64_t connectionTime = 0;
    UseResult(device.GetLastConnectionTime(connectionTime));
    int32_t cloudBondState = 0;
    UseResult(device.GetCloudBondState(cloudBondState));
    int32_t transport = 0;
    UseResult(device.GetDeviceTransport(transport));
    UseResult(device.ReadRemoteRssiValue());
    UseResult(device.StartRemoteSdpSearch(ConsumeUuidString(provider)));
    UseResult(device.GetRemoteServices());
}

using OpFunc = void (*)(FuzzedDataProvider &);

constexpr OpFunc HOST_OPS[] = {
    OpHostEnable, OpHostEnableBle, OpHostState, OpHostLocalInfo, OpHostDeviceClass, OpHostOob,
    OpHostScanMode, OpHostDiscovery, OpHostPair, OpHostAddressUtil, OpHostBleInfo, OpHostProfileConnect,
    OpHostVirtual, OpHostPolicy, OpHostCarKey, OpHostPermissions, OpHostAddressMap,
};
constexpr OpFunc REMOTE_OPS[] = {
    OpRemoteDeviceCtor, OpRemoteDevicePermission, OpRemoteDeviceName, OpRemoteDevicePair,
    OpRemoteDeviceInfo, OpRemoteDeviceBattery, OpRemoteDeviceCustom, OpRemoteDeviceVirtual,
    OpRemoteDeviceConnInfo,
};
constexpr uint32_t HOST_OP_COUNT = sizeof(HOST_OPS) / sizeof(HOST_OPS[0]);
constexpr uint32_t REMOTE_OP_COUNT = sizeof(REMOTE_OPS) / sizeof(REMOTE_OPS[0]);
constexpr uint32_t OP_TOTAL = HOST_OP_COUNT + REMOTE_OP_COUNT;
} // namespace

bool InnerHostFuzzTest(const uint8_t *data, size_t size)
{
    if (data == nullptr || size == 0) {
        return false;
    }
    Fuzz::SeedFakeRemotes();
    FuzzedDataProvider provider(data, size);
    Fuzz::SetFakeBtState(provider.ConsumeBool() ? Fuzz::FUZZ_BT_STATE_ON : Fuzz::FUZZ_BT_STATE_BLE_ON);
    uint32_t op = provider.ConsumeIntegralInRange<uint32_t>(0, OP_TOTAL - 1);
    if (op < HOST_OP_COUNT) {
        HOST_OPS[op](provider);
    } else {
        REMOTE_OPS[op - HOST_OP_COUNT](provider);
    }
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
    OHOS::Bluetooth::InnerHostFuzzTest(data, size);
    return 0;
}
