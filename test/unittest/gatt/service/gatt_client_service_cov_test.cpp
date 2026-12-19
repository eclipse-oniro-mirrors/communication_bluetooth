/*
 * Copyright (C) 2026 Huawei Device Co., Ltd.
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
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <chrono>
#include <future>
#include <memory>
#include <thread>

#include "adapter_config.h"
#include "adapter_manager.h"
#include "ble_adapter.h"
#include "bluetooth_errorcode.h"
#include "bluetooth_gatt_interface.h"
#include "bluetooth_host.h"
#include "bluetooth_log.h"
#include "bluetooth_state_manager.h"
#include "btgatt_client_interface_mock.h"
#include "btgatt_interface_inner.h"
#include "btif_gatt.h"
#include "class_creator.h"
#include "gatt_client_callback_mock.h"
#include "gatt_client_service.h"
#include "gatt_data.h"
#include "igatt_api.h"
#include "profile_service_manager.h"
#include "thread_util.h"

constexpr auto WAIT_100MS = std::chrono::milliseconds(100);

using namespace testing;
using namespace testing::ext;

using ::testing::_;
using ::testing::Invoke;
using ::testing::Return;

extern "C" {
static const btgatt_callbacks_t *g_btgattCallbacks = nullptr;
static bt_status_t BtgattInterfaceInitMock(const btgatt_callbacks_t *callbacks)
{
    g_btgattCallbacks = callbacks;
    return BT_STATUS_SUCCESS;
}
static void BtgattInterfaceCleanupMock(void)
{
}
static btgatt_interface_t g_btgattInterface = {
    .size = sizeof(g_btgattInterface),
    .init = BtgattInterfaceInitMock,
    .cleanup = BtgattInterfaceCleanupMock,
    .client = BtGetGattClientInterface(),
    .server = BtGetGattServerInterface(),
    .scanner = nullptr,    // filled in btif_gatt_get_interface
    .advertiser = nullptr  // filled in btif_gatt_get_interface
};
}  // extern "C"

namespace OHOS {
namespace bluetooth {
const RawAddress DUMMY_ADDRESS("11:22:33:44:55:66");
const RawAddress OTHER_ADDRESS("22:33:44:55:66:77");
constexpr int TIME = 2;
constexpr auto GATT_THREAD_WAIT = std::chrono::seconds(2);
constexpr int TEST_CLIENT_IF = 1;
constexpr int TEST_SECOND_CLIENT_IF = 2;
constexpr int TEST_FAILURE_STATUS = 1;
constexpr int TEST_INVALID_PHY = 99;
constexpr int TEST_HANDLE = 1;
constexpr int TEST_CONN_ID = 1;
constexpr int STACK_SUCCESS_STATUS = 0;

static Bluetooth::BluetoothHost *g_host = nullptr;
static GattClientService *g_gattClientService = nullptr;
static int g_appId = -1;
static std::shared_ptr<GattClientCallbackMock> g_callback = nullptr;
static OHOS::bluetooth::BtgattClientInterfaceMock *g_btgattClientInterfaceMock = nullptr;

// Drain the GATT thread so pending callback tasks finish before the next case.
static void WaitGattThreadIdle(void)
{
    auto done = std::make_shared<std::promise<void>>();
    auto future = done->get_future();
    DoInGattThread([done]() { done->set_value(); });
    EXPECT_EQ(future.wait_for(GATT_THREAD_WAIT), std::future_status::ready);
}

class GattClientServiceCovTest : public testing::Test {
public:
    GattClientServiceCovTest() = default;
    ~GattClientServiceCovTest() = default;

    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
};

static void *BleAdapterCreate(void)
{
    return new BleAdapter();
}

static void RegisterClientCallbackAsync(int clientIf, int status)
{
    auto future = std::async(std::launch::async, [clientIf, status]() {
        if (g_btgattCallbacks == nullptr || g_btgattCallbacks->client == nullptr) {
            return;
        }
        g_btgattCallbacks->client->register_client_cb(status, clientIf, STACK::bluetooth::Uuid::GetRandom());
    });
    (void)future;
}

void GattClientServiceCovTest::SetUpTestCase(void)
{
    HILOGI("GattClientServiceCovTest SetUpTestCase start");
    g_host = &Bluetooth::BluetoothHost::GetDefaultHost();

    bool isBleEnable = g_host->IsBleEnabled();
    bool isBrEnable = g_host->IsBrEnabled();
    HILOGI("isBleEnable = %{public}d, isBrEnable = %{public}d", isBleEnable, isBrEnable);
    if (!isBrEnable) {
        g_host->EnableBle();
        g_host->EnableBt();
        sleep(TIME);
    }
    AdapterConfig::GetInstance()->Load();
    ClassFactory::RegisterClass("BleAdapter", BleAdapterCreate);
    AdapterManager::GetInstance()->CreateAdapters();
    BluetoothGattInterface::GetInstance()->Initialize(&g_btgattInterface);
    auto manager = ProfileServiceManager::GetInstance();
    std::string profileName = "GattClientService";
    manager->SetProfileService(ADAPTER_BLE, profileName);
    g_gattClientService = static_cast<GattClientService *>(manager->GetProfileService(profileName));
    ASSERT_NE(g_gattClientService, nullptr);

    g_btgattClientInterfaceMock = new OHOS::bluetooth::BtgattClientInterfaceMock();
    RegisterGattClientInterfaceMock(
        [](const btgatt_client_interface_t *interface) {
            g_gattClientService->SetBtifInterface(interface);
        },
        g_btgattClientInterfaceMock);

    g_gattClientService->Enable();
    WaitGattThreadIdle();
    ASSERT_NE(g_btgattCallbacks, nullptr);

    EXPECT_CALL(*g_btgattClientInterfaceMock, RegisterClient(_, _))
        .WillOnce(Invoke([](const STACK::bluetooth::Uuid &uuid, bool eattSupport) -> bt_status_t {
            RegisterClientCallbackAsync(TEST_CLIENT_IF, 0);
            return BT_STATUS_SUCCESS;
        }));
    g_callback = std::make_shared<GattClientCallbackMock>();
    g_appId = g_gattClientService->RegisterApplication(g_callback, DUMMY_ADDRESS, 0);
    WaitGattThreadIdle();
    HILOGI("appId = %{public}d", g_appId);
    ASSERT_EQ(g_appId, TEST_CLIENT_IF);
    HILOGI("GattClientServiceCovTest SetUpTestCase end");
}

void GattClientServiceCovTest::TearDownTestCase(void)
{
    if (g_gattClientService != nullptr) {
        if (g_btgattClientInterfaceMock != nullptr) {
            EXPECT_CALL(*g_btgattClientInterfaceMock, UnregisterClient(_))
                .WillRepeatedly(Return(BT_STATUS_SUCCESS));
        }
        g_gattClientService->DeregisterApplication(g_appId);
        WaitGattThreadIdle();
        g_gattClientService->Disable();
        WaitGattThreadIdle();
    }
    UnRegisterGattClientInterfaceMock();
    g_gattClientService = nullptr;
    g_callback = nullptr;
    if (g_btgattClientInterfaceMock != nullptr) {
        delete g_btgattClientInterfaceMock;
        g_btgattClientInterfaceMock = nullptr;
    }
    WaitGattThreadIdle();
    g_host = nullptr;
    utility::CloseAllTimer();
    std::this_thread::sleep_for(WAIT_100MS);
}

void GattClientServiceCovTest::SetUp()
{
}

void GattClientServiceCovTest::TearDown()
{
    // Drop any connection state and the restricted flag so cases do not depend on execution order.
    if (g_btgattCallbacks != nullptr && g_btgattCallbacks->client != nullptr) {
        g_btgattCallbacks->client->close_cb(TEST_CONN_ID, STACK_SUCCESS_STATUS, TEST_CLIENT_IF,
            STACK::RawAddress(), 0);
    }
    if (AdapterManager::GetInstance() != nullptr) {
        AdapterManager::GetInstance()->SetBluetoothRestrictedFlagOnly(false);
    }
    WaitGattThreadIdle();
}

/**
 * @tc.name: gatt_client_service_cov_RegisterCallbackFailure_001
 * @tc.desc: Verify a failed register callback releases the observer and a late callback is ignored.
 * @tc.type: FUNC
 */
