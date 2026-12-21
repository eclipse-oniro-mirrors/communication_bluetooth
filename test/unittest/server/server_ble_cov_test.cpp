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
#include "ble_adapter.h"
#include "ble_parcel_data.h"
#include "bluetooth_access_token_mock.h"
#include "bluetooth_ble_advertise_callback_stub.h"
#include "bluetooth_ble_advertiser_data.h"
#include "bluetooth_ble_advertiser_server.h"
#include "bluetooth_ble_advertiser_settings.h"
#include "bluetooth_ble_central_manager_callback_stub.h"
#include "bluetooth_ble_central_manager_server.h"
#include "bluetooth_ble_scan_filter.h"
#include "bluetooth_ble_scan_settings.h"
#include "bluetooth_def.h"
#include "bluetooth_errorcode.h"
#include "bluetooth_log.h"
#include "btcommon/timer_manager.h"
#include "class_creator.h"
#include "ipc_skeleton.h"
#include "permission_manager.h"
#include "thread_util.h"

using namespace testing::ext;
using namespace OHOS::bluetooth;

namespace OHOS {
namespace Bluetooth {
namespace {
constexpr int32_t SCANNER_UNKNOWN_ID = 4242;
constexpr int32_t ADV_HANDLE_FIRST = 0;
constexpr int32_t ADV_HANDLE_SECOND = 1;
constexpr uint16_t ADV_DURATION = 0;
constexpr uint16_t ADV_INTERVAL = 0x00A0;
constexpr uint8_t ADV_TX_POWER = 0;
constexpr int32_t ADV_PRIMARY_PHY = 0;
constexpr int32_t ADV_SECONDARY_PHY = 0;
constexpr int8_t ADV_OWN_ADDR_TYPE = 0;
constexpr int32_t SCAN_REPORT_DELAY = 0;
constexpr int32_t SCAN_REPORT_MODE_NORMAL = 1;
constexpr int32_t SCAN_MODE_LOW_LATENCY_VALUE = 2;
constexpr uint8_t SCAN_CALLBACK_TYPE_ALL_MATCH = 0x01;
constexpr uint8_t SCAN_ADDRESS_TYPE_PUBLIC = 0x00;
constexpr uint8_t SCAN_RAW_ADDRESS_TYPE_PUBLIC = 0x00;
constexpr uint16_t SCAN_MANUFACTURER_ID = 0x0059;
constexpr uint8_t MANUFACTURE_DATA_BYTE = 0x59;
constexpr uint32_t SCAN_FILTER_ACTION_NONE = 0;
constexpr uint32_t SCAN_FILTER_ACTION_ADD = 1;
constexpr int32_t LP_ADV_DURATION = 0;
constexpr int32_t LP_ADV_MAX_EXT_EVENTS = 0;
constexpr int32_t LP_ADV_WINDOW = 0;
constexpr int32_t LP_ADV_INTERVAL = 0;
constexpr int32_t LP_ADV_HANDLE = 0;
constexpr int32_t LP_PARAM_TYPE = 0;
constexpr uint32_t LP_FIELD_VALID_FLAG_NONE = 0;
constexpr uint8_t LP_PARAM_BYTE_0 = 0x00;
constexpr uint8_t LP_PARAM_BYTE_1 = 0x01;
constexpr uint8_t LP_PARAM_BYTE_2 = 0x02;
constexpr uint8_t INVALID_ADV_DATA_TYPE = 0x7F;
constexpr size_t RECEIVER_BUFFER_SIZE = 2;
constexpr char TEST_DEVICE_NAME[] = "testDevice";
constexpr char TEST_ADV_NAME[] = "testAdvName";
constexpr char TEST_DEVICE_ID[] = "deviceId";
}  // namespace

class CentralCovCallbackStub : public BluetoothBleCentralManagerCallBackStub {
public:
    void OnScanCallback(const BluetoothBleScanResult &result, uint8_t callbackType) override {}
    void OnBleBatchScanResultsEvent(std::vector<BluetoothBleScanResult> &results) override {}
    void OnStartOrStopScanEvent(int resultCode, bool isStartScan) override {}
    void OnNotifyMsgReportFromLpDevice(const bluetooth::Uuid &uuid, int msgType,
        const std::vector<uint8_t> &notifyValue) override {}
    CentralCovCallbackStub() = default;
    ~CentralCovCallbackStub() override = default;
};

class AdvertiseCovCallbackStub : public BluetoothBleAdvertiseCallbackStub {
public:
    void OnAutoStopAdvEvent(int32_t advHandle) override {}
    void OnStartResultEvent(int32_t result, int32_t advHandle, int32_t opcode) override {}
    void OnEnableResultEvent(int32_t result, int32_t advHandle) override {}
    void OnDisableResultEvent(int32_t result, int32_t advHandle) override {}
    void OnStopResultEvent(int32_t result, int32_t advHandle) override {}
    void OnSetAdvDataEvent(int32_t result, int32_t advHandle, bluetooth::SetAdvDataType type) override {}
    void OnChangeAdvResultEvent(int32_t result, int32_t advHandle) override {}
    AdvertiseCovCallbackStub() = default;
    ~AdvertiseCovCallbackStub() override = default;
};

static void *BleAdapterCreate(void)
{
    return new BleAdapter();
}

class ServerBleCovTest : public testing::Test {
public:
    static void SetUpTestSuite()
    {
        BluetoothAccessTokenMock::SetNativeTokenInfo();
        ASSERT_TRUE(AdapterConfig::GetInstance()->Load());
        ASSERT_TRUE(PermissionManager::IsNativeCaller());
        ClassFactory::RegisterClass("BleAdapter", BleAdapterCreate);
        AdapterManager::GetInstance()->CreateAdapters();
        ASSERT_TRUE(IAdapterManager::GetInstance()->GetBleAdapterInterface() != nullptr);
        // Keep the adapter work on the caller's stack so no task outlives this test suite.
        ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_BLE, ThreadUtil::DISABLED);
        AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
            bluetooth::BTStateID::STATE_TURN_ON);
        centralServer_ = std::make_unique<BluetoothBleCentralManagerServer>();
        advertiserServer_ = std::make_unique<BluetoothBleAdvertiserServer>();
    }

