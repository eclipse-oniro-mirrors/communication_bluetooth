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

#include <gtest/gtest.h>

#include <memory>
#include <set>
#include <string>
#include <vector>

#include "adapter_config.h"
#include "adapter_manager.h"
#include "adapter_properties.h"
#include "ble_adapter.h"
#include "bluetooth_access_token_mock.h"
#include "bluetooth_ble_peripheral_observer_stub.h"
#include "bluetooth_device_manager.h"
#include "bluetooth_errorcode.h"
#include "bluetooth_host_dumper.h"
#include "bluetooth_host_observer_stub.h"
#include "bluetooth_host_server.h"
#include "bluetooth_oob_observer_stub.h"
#include "bluetooth_remote_device_info.h"
#include "bluetooth_remote_device_observer_stub.h"
#include "bluetooth_resource_manager_observer_stub.h"
#include "bt_caller_identity.h"
#include "bt_state_check.h"
#include "btcommon/timer_manager.h"
#include "class_creator.h"
#include "classic_adapter.h"
#include "ipc_skeleton.h"
#include "permission_manager.h"
#include "thread_util.h"

using namespace testing::ext;
using namespace OHOS::bluetooth;

namespace OHOS {
namespace Bluetooth {
namespace {
constexpr int32_t TRANSPORT_BREDR = 0;
constexpr int32_t TRANSPORT_BLE = 1;
constexpr int32_t TRANSPORT_DUAL = 2;
constexpr int32_t TRANSPORT_INVALID = -2;
constexpr int32_t PROFILE_ID_GATT = 1;
constexpr int32_t TEST_DEVICE_CLASS = 1;
constexpr int32_t TEST_SCAN_MODE = 1;
constexpr int32_t TEST_SCAN_DURATION = 100;
constexpr int32_t TEST_PASSKEY = 1;
constexpr int32_t TEST_DEVICE_CUSTOM_TYPE = 0;
constexpr int32_t HASH_TYPE_SHA256 = 0;
constexpr int32_t STATE_UNSET = -1;
constexpr int32_t AUTO_CONNECT_TYPE_1 = 1;
constexpr int32_t AUTO_CONNECT_TYPE_2 = 2;
constexpr int32_t AUTO_CONNECT_TYPE_3 = 3;
constexpr int32_t AUTO_CONNECT_BUSINESS_DEFAULT = 0;
constexpr int32_t AUTO_CONNECT_BUSINESS_MEDIA = 3;
constexpr uint64_t CALLER_TOKEN_ID = 1;
constexpr int32_t STDOUT_FD = 1;
constexpr int32_t INVALID_FD = -1;
constexpr char TEST_ADDR[] = "11:22:33:44:55:66";
constexpr char TEST_ADDR_ALT[] = "00:11:22:33:44:55";
constexpr char TEST_ADDR_UNPAIRED[] = "AA:BB:CC:DD:EE:FF";
constexpr char TEST_ALIAS_UNPAIRED[] = "bluetooth";
constexpr char TEST_LOCAL_NAME[] = "OHOS_Bluetooth";
constexpr char TEST_PIN[] = "123456";
constexpr char TEST_UUID[] = "00000000-0000-1000-8000-00805f9b34fb";
constexpr char TEST_HASH_VALUE[] = "0123456789abcdef0123456789abcdef";
constexpr char TEST_PACKAGE_NAME[] = "test.package";
constexpr char PERMISSION_ACCESS[] = "ohos.permission.ACCESS_BLUETOOTH";
constexpr char PERMISSION_UNKNOWN[] = "ohos.permission.BLUETOOTH_UNKNOWN_TEST";
constexpr char PROFILE_GATT_CLIENT_SERVER[] = "GattClientServer";
constexpr char PROFILE_BLE_ADVERTISER_SERVER[] = "BleAdvertiserServer";
constexpr char PROFILE_INVALID_NAME[] = "INVALID NAME";
constexpr char DUMP_ARG_HELP[] = "-h";
constexpr char DUMP_ARG_RSS_PROXY[] = "-shwoRssroxyMap";
constexpr char DUMP_ARG_BR[] = "-br";
constexpr char DUMP_ARG_WRONG[] = "not-an-option";
}  // namespace

class HostObserverCovStub : public BluetoothHostObserverStub {
public:
    void OnStateChanged(int32_t transport, int32_t status) override {}
    void OnDiscoveryStateChanged(int32_t status) override {}
    void OnDiscoveryResult(const BluetoothRawAddress &device, int rssi, const std::string deviceName,
        int deviceClass, int transport) override {}
    void OnPairRequested(const int32_t transport, const BluetoothRawAddress &device) override {}
    void OnPairConfirmed(const int32_t transport, const BluetoothRawAddress &device, int reqType, int number)
        override {}
    void OnScanModeChanged(int32_t mode) override {}
    void OnDeviceNameChanged(const std::string &deviceName) override {}
    void OnDeviceAddrChanged(const std::string &address) override {}
    void OnBluetoothStateChanged(int32_t state) override {}
    void OnRefusePolicyChanged(const int32_t pid, const int64_t prohibitedSecondsTime) override {}
    void OnBluetoothSwitchAction(int32_t action, const std::string &callingName) override {}
    HostObserverCovStub() = default;
    ~HostObserverCovStub() override = default;
};

class RemoteDeviceObserverCovStub : public BluetoothRemoteDeviceObserverstub {
public:
    void OnAclStateChanged(const BluetoothRawAddress &device, int32_t state, uint32_t reason) override {}
    void OnPairStatusChanged(const int32_t transport, const BluetoothRawAddress &device,
        int32_t status, int32_t cause, const std::string &causeMessage) override {}
    void OnRemoteUuidChanged(const BluetoothRawAddress &device, const std::vector<bluetooth::Uuid> uuids) override {}
    void OnRemoteNameChanged(const BluetoothRawAddress &device, const std::string deviceName) override {}
    void OnRemoteAliasChanged(const BluetoothRawAddress &device, const std::string alias) override {}
    void OnRemoteCodChanged(const BluetoothRawAddress &device, int32_t cod) override {}
    void OnRemoteBatteryChanged(const BluetoothRawAddress &device, const BluetoothBatteryInfo &batteryInfo) override {}
    void OnRemoteDeviceCommonInfoReport(const BluetoothRawAddress &device, const std::vector<uint8_t> &value)
        override {}
    RemoteDeviceObserverCovStub() = default;
    ~RemoteDeviceObserverCovStub() override = default;
};

class BlePeripheralObserverCovStub : public BluetoothBlePeripheralObserverStub {
public:
    void OnReadRemoteRssiEvent(const BluetoothRawAddress &device, int rssi, int status) override {}
    void OnPairStatusChanged(const int32_t transport, const BluetoothRawAddress &device, int status, int cause,
        const std::string &causeMessage) override {}
    void OnAclStateChanged(const BluetoothRawAddress &device, int state, unsigned int reason) override {}
    BlePeripheralObserverCovStub() = default;
    ~BlePeripheralObserverCovStub() override = default;
};

class ResourceManagerObserverCovStub : public BluetoothResourceManagerObserverStub {
public:
    void OnSensingStateChanged(uint8_t eventId, const BluetoothSensingInfo &info) override {}
    void OnBluetoothResourceDecision(uint8_t eventId, const BluetoothSensingInfo &info, uint32_t &result) override {}
    ResourceManagerObserverCovStub() = default;
    ~ResourceManagerObserverCovStub() override = default;
};

class OobObserverCovStub : public BluetoothOobObserverStub {
public:
    void OnGenerateLocalOobData(int32_t ret, const BluetoothOobData &oobData) override {}
    OobObserverCovStub() = default;
    ~OobObserverCovStub() override = default;
};

static void *BleAdapterCreate(void)
{
    return new BleAdapter();
}

static void *ClassicAdapterCreate(void)
{
    return new ClassicAdapter();
}

class ServerHostCovTest : public testing::Test {
public:
    static void SetUpTestSuite()
    {
        BluetoothAccessTokenMock::SetNativeTokenInfo();
        ASSERT_TRUE(AdapterConfig::GetInstance()->Load());
        ASSERT_TRUE(PermissionManager::IsNativeCaller());
        ClassFactory::RegisterClass("BleAdapter", BleAdapterCreate);
        ClassFactory::RegisterClass("ClassicAdapter", ClassicAdapterCreate);
        AdapterManager::GetInstance()->CreateAdapters();
        ASSERT_TRUE(IAdapterManager::GetInstance()->GetBleAdapterInterface() != nullptr);
        ASSERT_TRUE(IAdapterManager::GetInstance()->GetClassicAdapterInterface() != nullptr);
        ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_BLE, ThreadUtil::DISABLED);
        ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_CLASSIC, ThreadUtil::DISABLED);
    }