HWTEST_F(GattClientServiceCovTest, gatt_client_service_cov_RegisterCallbackFailure_001, TestSize.Level1)
{
    HILOGI("gatt_client_service_cov_RegisterCallbackFailure_001 start");
    EXPECT_CALL(*g_btgattClientInterfaceMock, RegisterClient(_, _))
        .WillOnce(Invoke([](const STACK::bluetooth::Uuid &uuid, bool eattSupport) -> bt_status_t {
            RegisterClientCallbackAsync(TEST_SECOND_CLIENT_IF, TEST_FAILURE_STATUS);
            return BT_STATUS_SUCCESS;
        }));
    int ret = g_gattClientService->RegisterApplication(g_callback, OTHER_ADDRESS, 0);
    WaitGattThreadIdle();
    EXPECT_EQ(ret, GattStatus::GATT_FAILURE);
    EXPECT_TRUE(g_gattClientService->GetConnectedDevice(TEST_SECOND_CLIENT_IF).empty());
    EXPECT_EQ(g_gattClientService->GetAllDevice().size(), static_cast<size_t>(1));

    // The observer has been released; a late callback must be dropped without touching the promise.
    if (g_btgattCallbacks != nullptr && g_btgattCallbacks->client != nullptr) {
        g_btgattCallbacks->client->register_client_cb(0, TEST_SECOND_CLIENT_IF,
            STACK::bluetooth::Uuid::GetRandom());
    }
    WaitGattThreadIdle();
    HILOGI("gatt_client_service_cov_RegisterCallbackFailure_001 end");
}