    static void TearDownTestSuite()
    {
        if (centralServer_ != nullptr) {
            (void)centralServer_->ResetAllProxy();
        }
        centralServer_ = nullptr;
        advertiserServer_ = nullptr;
        AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
            bluetooth::BTStateID::STATE_TURN_OFF);
        AdapterManager::GetInstance()->SetBluetoothRestrictedFlagOnly(false);
        ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_BLE, ThreadUtil::ENABLED);
        utility::CloseAllTimer();
    }

    void SetUp() override
    {
        centralCallback_ = new CentralCovCallbackStub();
        advertiseCallback_ = new AdvertiseCovCallbackStub();
        scannerId_ = BLE_SCAN_INVALID_ID;
        (void)centralServer_->ResetAllProxy();
    }

    void TearDown() override
    {
        if (scannerId_ != BLE_SCAN_INVALID_ID) {
            centralServer_->DeregisterBleCentralManagerCallback(scannerId_, centralCallback_);
        }
        advertiserServer_->DeregisterBleAdvertiserCallback(advertiseCallback_);
        centralCallback_ = nullptr;
        advertiseCallback_ = nullptr;
    }

    static std::unique_ptr<BluetoothBleCentralManagerServer> centralServer_;
    static std::unique_ptr<BluetoothBleAdvertiserServer> advertiserServer_;
    sptr<CentralCovCallbackStub> centralCallback_ {nullptr};
    sptr<AdvertiseCovCallbackStub> advertiseCallback_ {nullptr};
    int32_t scannerId_ = BLE_SCAN_INVALID_ID;
};

std::unique_ptr<BluetoothBleCentralManagerServer> ServerBleCovTest::centralServer_ {nullptr};
std::unique_ptr<BluetoothBleAdvertiserServer> ServerBleCovTest::advertiserServer_ {nullptr};

/**
 * @tc.number: ServerBleCovTest_CentralCallback_00100
 * @tc.name: ServerBleCovTest_CentralCallback_00100
 * @tc.desc: Scanner callback registration assigns, reuses and releases scanner ids
 */