    static void TearDownTestSuite()
    {
        AdapterManager::GetInstance()->SetBluetoothRestrictedFlagOnly(false);
        IAdapterManager::GetInstance()->SetQuietMode(false);
        IAdapterManager::GetInstance()->SetApplicationDisableBluetoothFlag(false);
        BluetoothDeviceManager::GetInstance()->ClearDevicesInfo();
        ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_BLE, ThreadUtil::ENABLED);
        ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_CLASSIC, ThreadUtil::ENABLED);
        utility::CloseAllTimer();
    }

    void SetUp() override
    {
        hostServer_ = std::make_unique<BluetoothHostServer>();
    }

    void TearDown() override
    {
        hostServer_ = nullptr;
    }

    std::unique_ptr<BluetoothHostServer> hostServer_;
};

/**
 * @tc.number: ServerHostCovTest_StateQueries_00100
 * @tc.name: ServerHostCovTest_StateQueries_00100
 * @tc.desc: State and device queries of a host server whose in-process adapters are disabled
 */
HWTEST_F(ServerHostCovTest, StateQueries_00100, TestSize.Level1)
{
    // The in-process adapters are created but not enabled, so the combined state is off.
    int32_t state = STATE_UNSET;
    EXPECT_EQ(hostServer_->GetBtState(state), BT_NO_ERROR);
    EXPECT_EQ(state, static_cast<int32_t>(BluetoothState::STATE_OFF));
    EXPECT_EQ(hostServer_->GetBtConnectionState(state), BT_ERR_INVALID_STATE);
    EXPECT_EQ(hostServer_->GetBtProfileConnState(PROFILE_ID_GATT, state), BT_ERR_INVALID_STATE);
    EXPECT_EQ(hostServer_->GetBleMaxAdvertisingDataLength(),
        static_cast<int32_t>(AdapterProperties::GetInstance()->GetBleMaxAdvertisingDataLength()));
    std::vector<uint32_t> profileList = hostServer_->GetProfileList();
    EXPECT_TRUE(profileList.empty());

    // Device properties are answered from the unstarted classic adapter.
    EXPECT_EQ(hostServer_->GetDeviceType(TRANSPORT_BREDR, TEST_ADDR), INVALID_TYPE);
    std::string name;
    EXPECT_EQ(hostServer_->GetDeviceName(TRANSPORT_BREDR, TEST_ADDR, name), BT_NO_ERROR);
    EXPECT_EQ(hostServer_->GenerateLocalOobData(TRANSPORT_INVALID, nullptr), BT_ERR_INVALID_PARAM);
    EXPECT_EQ(hostServer_->GenerateLocalOobData(TRANSPORT_BREDR, nullptr), BT_ERR_INTERNAL_ERROR);
    std::vector<std::string> connectedDevices;
    EXPECT_EQ(hostServer_->GetConnectedBLEDevices(static_cast<int32_t>(BleProfile::GATT), connectedDevices),
        BT_ERR_INVALID_STATE);
    EXPECT_TRUE(connectedDevices.empty());
}

