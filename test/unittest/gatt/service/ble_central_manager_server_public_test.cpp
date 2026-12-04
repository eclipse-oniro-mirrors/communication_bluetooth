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
#include <gmock/gmock.h>

#include "bluetooth_ble_central_manager_server.h"
#include "bluetooth_ble_central_manager_callback_stub.h"
#include "bluetooth_ble_central_manager_callback_proxy.h"
#include "bluetooth_errorcode.h"
#include "bluetooth_def.h"
#include "bluetooth_log.h"
#include "adapter_config.h"
#include "adapter_manager.h"
#include "ble_adapter.h"
#include "class_creator.h"

using namespace testing::ext;

namespace OHOS {
namespace Bluetooth {

class PublicTestCallbackStub : public BluetoothBleCentralManagerCallBackStub {
public:
    void OnScanCallback(const BluetoothBleScanResult &result, uint8_t callbackType) override
    {}

    void OnBleBatchScanResultsEvent(std::vector<BluetoothBleScanResult> &results) override
    {}

    void OnStartOrStopScanEvent(int resultCode, bool isStartScan) override
    {}

    void OnNotifyMsgReportFromLpDevice(const bluetooth::Uuid &uuid, int msgType,
        const std::vector<uint8_t> &notifyValue) override
    {}

    PublicTestCallbackStub() = default;
    ~PublicTestCallbackStub() override = default;
};

class BluetoothBleCentralManagerPublicTest : public testing::Test {
public:
    static void SetUpTestSuite(void);
    static void TearDownTestSuite(void);
    void SetUp() override;
    void TearDown() override;