HWTEST_F(ServerBleCovTest, CentralCallback_00100, TestSize.Level1)
{
    // A null callback is rejected without assigning a scanner id.
    int32_t scannerId = BLE_SCAN_INVALID_ID;
    centralServer_->RegisterBleCentralManagerCallback(scannerId, false, nullptr);
    EXPECT_EQ(scannerId, BLE_SCAN_INVALID_ID);

    // Registering a real callback assigns a valid id; registering it again reuses the same id.
    centralServer_->RegisterBleCentralManagerCallback(scannerId, false, centralCallback_);
    ASSERT_NE(scannerId, BLE_SCAN_INVALID_ID);
    scannerId_ = scannerId;
    bool isValid = false;
    EXPECT_EQ(centralServer_->IsValidScannerId(scannerId, isValid), BT_NO_ERROR);
    EXPECT_TRUE(isValid);
    int32_t secondId = BLE_SCAN_INVALID_ID;
    centralServer_->RegisterBleCentralManagerCallback(secondId, false, centralCallback_);
    EXPECT_EQ(secondId, scannerId);

    // Unknown ids are reported as invalid, and deregistration releases the id.
    EXPECT_EQ(centralServer_->IsValidScannerId(SCANNER_UNKNOWN_ID, isValid), BT_NO_ERROR);
    EXPECT_FALSE(isValid);
    centralServer_->DeregisterBleCentralManagerCallback(scannerId, centralCallback_);
    scannerId_ = BLE_SCAN_INVALID_ID;
    EXPECT_EQ(centralServer_->IsValidScannerId(scannerId, isValid), BT_NO_ERROR);
    EXPECT_FALSE(isValid);
    centralServer_->DeregisterBleCentralManagerCallback(SCANNER_UNKNOWN_ID, centralCallback_);
}

/**
 * @tc.number: ServerBleCovTest_CentralScan_00100
 * @tc.name: ServerBleCovTest_CentralScan_00100
 * @tc.desc: Scan start, filter update and stop paths validate scanner id, adapter state, enhance mode and filters
 */
HWTEST_F(ServerBleCovTest, CentralScan_00100, TestSize.Level1)
{
    // An invalid scanner id is rejected after the permission and state checks.
    BluetoothBleScanSettings defaultSettings;
    std::vector<BluetoothBleScanFilter> noFilters;
    EXPECT_EQ(centralServer_->StartScan(BLE_SCAN_INVALID_ID, defaultSettings, noFilters, true),
        BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(centralServer_->FlushBatchScanResults(BLE_SCAN_INVALID_ID), BT_ERR_INTERNAL_ERROR);

    int32_t scannerId = BLE_SCAN_INVALID_ID;
    centralServer_->RegisterBleCentralManagerCallback(scannerId, false, centralCallback_);
    ASSERT_NE(scannerId, BLE_SCAN_INVALID_ID);
    scannerId_ = scannerId;

    // A disabled adapter rejects scan requests before touching the stack.
    AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
        bluetooth::BTStateID::STATE_TURN_OFF);
    EXPECT_EQ(centralServer_->StartScan(scannerId, defaultSettings, noFilters, true), BT_ERR_INVALID_STATE);
    AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
        bluetooth::BTStateID::STATE_TURN_ON);

    // The default enhance mode has a zero timeout and is rejected by the enhance-mode validator.
    EXPECT_EQ(centralServer_->StartScan(scannerId, defaultSettings, noFilters, true), BT_ERR_INTERNAL_ERROR);
    // With the enhance mode disabled but no filter configured, the empty filter list is rejected.
    BluetoothBleScanSettings plainSettings;
    plainSettings.SetEnhanceMode(BLE_SCAN_ENHANCE_MODE_INVALID, SCAN_REPORT_DELAY);
    EXPECT_EQ(centralServer_->StartScan(scannerId, plainSettings, noFilters, true), BT_ERR_INTERNAL_ERROR);

    // A complete scan configuration with filters reaches the hardware filter layer, which rejects it here.
    BluetoothBleScanSettings scanSettings;
    scanSettings.SetEnhanceMode(BLE_SCAN_ENHANCE_MODE_INVALID, SCAN_REPORT_DELAY);
    scanSettings.SetScanMode(SCAN_MODE_LOW_LATENCY_VALUE);
    scanSettings.SetReportDelay(SCAN_REPORT_DELAY);
    scanSettings.SetReportMode(SCAN_REPORT_MODE_NORMAL);
    scanSettings.SetLegacy(false);
    scanSettings.SetCallbackType(SCAN_CALLBACK_TYPE_ALL_MATCH);
    BluetoothBleScanFilter filter;
    filter.SetDeviceId(TEST_DEVICE_ID);
    filter.SetAddressType(SCAN_ADDRESS_TYPE_PUBLIC);
    filter.SetRawAddressType(SCAN_RAW_ADDRESS_TYPE_PUBLIC);
    filter.SetName(TEST_DEVICE_NAME);
    filter.SetManufacturerId(SCAN_MANUFACTURER_ID);
    filter.SetManufactureData(std::vector<uint8_t>(RECEIVER_BUFFER_SIZE, MANUFACTURE_DATA_BYTE));
    filter.SetServiceUuid(bluetooth::Uuid::Random());
    std::vector<BluetoothBleScanFilter> filters = {filter};
    EXPECT_EQ(centralServer_->StartScan(scannerId, scanSettings, filters, true), BT_ERR_INTERNAL_ERROR);

    // Because the scan never started, a settings update reports the wrong-state error.
    EXPECT_EQ(centralServer_->ChangeScanParams(scannerId, scanSettings, noFilters, SCAN_FILTER_ACTION_NONE),
        BT_ERR_BLE_CHANGE_SCAN_WRONG_STATE);
    // A filter add request reaches the adapter, which rejects it because no filter was ever configured.
    EXPECT_EQ(centralServer_->ChangeScanParams(scannerId, scanSettings, filters, SCAN_FILTER_ACTION_ADD),
        BT_ERR_BLE_CHANGE_SCAN_FILTER_FAIL);
    EXPECT_EQ(centralServer_->StopScan(scannerId), BT_NO_ERROR);
    EXPECT_EQ(centralServer_->StopScan(SCANNER_UNKNOWN_ID), BT_NO_ERROR);
    centralServer_->RemoveScanFilter(scannerId);
    (void)centralServer_->FlushBatchScanResults(scannerId);
}