/**
 * @tc.number: ServerHostCovTest_LocalInfo_00100
 * @tc.name: ServerHostCovTest_LocalInfo_00100
 * @tc.desc: Local adapter property reads and writes against the unstarted classic adapter
 */
HWTEST_F(ServerHostCovTest, LocalInfo_00100, TestSize.Level1)
{
    // Class, name and scan-mode updates are rejected by the unstarted adapter; reads still succeed.
    EXPECT_FALSE(hostServer_->SetLocalDeviceClass(TEST_DEVICE_CLASS));
    (void)hostServer_->GetLocalDeviceClass();
    EXPECT_EQ(hostServer_->SetLocalName(TEST_LOCAL_NAME), BT_ERR_INTERNAL_ERROR);
    std::string localName;
    EXPECT_EQ(hostServer_->GetLocalName(localName), BT_NO_ERROR);
    EXPECT_EQ(hostServer_->SetBtScanMode(TEST_SCAN_MODE, TEST_SCAN_DURATION), BT_ERR_INTERNAL_ERROR);
    int32_t scanMode = STATE_UNSET;
    EXPECT_EQ(hostServer_->GetBtScanMode(scanMode), BT_NO_ERROR);
    // Bondable-mode updates are forwarded to the unstarted adapter, which accepts them.
    EXPECT_TRUE(hostServer_->SetBondableMode(TRANSPORT_BREDR, static_cast<int32_t>(BONDABLE_MODE_ON)));
    (void)hostServer_->GetBondableMode(TRANSPORT_BREDR);
    std::string localAddr;
    EXPECT_EQ(hostServer_->GetLocalAddress(localAddr), BT_NO_ERROR);
}

/**
 * @tc.number: ServerHostCovTest_Discovery_00100
 * @tc.name: ServerHostCovTest_Discovery_00100
 * @tc.desc: Discovery start/stop and pair removal on the unstarted classic adapter
 */
HWTEST_F(ServerHostCovTest, Discovery_00100, TestSize.Level1)
{
    // Discovery and pair removal fail while the classic adapter is not started.
    EXPECT_EQ(hostServer_->StartBtDiscovery(), BT_ERR_INTERNAL_ERROR);
    bool isDiscovering = false;
    EXPECT_EQ(hostServer_->IsBtDiscovering(isDiscovering, TRANSPORT_BREDR), BT_NO_ERROR);
    (void)hostServer_->GetBtDiscoveryEndMillis();
    EXPECT_EQ(hostServer_->CancelBtDiscovery(), BT_ERR_INTERNAL_ERROR);
    EXPECT_FALSE(hostServer_->RemoveAllPairs());
    EXPECT_EQ(hostServer_->RemovePair(TRANSPORT_BREDR, nullptr), BT_ERR_INTERNAL_ERROR);
}