/**
 * @tc.name: gatt_client_service_cov_ConnectWhenRestricted_002
 * @tc.desc: Verify Connect is allowed for a system/native caller while Bluetooth is in restricted state.
 * @tc.type: FUNC
 */
HWTEST_F(GattClientServiceCovTest, gatt_client_service_cov_ConnectWhenRestricted_002, TestSize.Level1)
{
    HILOGI("gatt_client_service_cov_ConnectWhenRestricted_002 start");
    AdapterManager::GetInstance()->SetBluetoothRestrictedFlagOnly(true);
    int ret = g_gattClientService->Connect(g_appId, false);
    AdapterManager::GetInstance()->SetBluetoothRestrictedFlagOnly(false);
    EXPECT_EQ(ret, GattStatus::GATT_SUCCESS);
    WaitGattThreadIdle();
    g_gattClientService->Disconnect(g_appId);
    WaitGattThreadIdle();
    HILOGI("gatt_client_service_cov_ConnectWhenRestricted_002 end");
}

/**
 * @tc.name: gatt_client_service_cov_SetPhyInvalidParam_003
 * @tc.desc: Verify SetPhy rejects out-of-range phy options and tx/rx phy values.
 * @tc.type: FUNC
 */
HWTEST_F(GattClientServiceCovTest, gatt_client_service_cov_SetPhyInvalidParam_003, TestSize.Level1)
{
    HILOGI("gatt_client_service_cov_SetPhyInvalidParam_003 start");
    int32_t phy1M = static_cast<int32_t>(BLE_PHY_1M);
    int32_t invalidOption = static_cast<int32_t>(BLE_PHY_CODED_S8) + 1;
    int ret = g_gattClientService->SetPhy(g_appId, phy1M, phy1M, invalidOption);
    EXPECT_EQ(ret, Bluetooth::BT_ERR_INVALID_PARAM);
    ret = g_gattClientService->SetPhy(g_appId, phy1M, phy1M, -1);
    EXPECT_EQ(ret, Bluetooth::BT_ERR_INVALID_PARAM);

    ret = g_gattClientService->SetPhy(g_appId, 0, phy1M, 0);
    EXPECT_EQ(ret, Bluetooth::BT_ERR_INVALID_PARAM);
    ret = g_gattClientService->SetPhy(g_appId, TEST_INVALID_PHY, phy1M, 0);
    EXPECT_EQ(ret, Bluetooth::BT_ERR_INVALID_PARAM);
    ret = g_gattClientService->SetPhy(g_appId, phy1M, 0, 0);
    EXPECT_EQ(ret, Bluetooth::BT_ERR_INVALID_PARAM);
    ret = g_gattClientService->SetPhy(g_appId, phy1M, TEST_INVALID_PHY, 0);
    EXPECT_EQ(ret, Bluetooth::BT_ERR_INVALID_PARAM);
    HILOGI("gatt_client_service_cov_SetPhyInvalidParam_003 end");
}

/**
 * @tc.name: gatt_client_service_cov_SetPhyAndConnectedState_004
 * @tc.desc: Verify SetPhy with valid phy parameters and GetConnectedState for a connected server device.
 * @tc.type: FUNC
 */