/**
 * @tc.number: ServerBleCovTest_CentralLpDevice_00100
 * @tc.name: ServerBleCovTest_CentralLpDevice_00100
 * @tc.desc: Low-power device parameters and sync-data requests are accepted while BLE is on
 */
HWTEST_F(ServerBleCovTest, CentralLpDevice_00100, TestSize.Level1)
{
    // LP device requests pass the state gate and are forwarded to the adapter.
    EXPECT_EQ(centralServer_->SetLpDeviceAdvParam(LP_ADV_DURATION, LP_ADV_MAX_EXT_EVENTS,
        LP_ADV_WINDOW, LP_ADV_INTERVAL, LP_ADV_HANDLE), BT_NO_ERROR);
    EXPECT_EQ(centralServer_->SetScanReportChannelToLpDevice(SCANNER_UNKNOWN_ID, true), BT_NO_ERROR);
    EXPECT_EQ(centralServer_->SetScanReportChannelToLpDevice(SCANNER_UNKNOWN_ID, false), BT_NO_ERROR);
    EXPECT_EQ(centralServer_->EnableSyncDataToLpDevice(), BT_NO_ERROR);
    EXPECT_EQ(centralServer_->DisableSyncDataToLpDevice(), BT_NO_ERROR);
    std::vector<uint8_t> params = {LP_PARAM_BYTE_0, LP_PARAM_BYTE_1, LP_PARAM_BYTE_2};
    EXPECT_EQ(centralServer_->SendParamsToLpDevice(params, LP_PARAM_TYPE), BT_NO_ERROR);
    (void)centralServer_->IsLpDeviceAvailable();
    BluetoothLpDeviceParamSet paramSet;
    paramSet.fieldValidFlagBit = LP_FIELD_VALID_FLAG_NONE;
    EXPECT_EQ(centralServer_->SetLpDeviceParam(paramSet), BT_NO_ERROR);
    bluetooth::Uuid uuid;
    EXPECT_EQ(centralServer_->RemoveLpDeviceParam(uuid), BT_NO_ERROR);

    // With BLE off the LP requests are rejected by the half-state gate.
    AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
        bluetooth::BTStateID::STATE_TURN_OFF);
    EXPECT_EQ(centralServer_->SetLpDeviceAdvParam(LP_ADV_DURATION, LP_ADV_MAX_EXT_EVENTS,
        LP_ADV_WINDOW, LP_ADV_INTERVAL, LP_ADV_HANDLE), BT_ERR_INVALID_STATE);
    EXPECT_EQ(centralServer_->EnableSyncDataToLpDevice(), BT_ERR_INVALID_STATE);
    EXPECT_FALSE(centralServer_->IsLpDeviceAvailable());
    AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
        bluetooth::BTStateID::STATE_TURN_ON);
}