/**
 * @tc.number: ServerHostCovTest_Pairing_00100
 * @tc.name: ServerHostCovTest_Pairing_00100
 * @tc.desc: Pairing and device-property APIs for unpaired devices on every transport
 */
HWTEST_F(ServerHostCovTest, Pairing_00100, TestSize.Level1)
{
    // An unpaired address is never bonded and cannot be cancelled because no pairing is in progress.
    EXPECT_FALSE(hostServer_->IsBondedFromLocal(TRANSPORT_BREDR, TEST_ADDR));
    int32_t cloudBondState = 0;
    EXPECT_EQ(hostServer_->GetCloudBondState(TEST_ADDR, cloudBondState), BT_ERR_INVALID_STATE);
    EXPECT_EQ(hostServer_->CancelPairing(TRANSPORT_BREDR, TEST_ADDR), BT_ERR_DEVICE_NOT_PAIRING);
    EXPECT_EQ(hostServer_->CancelPairing(TRANSPORT_BLE, TEST_ADDR), BT_ERR_DEVICE_NOT_PAIRING);

    // Pairing operations are forwarded per transport and complete without a peer device.
    sptr<BluetoothRawAddress> rawAddress = new BluetoothRawAddress(TEST_ADDR);
    BluetoothOobData dummyOobData;
    for (int32_t transport : {TRANSPORT_BREDR, TRANSPORT_BLE, TRANSPORT_DUAL}) {
        hostServer_->StartPair(transport, *rawAddress, dummyOobData);
        (void)hostServer_->StartCrediblePair(transport, TEST_ADDR);
        int32_t pairState = 0;
        (void)hostServer_->GetPairState(transport, TEST_ADDR, pairState);
        (void)hostServer_->RemovePair(transport, rawAddress);
        (void)hostServer_->IsAclConnected(transport, TEST_ADDR);
        (void)hostServer_->IsAclEncrypted(transport, TEST_ADDR);
        (void)hostServer_->SetDevicePairingConfirmation(transport, TEST_ADDR, true);
        (void)hostServer_->SetDevicePasskey(transport, TEST_ADDR, TEST_PASSKEY, true);
    }
    EXPECT_FALSE(hostServer_->IsAclEncrypted(TRANSPORT_DUAL, TEST_ADDR));
    EXPECT_FALSE(hostServer_->PairRequestReply(TRANSPORT_DUAL, TEST_ADDR, true));
    (void)hostServer_->PairRequestReply(TRANSPORT_BREDR, TEST_ADDR, true);
    (void)hostServer_->StartPair(TRANSPORT_BREDR, *rawAddress, dummyOobData);
    hostServer_->StartCrediblePair(TRANSPORT_BREDR, TEST_ADDR);
    (void)hostServer_->RemovePair(TRANSPORT_BLE, nullptr);

    // Device property queries and unpaired-device setters answer without a paired device.
    std::vector<BluetoothRawAddress> pairedAddr;
    (void)hostServer_->GetPairedDevices(pairedAddr);
    int32_t cod = 0;
    (void)hostServer_->GetDeviceClass(TEST_ADDR, cod);
    std::vector<std::string> uuids;
    (void)hostServer_->GetDeviceUuids(TEST_ADDR, uuids);
    EXPECT_EQ(hostServer_->GetLocalProfileUuids(uuids), BT_ERR_INVALID_STATE);
    EXPECT_TRUE(hostServer_->ReadRemoteRssiValue(TEST_ADDR));
    (void)hostServer_->SetDevicePin(TEST_ADDR, TEST_PIN);
    EXPECT_EQ(hostServer_->SetDeviceAlias(TEST_ADDR, TEST_ALIAS_UNPAIRED), BT_ERR_INVALID_PARAM);
    (void)hostServer_->GetDeviceAlias(TEST_ADDR);
    BluetoothBatteryInfo batteryInfo;
    (void)hostServer_->GetRemoteDeviceBatteryInfo(TEST_ADDR, batteryInfo);
}

/**
 * @tc.number: ServerHostCovTest_ProfilesAndOob_00100
 * @tc.name: ServerHostCovTest_ProfilesAndOob_00100
 * @tc.desc: Observer registration, profile lookup, OOB generation and SDP services on an unpublished server
 */