HWTEST_F(GattClientServiceCovTest, gatt_client_service_cov_SetPhyAndConnectedState_004, TestSize.Level1)
{
    HILOGI("gatt_client_service_cov_SetPhyAndConnectedState_004 start");
    int32_t phy1M = static_cast<int32_t>(BLE_PHY_1M);
    EXPECT_CALL(*g_btgattClientInterfaceMock, SetPreferredPhy(_, _, _, _))
        .WillOnce(Return(BT_STATUS_SUCCESS));
    int ret = g_gattClientService->SetPhy(g_appId, phy1M, phy1M, 0);
    EXPECT_EQ(ret, GattStatus::GATT_SUCCESS);
    WaitGattThreadIdle();

    BluetoothStateManager::GetInstance()->AddServerDeviceList(DUMMY_ADDRESS.GetAddress());
    EXPECT_EQ(g_gattClientService->GetConnectedState(DUMMY_ADDRESS),
        static_cast<int>(BTConnectState::CONNECTED));
    EXPECT_EQ(g_gattClientService->GetConnectedState(OTHER_ADDRESS),
        static_cast<int>(BTConnectState::DISCONNECTED));
    BluetoothStateManager::GetInstance()->RemoveServerDeviceList(DUMMY_ADDRESS.GetAddress());
    HILOGI("gatt_client_service_cov_SetPhyAndConnectedState_004 end");
}

/**
 * @tc.name: gatt_client_service_cov_WriteNoRespond_005
 * @tc.desc: Verify WriteCharacteristic without response reports failure when the stack write fails.
 * @tc.type: FUNC
 */
HWTEST_F(GattClientServiceCovTest, gatt_client_service_cov_WriteNoRespond_005, TestSize.Level1)
{
    HILOGI("gatt_client_service_cov_WriteNoRespond_005 start");
    EXPECT_CALL(*g_btgattClientInterfaceMock, WriteCharacteristic(_, _, _, _, _))
        .WillOnce(Return(BT_STATUS_FAIL));
    EXPECT_CALL(*g_callback, OnCharacteristicWrite(GattStatus::GATT_FAILURE, _, _)).Times(1);
    Characteristic characteristic(TEST_HANDLE);
    int ret = g_gattClientService->WriteCharacteristic(g_appId, characteristic, true, true);
    EXPECT_EQ(ret, GattStatus::GATT_SUCCESS);
    WaitGattThreadIdle();
    HILOGI("gatt_client_service_cov_WriteNoRespond_005 end");
}

/**
 * @tc.name: gatt_client_service_cov_WriteNoRespondCongestion_006
 * @tc.desc: Verify a no-response write that reports congestion returns the congestion error code.
 * @tc.type: FUNC
 */
HWTEST_F(GattClientServiceCovTest, gatt_client_service_cov_WriteNoRespondCongestion_006, TestSize.Level1)
{
    HILOGI("gatt_client_service_cov_WriteNoRespondCongestion_006 start");
    g_btgattCallbacks->client->open_cb(TEST_CONN_ID, STACK_SUCCESS_STATUS, TEST_CLIENT_IF,
        STACK::RawAddress());
    WaitGattThreadIdle();

    btgatt_rsp_params_t rsp {};
    EXPECT_CALL(*g_btgattClientInterfaceMock, WriteCharacteristic(_, _, _, _, _))
        .WillOnce(Invoke([&rsp](int connId, uint16_t handle, int writeType, int authReq,
            std::vector<uint8_t> value) -> bt_status_t {
            // Report congestion synchronously so the pending no-response write completes before waiting.
            if (g_btgattCallbacks != nullptr && g_btgattCallbacks->client != nullptr) {
                g_btgattCallbacks->client->write_characteristic_cb(connId, STACK::GATT_CONGESTED, handle, rsp);
            }
            return BT_STATUS_SUCCESS;
        }));
    EXPECT_CALL(*g_callback, OnCharacteristicWrite(GattStatus::GATT_CONGESTION, _, _)).Times(1);
    Characteristic characteristic(TEST_HANDLE);
    int ret = g_gattClientService->WriteCharacteristic(g_appId, characteristic, true, true);
    EXPECT_EQ(ret, Bluetooth::BT_ERR_GATT_CONNECTION_CONGESTED);
    WaitGattThreadIdle();
    HILOGI("gatt_client_service_cov_WriteNoRespondCongestion_006 end");
}
}  // namespace bluetooth
}  // namespace OHOS