/**
 * @tc.number: ServerBleCovTest_CentralFreeze_00100
 * @tc.name: ServerBleCovTest_CentralFreeze_00100
 * @tc.desc: Resource-schedule freeze records proxy pids, rejects unsupported types and can be reset
 */
HWTEST_F(ServerBleCovTest, CentralFreeze_00100, TestSize.Level1)
{
    int32_t pid = IPCSkeleton::GetCallingPid();
    std::set<int> pids = {pid};
    // A freeze type above LOW_POWER_TYPE is rejected and does not record the pid.
    EXPECT_FALSE(centralServer_->FreezeByRss(pids, true, BluetoothBleCentralManagerServer::UNSET_TYPE));
    // Without an active scan app the freeze reports failure, yet the proxy pid is recorded.
    EXPECT_FALSE(centralServer_->FreezeByRss(pids, true, BluetoothBleCentralManagerServer::DEFAULT_TYPE));
    EXPECT_TRUE(BluetoothBleCentralManagerServer::IsResourceScheduleApp(pid));
    EXPECT_TRUE(BluetoothBleCentralManagerServer::IsResourceScheduleApp(
        pid, BluetoothBleCentralManagerServer::BLE_SCAN_WAKE_TYPE));

    // Low-power freeze keeps the pid but refuses scan/ACL wake-ups.
    EXPECT_FALSE(centralServer_->FreezeByRss(pids, true, BluetoothBleCentralManagerServer::LOW_POWER_TYPE));
    EXPECT_TRUE(BluetoothBleCentralManagerServer::IsResourceScheduleApp(pid));
    EXPECT_FALSE(BluetoothBleCentralManagerServer::IsResourceScheduleApp(
        pid, BluetoothBleCentralManagerServer::BLE_SCAN_WAKE_TYPE));
    EXPECT_FALSE(BluetoothBleCentralManagerServer::IsResourceScheduleApp(
        pid, BluetoothBleCentralManagerServer::ACL_STATE_WAKE_TYPE));

    // The dump lists the frozen pid; reset clears every proxy entry.
    std::string dump = centralServer_->DumpRssFreezeInfo();
    EXPECT_NE(dump.find("Rss proxy pid list"), std::string::npos);
    EXPECT_TRUE(centralServer_->ResetAllProxy());
    EXPECT_FALSE(BluetoothBleCentralManagerServer::IsResourceScheduleApp(pid));

    // Unfreezing clears the entry, and unsupported freeze types leave no entry behind.
    EXPECT_FALSE(centralServer_->FreezeByRss(pids, false, BluetoothBleCentralManagerServer::DEFAULT_TYPE));
    EXPECT_FALSE(centralServer_->FreezeByRss(pids, true, BluetoothBleCentralManagerServer::UNSET_TYPE));
    EXPECT_FALSE(BluetoothBleCentralManagerServer::IsResourceScheduleApp(pid));

    // When BLE is off, freeze and reset are rejected by the half-state gate.
    AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
        bluetooth::BTStateID::STATE_TURN_OFF);
    EXPECT_FALSE(centralServer_->FreezeByRss(pids, true, BluetoothBleCentralManagerServer::DEFAULT_TYPE));
    EXPECT_FALSE(centralServer_->ResetAllProxy());
    AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
        bluetooth::BTStateID::STATE_TURN_ON);
}

/**
 * @tc.number: ServerBleCovTest_AdvertiserCallback_00100
 * @tc.name: ServerBleCovTest_AdvertiserCallback_00100
 * @tc.desc: Advertiser callback registration handles null, duplicate and deregistration requests
 */