HWTEST_F(ServerHostCovTest, ProfilesAndOob_00100, TestSize.Level1)
{
    // Observer registration ignores null stubs and accepts/removes real stubs for every observer kind.
    sptr<HostObserverCovStub> nullHostObserver = nullptr;
    sptr<RemoteDeviceObserverCovStub> nullDeviceObserver = nullptr;
    sptr<BlePeripheralObserverCovStub> nullPeripheralObserver = nullptr;
    sptr<ResourceManagerObserverCovStub> nullResourceObserver = nullptr;
    hostServer_->RegisterObserver(nullHostObserver);
    hostServer_->DeregisterObserver(nullHostObserver);
    hostServer_->RegisterBleAdapterObserver(nullHostObserver);
    hostServer_->DeregisterBleAdapterObserver(nullHostObserver);
    hostServer_->RegisterRemoteDeviceObserver(nullDeviceObserver);
    hostServer_->DeregisterRemoteDeviceObserver(nullDeviceObserver);
    hostServer_->RegisterBlePeripheralCallback(nullPeripheralObserver);
    hostServer_->DeregisterBlePeripheralCallback(nullPeripheralObserver);
    hostServer_->RegisterBtResourceManagerObserver(nullResourceObserver);
    hostServer_->DeregisterBtResourceManagerObserver(nullResourceObserver);
    sptr<HostObserverCovStub> hostObserver = new HostObserverCovStub();
    sptr<HostObserverCovStub> bleObserver = new HostObserverCovStub();
    sptr<RemoteDeviceObserverCovStub> deviceObserver = new RemoteDeviceObserverCovStub();
    sptr<BlePeripheralObserverCovStub> peripheralObserver = new BlePeripheralObserverCovStub();
    sptr<ResourceManagerObserverCovStub> resourceObserver = new ResourceManagerObserverCovStub();
    hostServer_->RegisterObserver(hostObserver);
    hostServer_->DeregisterObserver(hostObserver);
    hostServer_->RegisterBleAdapterObserver(bleObserver);
    hostServer_->DeregisterBleAdapterObserver(bleObserver);
    hostServer_->RegisterRemoteDeviceObserver(deviceObserver);
    hostServer_->DeregisterRemoteDeviceObserver(deviceObserver);
    hostServer_->RegisterBlePeripheralCallback(peripheralObserver);
    hostServer_->DeregisterBlePeripheralCallback(peripheralObserver);
    hostServer_->RegisterBtResourceManagerObserver(resourceObserver);
    hostServer_->DeregisterBtResourceManagerObserver(resourceObserver);

    // No servers map entry exists before the system ability starts.
    EXPECT_TRUE(hostServer_->GetProfile(PROFILE_GATT_CLIENT_SERVER) == nullptr);
    EXPECT_TRUE(hostServer_->GetBleRemote(PROFILE_BLE_ADVERTISER_SERVER) == nullptr);
    EXPECT_TRUE(hostServer_->GetProfile(PROFILE_INVALID_NAME) == nullptr);
    EXPECT_TRUE(hostServer_->GetBleRemote(PROFILE_INVALID_NAME) == nullptr);
    bool isProfileExist = true;
    EXPECT_EQ(hostServer_->IsProfileExist(PROFILE_INVALID_NAME, isProfileExist), BT_NO_ERROR);
    EXPECT_FALSE(isProfileExist);
    EXPECT_EQ(hostServer_->IsProfileExist(PROFILE_GATT_CLIENT_SERVER, isProfileExist), BT_NO_ERROR);
    EXPECT_FALSE(isProfileExist);

    // OOB data requires a valid transport and an adapter that can generate it.
    sptr<OobObserverCovStub> oobObserver = new OobObserverCovStub();
    EXPECT_EQ(hostServer_->GenerateLocalOobData(TRANSPORT_INVALID, oobObserver), BT_ERR_INVALID_PARAM);
    EXPECT_EQ(hostServer_->GenerateLocalOobData(TRANSPORT_BREDR, oobObserver), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(hostServer_->GenerateLocalOobData(TRANSPORT_BLE, oobObserver), BT_ERR_INTERNAL_ERROR);

    // SDP search needs a started classic adapter; the SDP service request reports the failure.
    EXPECT_EQ(hostServer_->StartRemoteSdpSearch(TEST_ADDR_ALT, TEST_UUID), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(hostServer_->GetRemoteServices(TEST_ADDR_ALT), BT_ERR_INTERNAL_ERROR);
    EXPECT_TRUE(hostServer_->DumpRssFreezeInfo().empty());
}

/**
 * @tc.number: ServerHostCovTest_DeviceProperties_00100
 * @tc.name: ServerHostCovTest_DeviceProperties_00100
 * @tc.desc: Remote device info, battery, custom type and virtual auto-connect APIs on the disabled adapter
 */
HWTEST_F(ServerHostCovTest, DeviceProperties_00100, TestSize.Level1)
{
    // Remote device info rejects the unknown type and reports disabled state for a known type.
    std::shared_ptr<BluetoothRemoteDeviceInfo> deviceInfo;
    EXPECT_EQ(hostServer_->GetRemoteDeviceInfo(TEST_ADDR, deviceInfo,
        bluetooth::DeviceInfoType::DEVICE_INFO_UNKNOWN), BT_ERR_INVALID_PARAM);
    EXPECT_EQ(hostServer_->GetRemoteDeviceInfo(TEST_ADDR, deviceInfo,
        bluetooth::DeviceInfoType::DEVICE_VENDOR_ID), BT_ERR_INVALID_STATE);
    // Only the audio server may write battery info; a test caller is rejected by the uid check.
    BluetoothBatteryInfo batteryInfo;
    EXPECT_EQ(hostServer_->SetRemoteDeviceBatteryInfo(TEST_ADDR, batteryInfo), BT_ERR_PERMISSION_FAILED);
    (void)hostServer_->SetDeviceCustomType(TEST_ADDR, TEST_DEVICE_CUSTOM_TYPE);

    // Virtual auto-connect queries are answered from the adapter manager configuration.
    bool support = false;
    EXPECT_EQ(hostServer_->IsSupportVirtualAutoConnect(TEST_ADDR_ALT, support), BT_NO_ERROR);
    (void)hostServer_->SetVirtualAutoConnectType(TEST_ADDR_ALT, AUTO_CONNECT_TYPE_1, AUTO_CONNECT_BUSINESS_DEFAULT);
    (void)hostServer_->SetVirtualAutoConnectType(TEST_ADDR_ALT, AUTO_CONNECT_TYPE_2, AUTO_CONNECT_BUSINESS_MEDIA);
    EXPECT_EQ(hostServer_->SetVirtualAutoConnectType(TEST_ADDR_ALT, AUTO_CONNECT_TYPE_3,
        AUTO_CONNECT_BUSINESS_DEFAULT), BT_NO_ERROR);
    int64_t connectionTime = 0;
    EXPECT_EQ(hostServer_->GetLastConnectionTime(TEST_ADDR_ALT, connectionTime), BT_ERR_INVALID_STATE);
}

/**
 * @tc.number: ServerHostCovTest_FastScanAndDump_00100
 * @tc.name: ServerHostCovTest_FastScanAndDump_00100
 * @tc.desc: Fast scan reports disabled state and the host dump path handles all documented arguments
 */
HWTEST_F(ServerHostCovTest, FastScanAndDump_00100, TestSize.Level1)
{
    // Fast scan requires an enabled adapter.
    EXPECT_EQ(hostServer_->SetFastScan(true), BT_ERR_INVALID_STATE);
    EXPECT_EQ(hostServer_->SetFastScan(false), BT_ERR_INVALID_STATE);
    EXPECT_EQ(hostServer_->SetFastScanLevel(0x01), BT_ERR_INVALID_STATE);

    // Dump writes the help text for no arguments and forwards documented options to the dumper.
    std::vector<std::u16string> emptyArgs;
    EXPECT_EQ(hostServer_->Dump(STDOUT_FD, emptyArgs), ERR_OK);
    std::vector<std::u16string> helpArgs = {u"-h"};
    EXPECT_EQ(hostServer_->Dump(STDOUT_FD, helpArgs), ERR_OK);
    std::vector<std::u16string> rssArgs = {u"-shwoRssroxyMap"};
    EXPECT_EQ(hostServer_->Dump(STDOUT_FD, rssArgs), ERR_OK);
    std::vector<std::u16string> invalidArgs = {u"not-an-option"};
    EXPECT_EQ(hostServer_->Dump(STDOUT_FD, invalidArgs), ERR_OK);
    // Writing the dump result to an invalid descriptor reports the save failure.
    EXPECT_EQ(hostServer_->Dump(INVALID_FD, helpArgs), ERR_INVALID_OPERATION);

    // The dumper itself produces the document help, the disabled state summary and the illegal-input text.
    std::string dumpResult;
    BluetoothHostDumper::BluetoothDump({}, dumpResult);
    EXPECT_NE(dumpResult.find("Bluetooth Dump options"), std::string::npos);
    BluetoothHostDumper::BluetoothDump({DUMP_ARG_HELP}, dumpResult);
    EXPECT_NE(dumpResult.find("Bluetooth Dump options"), std::string::npos);
    BluetoothHostDumper::BluetoothDump({DUMP_ARG_RSS_PROXY}, dumpResult);
    EXPECT_TRUE(dumpResult.empty());
    BluetoothHostDumper::BluetoothDump({DUMP_ARG_BR}, dumpResult);
    EXPECT_NE(dumpResult.find("Bt enable state: disabled"), std::string::npos);
    EXPECT_NE(dumpResult.find("Ble enable state: disabled"), std::string::npos);
    BluetoothHostDumper::BluetoothDump({DUMP_ARG_WRONG}, dumpResult);
    EXPECT_NE(dumpResult.find("The dump args are illegal"), std::string::npos);
}

/**
 * @tc.number: ServerHostCovTest_SvcCmd_00100
 * @tc.name: ServerHostCovTest_SvcCmd_00100
 * @tc.desc: Service commands accept only the documented argument count and values
 */
HWTEST_F(ServerHostCovTest, SvcCmd_00100, TestSize.Level1)
{
    // The help command succeeds; unknown commands, extra arguments and missing arguments fail.
    std::vector<std::u16string> helpArgs = {u"help"};
    EXPECT_EQ(hostServer_->OnSvcCmd(STDOUT_FD, helpArgs), 0);
    std::vector<std::u16string> wrongArgs = {u"wrong"};
    EXPECT_EQ(hostServer_->OnSvcCmd(STDOUT_FD, wrongArgs), -1);
    std::vector<std::u16string> tooManyArgs = {u"wrong", u"wrong2"};
    EXPECT_EQ(hostServer_->OnSvcCmd(STDOUT_FD, tooManyArgs), -1);
    std::vector<std::u16string> noArgs;
    EXPECT_EQ(hostServer_->OnSvcCmd(STDOUT_FD, noArgs), -1);

    // Removing a pair over IPC requires the transport and device fields in the request parcel.
    MessageParcel dataEmpty;
    MessageParcel reply;
    EXPECT_EQ(hostServer_->RemovePairInner(dataEmpty, reply), BT_ERR_IPC_TRANS_FAILED);
}

/**
 * @tc.number: ServerHostCovTest_RandomDeviceId_00100
 * @tc.name: ServerHostCovTest_RandomDeviceId_00100
 * @tc.desc: Random device id commands validate the argument count and report unpaired addresses as invalid
 */
HWTEST_F(ServerHostCovTest, RandomDeviceId_00100, TestSize.Level1)
{
    // Every command other than GET requires at least one device id.
    std::vector<std::string> emptyIds;
    bool isValid = true;
    EXPECT_EQ(hostServer_->ProcessRandomDeviceIdCommand(static_cast<int32_t>(RandomDeviceIdCommand::DELETE),
        emptyIds, isValid), BT_ERR_INVALID_PARAM);
    EXPECT_EQ(hostServer_->ProcessRandomDeviceIdCommand(static_cast<int32_t>(RandomDeviceIdCommand::ADD),
        emptyIds, isValid), BT_ERR_INVALID_PARAM);
    EXPECT_EQ(hostServer_->ProcessRandomDeviceIdCommand(static_cast<int32_t>(RandomDeviceIdCommand::IS_VALID),
        emptyIds, isValid), BT_ERR_INVALID_PARAM);
    EXPECT_EQ(hostServer_->ProcessRandomDeviceIdCommand(TRANSPORT_DUAL, emptyIds, isValid),
        BT_ERR_INVALID_PARAM);

    // An address that never received a persisted device id is reported as invalid.
    std::vector<std::string> unpairedIds = {TEST_ADDR_UNPAIRED};
    EXPECT_EQ(hostServer_->ProcessRandomDeviceIdCommand(static_cast<int32_t>(RandomDeviceIdCommand::IS_VALID),
        unpairedIds, isValid), BT_NO_ERROR);
    EXPECT_FALSE(isValid);
    std::vector<std::string> storedIds;
    (void)hostServer_->ProcessRandomDeviceIdCommand(static_cast<int32_t>(RandomDeviceIdCommand::GET),
        storedIds, isValid);
}

/**
 * @tc.number: ServerHostCovTest_AddressMapping_00100
 * @tc.name: ServerHostCovTest_AddressMapping_00100
 * @tc.desc: Address conversion helpers expose paired-only failures and the native real-address policy
 */
HWTEST_F(ServerHostCovTest, AddressMapping_00100, TestSize.Level1)
{
    // Unpaired addresses cannot be mapped between BR/EDR, BLE and virtual forms.
    std::string bleMac;
    EXPECT_EQ(hostServer_->GetBleMacByBrMac(TEST_ADDR_UNPAIRED, bleMac), BT_ERR_UNPAIRED_DEVICE);
    std::string brAddr;
    EXPECT_EQ(hostServer_->GetBrAddressByBleAddress(TEST_ADDR_UNPAIRED, brAddr), BT_ERR_INTERNAL_ERROR);
    std::string virtualAddr;
    EXPECT_EQ(hostServer_->GetVirtualAddressByHash(HASH_TYPE_SHA256, TEST_HASH_VALUE, virtualAddr),
        BT_ERR_UNPAIRED_DEVICE);

    // With the native caller's real-address policy, the random-address conversion returns the input address.
    std::string randomAddr;
    EXPECT_EQ(hostServer_->GetRandomAddress(TEST_ADDR_ALT, randomAddr), BT_NO_ERROR);
    EXPECT_EQ(randomAddr, TEST_ADDR_ALT);
    randomAddr.clear();
    EXPECT_EQ(hostServer_->GetRandomAddress(TEST_ADDR_ALT, randomAddr, CALLER_TOKEN_ID), BT_NO_ERROR);
    EXPECT_EQ(randomAddr, TEST_ADDR_ALT);
    // The reverse lookup cannot resolve an address that was never persisted as a random address.
    std::string realAddrOut;
    EXPECT_EQ(hostServer_->GetRealAddress(TEST_ADDR_UNPAIRED, realAddrOut), BT_ERR_INTERNAL_ERROR);
}

/**
 * @tc.number: ServerHostCovTest_CloudAndPermissions_00100
 * @tc.name: ServerHostCovTest_CloudAndPermissions_00100
 * @tc.desc: Cloud sync, paired app identifier, multi-permission checks and snoop capture guards
 */
HWTEST_F(ServerHostCovTest, CloudAndPermissions_00100, TestSize.Level1)
{
    // Empty cloud sync is accepted; a native caller has no HAP app identifier.
    std::vector<BluetoothTrustPairDevice> cloudDevices;
    EXPECT_EQ(hostServer_->UpdateCloudBluetoothDevice(cloudDevices), BT_NO_ERROR);
    uint32_t tokenId = IPCSkeleton::GetCallingTokenID();
    EXPECT_TRUE(hostServer_->GetPairedAppIdentifier(tokenId).empty());

    // Granted permissions pass, while an empty or unknown permission set is rejected.
    std::set<std::string> accessPermission = {PERMISSION_ACCESS};
    EXPECT_EQ(hostServer_->VerifyMultiPermissions(false, accessPermission), BT_NO_ERROR);
    EXPECT_EQ(hostServer_->VerifyMultiPermissions(true, accessPermission), BT_NO_ERROR);
    std::set<std::string> emptyPermissions;
    EXPECT_EQ(hostServer_->VerifyMultiPermissions(true, emptyPermissions), BT_ERR_PERMISSION_FAILED);
    std::set<std::string> unknownPermissions = {PERMISSION_UNKNOWN};
    EXPECT_EQ(hostServer_->VerifyMultiPermissions(false, unknownPermissions), BT_ERR_PERMISSION_FAILED);

    // Snoop capture is compiled in only for products with the PC ability enhancement switch.
#ifdef BLUETOOTH_SNOOP_CAPTURE
    int32_t snoopFd = 0;
    EXPECT_EQ(hostServer_->StartSnoopCapture(snoopFd), BT_ERR_ACCESS_DENIED);
    EXPECT_EQ(hostServer_->StopSnoopCapture(), BT_ERR_ACCESS_DENIED);
#else
    int32_t snoopFd = 0;
    EXPECT_EQ(hostServer_->StartSnoopCapture(snoopFd), BT_ERR_API_NOT_SUPPORT);
    EXPECT_EQ(hostServer_->StopSnoopCapture(), BT_ERR_API_NOT_SUPPORT);
#endif
    hostServer_->SetCallingPackageName(TEST_ADDR_ALT, TEST_PACKAGE_NAME);
}

/**
 * @tc.number: ServerHostCovTest_StateCheck_00100
 * @tc.name: ServerHostCovTest_StateCheck_00100
 * @tc.desc: BLE half-state check reflects adapter state, restricted flag and caller identity
 */
HWTEST_F(ServerHostCovTest, StateCheck_00100, TestSize.Level1)
{
    // Disabled adapters reject callers regardless of the restricted flag.
    CallerIdentity caller = CallerIdentity::Capture();
    EXPECT_EQ(bluetooth::CheckBleHalfStateForCaller(), BT_ERR_INVALID_STATE);
    EXPECT_EQ(bluetooth::CheckBleHalfStateForCaller(caller), BT_ERR_INVALID_STATE);

    // Full (non-restricted) mode accepts a caller when BLE is turned on.
    AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
        bluetooth::BTStateID::STATE_TURN_ON);
    EXPECT_EQ(bluetooth::CheckBleHalfStateForCaller(), BT_NO_ERROR);
    EXPECT_EQ(bluetooth::CheckBleHalfStateForCaller(caller), BT_NO_ERROR);

    // Restricted (half-open) mode accepts a system caller only while BLE is on.
    AdapterManager::GetInstance()->SetBluetoothRestrictedFlagOnly(true);
    EXPECT_EQ(bluetooth::CheckBleHalfStateForCaller(), BT_NO_ERROR);
    EXPECT_EQ(bluetooth::CheckBleHalfStateForCaller(caller), BT_NO_ERROR);
    AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
        bluetooth::BTStateID::STATE_TURN_OFF);
    EXPECT_EQ(bluetooth::CheckBleHalfStateForCaller(), BT_ERR_INVALID_STATE);
    EXPECT_EQ(bluetooth::CheckBleHalfStateForCaller(caller), BT_ERR_INVALID_STATE);
    AdapterManager::GetInstance()->SetBluetoothRestrictedFlagOnly(false);
}
}  // namespace Bluetooth
}  // namespace OHOS