    std::unique_ptr<BluetoothBleCentralManagerServer> server_ {nullptr};
    sptr<PublicTestCallbackStub> callback_ {nullptr};
};

static void *BleAdapterCreate(void);

void BluetoothBleCentralManagerPublicTest::SetUpTestSuite(void)
{
    HILOGI("BluetoothBleCentralManagerPublicTest SetUpTestSuite");
    AdapterConfig::GetInstance()->Load();
    ClassFactory::RegisterClass("BleAdapter", BleAdapterCreate);
    AdapterManager::GetInstance()->CreateAdapters();
    AdapterManager::GetInstance()->UpdateBluetoothState(
        bluetooth::BTTransport::ADAPTER_BLE, bluetooth::BTStateID::STATE_TURN_ON);
}

void BluetoothBleCentralManagerPublicTest::TearDownTestSuite(void)
{
    HILOGI("BluetoothBleCentralManagerPublicTest TearDownTestSuite");
}

void BluetoothBleCentralManagerPublicTest::SetUp(void)
{
    server_ = std::make_unique<BluetoothBleCentralManagerServer>();
    callback_ = new PublicTestCallbackStub();
}

void BluetoothBleCentralManagerPublicTest::TearDown(void)
{
    server_ = nullptr;
    callback_ = nullptr;
}

static void *BleAdapterCreate(void)
{
    return new BleAdapter();
}

/**
 * @tc.number: IsValidScannerId_Unknown_00100
 * @tc.name: BluetoothBleCentralManagerPublicTest_IsValidScannerId_Unknown_00100
 * @tc.desc: A scanner id that was never registered is reported as invalid
 */
HWTEST_F(BluetoothBleCentralManagerPublicTest, IsValidScannerId_Unknown_00100, TestSize.Level1)
{
    bool isValid = true;
    int32_t ret = server_->IsValidScannerId(4242, isValid);
    EXPECT_EQ(ret, BT_NO_ERROR);
    EXPECT_FALSE(isValid);
}

/**
 * @tc.number: IsValidScannerId_InvalidId_00100
 * @tc.name: BluetoothBleCentralManagerPublicTest_IsValidScannerId_InvalidId_00100
 * @tc.desc: The invalid scanner id constant is reported as invalid
 */
HWTEST_F(BluetoothBleCentralManagerPublicTest, IsValidScannerId_InvalidId_00100, TestSize.Level1)
{
    bool isValid = true;
    int32_t ret = server_->IsValidScannerId(BLE_SCAN_INVALID_ID, isValid);
    EXPECT_EQ(ret, BT_NO_ERROR);
    EXPECT_FALSE(isValid);
}

/**
 * @tc.number: RegisterCallback_00100
 * @tc.name: BluetoothBleCentralManagerPublicTest_RegisterCallback_00100
 * @tc.desc: Registering a callback assigns a usable scanner id
 */
HWTEST_F(BluetoothBleCentralManagerPublicTest, RegisterCallback_00100, TestSize.Level1)
{
    int32_t scannerId = BLE_SCAN_INVALID_ID;
    server_->RegisterBleCentralManagerCallback(scannerId, false, callback_);
    EXPECT_NE(scannerId, BLE_SCAN_INVALID_ID);

    bool isValid = false;
    int32_t ret = server_->IsValidScannerId(scannerId, isValid);
    EXPECT_EQ(ret, BT_NO_ERROR);
    EXPECT_TRUE(isValid);
}

/**
 * @tc.number: RegisterCallback_Null_00100
 * @tc.name: BluetoothBleCentralManagerPublicTest_RegisterCallback_Null_00100
 * @tc.desc: A null callback is rejected and the scanner id is left untouched
 */
HWTEST_F(BluetoothBleCentralManagerPublicTest, RegisterCallback_Null_00100, TestSize.Level1)
{
    int32_t scannerId = BLE_SCAN_INVALID_ID;
    server_->RegisterBleCentralManagerCallback(scannerId, false, nullptr);
    EXPECT_EQ(scannerId, BLE_SCAN_INVALID_ID);
}

/**
 * @tc.number: RegisterCallback_Twice_00100
 * @tc.name: BluetoothBleCentralManagerPublicTest_RegisterCallback_Twice_00100
 * @tc.desc: Registering the same callback twice reuses the stored scanner id
 */
HWTEST_F(BluetoothBleCentralManagerPublicTest, RegisterCallback_Twice_00100, TestSize.Level1)
{
    int32_t firstId = BLE_SCAN_INVALID_ID;
    server_->RegisterBleCentralManagerCallback(firstId, false, callback_);
    ASSERT_NE(firstId, BLE_SCAN_INVALID_ID);

    int32_t secondId = BLE_SCAN_INVALID_ID;
    server_->RegisterBleCentralManagerCallback(secondId, false, callback_);
    EXPECT_EQ(secondId, firstId);
}

/**
 * @tc.number: DeregisterCallback_00100
 * @tc.name: BluetoothBleCentralManagerPublicTest_DeregisterCallback_00100
 * @tc.desc: After deregistration the scanner id is no longer valid
 */
HWTEST_F(BluetoothBleCentralManagerPublicTest, DeregisterCallback_00100, TestSize.Level1)
{
    int32_t scannerId = BLE_SCAN_INVALID_ID;
    server_->RegisterBleCentralManagerCallback(scannerId, false, callback_);
    ASSERT_NE(scannerId, BLE_SCAN_INVALID_ID);

    server_->DeregisterBleCentralManagerCallback(scannerId, callback_);

    bool isValid = true;
    int32_t ret = server_->IsValidScannerId(scannerId, isValid);
    EXPECT_EQ(ret, BT_NO_ERROR);
    EXPECT_FALSE(isValid);
}

/**
 * @tc.number: FreezeByRss_InvalidType_00100
 * @tc.name: BluetoothBleCentralManagerPublicTest_FreezeByRss_InvalidType_00100
 * @tc.desc: A freeze type outside the enum range is rejected
 */
HWTEST_F(BluetoothBleCentralManagerPublicTest, FreezeByRss_InvalidType_00100, TestSize.Level1)
{
    std::set<int> pids {12345};
    bool ret = server_->FreezeByRss(pids, true, 0xFF);
    EXPECT_FALSE(ret);
}

/**
 * @tc.number: IsResourceScheduleApp_UnknownPid_00100
 * @tc.name: BluetoothBleCentralManagerPublicTest_IsResourceScheduleApp_UnknownPid_00100
 * @tc.desc: A pid that was never frozen is not a resource-schedule app
 */
HWTEST_F(BluetoothBleCentralManagerPublicTest, IsResourceScheduleApp_UnknownPid_00100, TestSize.Level1)
{
    EXPECT_FALSE(BluetoothBleCentralManagerServer::IsResourceScheduleApp(12345));
}

/**
 * @tc.number: StartScan_PermissionGate_00100
 * @tc.name: BluetoothBleCentralManagerPublicTest_StartScan_PermissionGate_00100
 * @tc.desc: A registered scanner passes the permission gate before any stack call
 */
HWTEST_F(BluetoothBleCentralManagerPublicTest, StartScan_PermissionGate_00100, TestSize.Level1)
{
    int32_t scannerId = BLE_SCAN_INVALID_ID;
    server_->RegisterBleCentralManagerCallback(scannerId, false, callback_);
    ASSERT_NE(scannerId, BLE_SCAN_INVALID_ID);

    BluetoothBleScanSettings settings;
    std::vector<BluetoothBleScanFilter> filters;
    int ret = server_->StartScan(scannerId, settings, filters, true);
    EXPECT_NE(ret, BT_ERR_PERMISSION_FAILED);
}
}
}