HWTEST_F(ServerBleCovTest, AdvertiserCallback_00100, TestSize.Level1)
{
    // Null callbacks are ignored on register and deregister.
    advertiserServer_->RegisterBleAdvertiserCallback(nullptr);
    advertiserServer_->DeregisterBleAdvertiserCallback(nullptr);

    // A real callback can be registered, registered again, and removed; unknown callbacks are ignored.
    advertiserServer_->RegisterBleAdvertiserCallback(advertiseCallback_);
    advertiserServer_->RegisterBleAdvertiserCallback(advertiseCallback_);
    sptr<AdvertiseCovCallbackStub> unknownCallback = new AdvertiseCovCallbackStub();
    advertiserServer_->DeregisterBleAdvertiserCallback(unknownCallback);
    advertiserServer_->DeregisterBleAdvertiserCallback(advertiseCallback_);
    advertiserServer_->DeregisterBleAdvertiserCallback(advertiseCallback_);

    // The adapter allocator yields no handle while the stack is not started, which the server reports.
    int32_t advHandle = ADV_HANDLE_FIRST;
    EXPECT_EQ(advertiserServer_->GetAdvertiserHandle(advHandle, advertiseCallback_), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(advHandle, static_cast<int32_t>(BLE_INVALID_ADVERTISING_HANDLE));
}

/**
 * @tc.number: ServerBleCovTest_AdvertiserStart_00100
 * @tc.name: ServerBleCovTest_AdvertiserStart_00100
 * @tc.desc: Advertise-name permission gate, permitted start request and half-state gate
 */
HWTEST_F(ServerBleCovTest, AdvertiserStart_00100, TestSize.Level1)
{
    // Using an advertise name requires a permission the native caller does not hold.
    BluetoothBleAdvertiserSettings settings;
    settings.SetConnectable(true);
    settings.SetLegacyMode(false);
    settings.SetInterval(ADV_INTERVAL);
    settings.SetTxPower(ADV_TX_POWER);
    settings.SetPrimaryPhy(ADV_PRIMARY_PHY);
    settings.SetSecondaryPhy(ADV_SECONDARY_PHY);
    settings.SetOwnAddrType(ADV_OWN_ADDR_TYPE);
    BluetoothBleAdvertiserData advData;
    advData.SetAdvFlag(SCAN_CALLBACK_TYPE_ALL_MATCH);
    advData.SetIncludeDeviceName(false);
    advData.SetIncludeTxPower(true);
    advData.SetPayload(TEST_DEVICE_NAME);
    BluetoothBleAdvertiserData scanResponse;
    scanResponse.SetAdvertiseName(TEST_ADV_NAME);
    int32_t ret = advertiserServer_->StartAdvertising(settings, advData, scanResponse,
        ADV_HANDLE_FIRST, ADV_DURATION, false);
    EXPECT_EQ(ret, BT_ERR_PERMISSION_FAILED);

    // Without an advertise name the request passes the permission and state gates and is accepted.
    BluetoothBleAdvertiserData plainData;
    plainData.SetIncludeDeviceName(true);
    plainData.SetPayload(TEST_DEVICE_NAME);
    BluetoothBleAdvertiserData plainResponse;
    ret = advertiserServer_->StartAdvertising(settings, plainData, plainResponse,
        ADV_HANDLE_FIRST, ADV_DURATION, false);
    EXPECT_EQ(ret, BT_NO_ERROR);

    // With BLE off the request is rejected by the half-state gate before reaching the adapter.
    AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
        bluetooth::BTStateID::STATE_TURN_OFF);
    ret = advertiserServer_->StartAdvertising(settings, plainData, plainResponse,
        ADV_HANDLE_FIRST, ADV_DURATION, false);
    EXPECT_EQ(ret, BT_ERR_INVALID_STATE);
    AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
        bluetooth::BTStateID::STATE_TURN_ON);
}

/**
 * @tc.number: ServerBleCovTest_AdvertiserControl_00100
 * @tc.name: ServerBleCovTest_AdvertiserControl_00100
 * @tc.desc: Advertising control APIs reject unknown handles and forward data, settings and ranging requests
 */
HWTEST_F(ServerBleCovTest, AdvertiserControl_00100, TestSize.Level1)
{
    // Enabling, disabling and stopping an unknown advertising handle is rejected.
    EXPECT_EQ(advertiserServer_->EnableAdvertising(ADV_HANDLE_FIRST, ADV_DURATION), BT_ERR_INVALID_PARAM);
    EXPECT_EQ(advertiserServer_->DisableAdvertising(ADV_HANDLE_FIRST), BT_ERR_INVALID_PARAM);
    EXPECT_EQ(advertiserServer_->StopAdvertising(ADV_HANDLE_FIRST), BT_ERR_INVALID_PARAM);
    EXPECT_EQ(advertiserServer_->StopAdvertising(ADV_HANDLE_SECOND), BT_ERR_INVALID_PARAM);

    // Data setting covers both-data, adv-only and response-only paths as well as the invalid type.
    BluetoothBleAdvertiserData advData;
    advData.SetIncludeTxPower(true);
    advData.SetPayload(TEST_DEVICE_NAME);
    BluetoothBleAdvertiserData scanResponse;
    scanResponse.SetPayload(TEST_DEVICE_NAME);
    advertiserServer_->SetAdvertisingData(advData, scanResponse, ADV_HANDLE_FIRST,
        bluetooth::SetAdvDataType::SET_ADV_DATA_BOTH);
    advertiserServer_->SetAdvertisingData(advData, scanResponse, ADV_HANDLE_FIRST,
        bluetooth::SetAdvDataType::SET_ADV_DATA_ONLY_ADV);
    advertiserServer_->SetAdvertisingData(advData, scanResponse, ADV_HANDLE_FIRST,
        bluetooth::SetAdvDataType::SET_ADV_DATA_ONLY_RSP);
    advertiserServer_->SetAdvertisingData(advData, scanResponse, ADV_HANDLE_FIRST,
        static_cast<bluetooth::SetAdvDataType>(INVALID_ADV_DATA_TYPE));

    // A parameter change request is accepted by the adapter wrapper (its async dispatch is disabled here).
    BluetoothBleAdvertiserSettings settings;
    settings.SetInterval(ADV_INTERVAL);
    settings.SetTxPower(ADV_TX_POWER);
    EXPECT_EQ(advertiserServer_->ChangeAdvertisingParams(ADV_HANDLE_FIRST, settings), BT_NO_ERROR);
    // Ranging queries are forwarded to the adapter.
    int8_t advPower = 0;
    EXPECT_EQ(advertiserServer_->GetAdvPowerForRangingBusiness(
        bluetooth::INNER_BLE_NO_RANGING_TYPE, advPower), BT_NO_ERROR);
    EXPECT_EQ(advertiserServer_->BleRestoreRangingAntSwitch(bluetooth::INNER_BLE_NO_RANGING_TYPE), BT_NO_ERROR);

    // Closing an unknown handle is accepted and the server remains usable.
    advertiserServer_->Close(ADV_HANDLE_FIRST);
    advertiserServer_->Close(ADV_HANDLE_SECOND);
}

/**
 * @tc.number: ServerBleCovTest_AdvertiserStateOff_00100
 * @tc.name: ServerBleCovTest_AdvertiserStateOff_00100
 * @tc.desc: Advertising control APIs reject requests while BLE is off
 */
HWTEST_F(ServerBleCovTest, AdvertiserStateOff_00100, TestSize.Level1)
{
    // Disabling BLE makes every state-gated advertising call return the half-state error.
    AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
        bluetooth::BTStateID::STATE_TURN_OFF);
    EXPECT_EQ(advertiserServer_->EnableAdvertising(ADV_HANDLE_FIRST, ADV_DURATION), BT_ERR_INVALID_STATE);
    int32_t advHandle = ADV_HANDLE_FIRST;
    EXPECT_EQ(advertiserServer_->GetAdvertiserHandle(advHandle, advertiseCallback_), BT_ERR_INVALID_STATE);
    BluetoothBleAdvertiserSettings settings;
    EXPECT_EQ(advertiserServer_->ChangeAdvertisingParams(ADV_HANDLE_FIRST, settings), BT_ERR_INVALID_STATE);
    EXPECT_EQ(advertiserServer_->BleRestoreRangingAntSwitch(bluetooth::INNER_BLE_NO_RANGING_TYPE),
        BT_ERR_INVALID_STATE);
    AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
        bluetooth::BTStateID::STATE_TURN_ON);
    EXPECT_EQ(advertiserServer_->EnableAdvertising(ADV_HANDLE_FIRST, ADV_DURATION), BT_ERR_INVALID_PARAM);
}
}  // namespace Bluetooth
}  // namespace OHOS
