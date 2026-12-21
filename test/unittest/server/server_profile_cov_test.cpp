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
#include <string>
#include <vector>

#include "adapter_config.h"
#include "adapter_manager.h"
#include "ble_adapter.h"
#include "bluetooth_access_token_mock.h"
#include "bluetooth_a2dp_source_server.h"
#include "bluetooth_a2dp_src_observer_stub.h"
#include "bluetooth_errorcode.h"
#include "bluetooth_gatt_server_server.h"
#include "bluetooth_log.h"
#include "btcommon/timer_manager.h"
#include "class_creator.h"
#include "classic_adapter.h"
#include "permission_manager.h"

using namespace testing::ext;
using namespace OHOS::bluetooth;

namespace OHOS {
namespace Bluetooth {
namespace {
constexpr char TEST_ADDR[] = "11:22:33:44:55:66";
constexpr int32_t TEST_APP_ID = 1;
constexpr int32_t TEST_APP_ID_ZERO = 0;
constexpr int32_t TEST_STATE_SENTINEL = -1;
constexpr int32_t TEST_STATE_OFF = 0;
constexpr int32_t TEST_CONNECT_STRATEGY = 0;
constexpr int32_t TEST_AUTO_PLAY_DURATION = 0;
constexpr int32_t TEST_PHY_TX = 0;
constexpr int32_t TEST_PHY_RX = 0;
constexpr int32_t TEST_PHY_OPTIONS = 0;
constexpr int32_t TEST_RESPONSE = 1;
constexpr uint32_t TEST_FRAME_SIZE = 1;
constexpr uint8_t TEST_FRAME_BYTE = 0x00;
constexpr int32_t TEST_VIRTUAL_DEVICE_ACTION = 0;
constexpr int32_t TEST_SESSIONS_ID = 0;
}  // namespace

class A2dpSrcObserverCovStub : public BluetoothA2dpSrcObserverStub {
public:
    void OnConnectionStateChanged(const RawAddress &device, int state, int cause) override {}
    void OnPlayingStatusChanged(const RawAddress &device, int playingState, int error) override {}
    void OnConfigurationChanged(const RawAddress &device, const BluetoothA2dpCodecInfo &info, int error) override {}
    void OnMediaStackChanged(const RawAddress &device, int action) override {}
    A2dpSrcObserverCovStub() = default;
    ~A2dpSrcObserverCovStub() override = default;
};

static void *BleAdapterCreate(void)
{
    return new BleAdapter();
}

static void *ClassicAdapterCreate(void)
{
    return new ClassicAdapter();
}

class ServerProfileCovTest : public testing::Test {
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
        AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
            bluetooth::BTStateID::STATE_TURN_OFF);
    }

    static void TearDownTestSuite()
    {
        AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
            bluetooth::BTStateID::STATE_TURN_OFF);
        AdapterManager::GetInstance()->SetBluetoothRestrictedFlagOnly(false);
        utility::CloseAllTimer();
    }
};

/**
 * @tc.number: ServerProfileCovTest_A2dpSourceConnect_00100
 * @tc.name: ServerProfileCovTest_A2dpSourceConnect_00100
 * @tc.desc: A2DP source observer registration and connection playback APIs without a started profile service
 */
HWTEST_F(ServerProfileCovTest, A2dpSourceConnect_00100, TestSize.Level1)
{
    // Null observers are ignored, while a valid observer can be registered and removed repeatedly.
    auto a2dpServer = std::make_unique<BluetoothA2dpSourceServer>();
    sptr<A2dpSrcObserverCovStub> nullObserver = nullptr;
    a2dpServer->RegisterObserver(nullObserver);
    a2dpServer->DeregisterObserver(nullObserver);
    sptr<A2dpSrcObserverCovStub> observer = new A2dpSrcObserverCovStub();
    a2dpServer->RegisterObserver(observer);
    a2dpServer->DeregisterObserver(observer);
    a2dpServer->DeregisterObserver(observer);

    // Without a started A2DP source service, connection and playback requests fail with the internal error.
    bluetooth::RawAddress addr(TEST_ADDR);
    EXPECT_EQ(a2dpServer->Connect(addr), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(a2dpServer->Disconnect(addr), BT_ERR_INTERNAL_ERROR);
    int32_t state = TEST_STATE_SENTINEL;
    EXPECT_EQ(a2dpServer->GetDeviceState(addr, state), BT_ERR_INTERNAL_ERROR);
    std::vector<int32_t> states = {TEST_STATE_OFF};
    std::vector<bluetooth::RawAddress> rawAddrs;
    EXPECT_EQ(a2dpServer->GetDevicesByStates(states, rawAddrs), BT_ERR_INTERNAL_ERROR);
    EXPECT_TRUE(rawAddrs.empty());
    EXPECT_EQ(a2dpServer->GetPlayingState(addr, state), BT_ERR_INTERNAL_ERROR);
    int32_t strategy = TEST_CONNECT_STRATEGY;
    EXPECT_EQ(a2dpServer->SetConnectStrategy(addr, TEST_CONNECT_STRATEGY), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(a2dpServer->GetConnectStrategy(addr, strategy), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(a2dpServer->SetActiveSinkDevice(addr), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(a2dpServer->StartPlaying(addr), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(a2dpServer->SuspendPlaying(addr), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(a2dpServer->StopPlaying(addr), BT_ERR_INTERNAL_ERROR);
}

/**
 * @tc.number: ServerProfileCovTest_A2dpSourceCodec_00100
 * @tc.name: ServerProfileCovTest_A2dpSourceCodec_00100
 * @tc.desc: A2DP source codec, rendering, auto-play and virtual device APIs without a started profile service
 */
HWTEST_F(ServerProfileCovTest, A2dpSourceCodec_00100, TestSize.Level1)
{
    // Codec, frame writing, render and offload queries need the started service and report the internal error.
    auto a2dpServer = std::make_unique<BluetoothA2dpSourceServer>();
    bluetooth::RawAddress addr(TEST_ADDR);
    BluetoothA2dpCodecInfo info;
    EXPECT_EQ(a2dpServer->SetCodecPreference(addr, info), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(a2dpServer->GetCodecPreference(addr, info), BT_ERR_INTERNAL_ERROR);
    (void)a2dpServer->GetCodecStatus(addr);
    a2dpServer->SwitchOptionalCodecs(addr, true);
    a2dpServer->SwitchOptionalCodecs(addr, false);
    EXPECT_EQ(a2dpServer->GetOptionalCodecsSupportState(addr), BT_ERR_INTERNAL_ERROR);
    uint8_t frame = TEST_FRAME_BYTE;
    EXPECT_EQ(a2dpServer->WriteFrame(&frame, TEST_FRAME_SIZE), BT_ERR_INTERNAL_ERROR);
    uint32_t delayValue = 0;
    uint64_t sendDataSize = 0;
    uint32_t timeStamp = 0;
    EXPECT_EQ(a2dpServer->GetRenderPosition(addr, delayValue, sendDataSize, timeStamp), BT_ERR_INTERNAL_ERROR);
    std::vector<int32_t> sessionsId = {TEST_SESSIONS_ID};
    EXPECT_EQ(a2dpServer->OffloadStartPlaying(addr, sessionsId), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(a2dpServer->OffloadStopPlaying(addr, sessionsId), BT_ERR_INTERNAL_ERROR);
    (void)a2dpServer->GetOffloadCodecStatus(addr);
    EXPECT_EQ(a2dpServer->EnableAutoPlay(addr), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(a2dpServer->DisableAutoPlay(addr, TEST_AUTO_PLAY_DURATION), BT_ERR_INTERNAL_ERROR);
    int32_t duration = TEST_AUTO_PLAY_DURATION;
    EXPECT_EQ(a2dpServer->GetAutoPlayDisabledDuration(addr, duration), BT_ERR_INTERNAL_ERROR);
    std::vector<std::string> virtualDevices;
    a2dpServer->GetVirtualDeviceList(virtualDevices);
    EXPECT_TRUE(virtualDevices.empty());
    a2dpServer->UpdateVirtualDevice(TEST_VIRTUAL_DEVICE_ACTION, TEST_ADDR);
}

/**
 * @tc.number: ServerProfileCovTest_GattServerStateGate_00100
 * @tc.name: ServerProfileCovTest_GattServerStateGate_00100
 * @tc.desc: GATT server rejects state-gated requests while BLE is off and reports the missing service with BLE on
 */
HWTEST_F(ServerProfileCovTest, GattServerStateGate_00100, TestSize.Level1)
{
    // BLE is explicitly off for this case.
    AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
        bluetooth::BTStateID::STATE_TURN_OFF);
    auto gattServer = std::make_unique<BluetoothGattServerServer>();
    BluetoothGattService service;
    BluetoothGattDevice device;
    BluetoothGattCharacteristic characteristic;
    BluetoothGattDescriptor descriptor;

    // Requests that do not check the BLE half state report the missing service.
    EXPECT_EQ(gattServer->RemoveService(TEST_APP_ID, service), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(gattServer->ClearServices(TEST_APP_ID), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(gattServer->DeregisterApplication(TEST_APP_ID), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(gattServer->CancelConnection(TEST_APP_ID_ZERO, device), BT_ERR_INTERNAL_ERROR);

    // State-gated requests are rejected by the half-state check before reaching the service.
    EXPECT_EQ(gattServer->AddService(TEST_APP_ID, &service), BT_ERR_INVALID_STATE);
    EXPECT_NE(gattServer->Connect(TEST_APP_ID_ZERO, device, true), BT_NO_ERROR);
    EXPECT_EQ(gattServer->Connect(TEST_APP_ID_ZERO, device, true), BT_ERR_INVALID_STATE);
    EXPECT_EQ(gattServer->NotifyClient(device, &characteristic, false, false), BT_ERR_INVALID_STATE);
    EXPECT_EQ(gattServer->RespondCharacteristicRead(device, &characteristic, TEST_RESPONSE), BT_ERR_INVALID_STATE);
    EXPECT_EQ(gattServer->RespondCharacteristicWrite(device, characteristic, TEST_RESPONSE), BT_ERR_INVALID_STATE);
    EXPECT_EQ(gattServer->RespondDescriptorRead(device, &descriptor, TEST_RESPONSE), BT_ERR_INVALID_STATE);
    EXPECT_EQ(gattServer->RespondDescriptorWrite(device, descriptor, TEST_RESPONSE), BT_ERR_INVALID_STATE);
    EXPECT_EQ(gattServer->SetPhy(TEST_APP_ID, TEST_ADDR, TEST_PHY_TX, TEST_PHY_RX, TEST_PHY_OPTIONS),
        BT_ERR_INVALID_STATE);
    EXPECT_EQ(gattServer->ReadPhy(TEST_APP_ID, TEST_ADDR), BT_ERR_INVALID_STATE);
    int state = TEST_STATE_SENTINEL;
    EXPECT_EQ(gattServer->GetConnectedState(TEST_ADDR, state), BT_ERR_INVALID_STATE);
}

/**
 * @tc.number: ServerProfileCovTest_GattServerWithoutService_00100
 * @tc.name: ServerProfileCovTest_GattServerWithoutService_00100
 * @tc.desc: With BLE on and no started GATT server service the state-gated requests report the missing service
 */
HWTEST_F(ServerProfileCovTest, GattServerWithoutService_00100, TestSize.Level1)
{
    // Turn BLE on so the half-state gate passes and the missing service guard is reached.
    AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
        bluetooth::BTStateID::STATE_TURN_ON);
    auto gattServer = std::make_unique<BluetoothGattServerServer>();
    BluetoothGattService service;
    BluetoothGattDevice device;
    BluetoothGattCharacteristic characteristic;
    BluetoothGattDescriptor descriptor;

    // Every state-gated request now reports the missing GATT server service.
    EXPECT_EQ(gattServer->AddService(TEST_APP_ID, &service), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(gattServer->Connect(TEST_APP_ID_ZERO, device, true), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(gattServer->NotifyClient(device, &characteristic, false, false), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(gattServer->RespondCharacteristicRead(device, &characteristic, TEST_RESPONSE), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(gattServer->RespondCharacteristicWrite(device, characteristic, TEST_RESPONSE), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(gattServer->RespondDescriptorRead(device, &descriptor, TEST_RESPONSE), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(gattServer->RespondDescriptorWrite(device, descriptor, TEST_RESPONSE), BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(gattServer->SetPhy(TEST_APP_ID, TEST_ADDR, TEST_PHY_TX, TEST_PHY_RX, TEST_PHY_OPTIONS),
        BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(gattServer->ReadPhy(TEST_APP_ID, TEST_ADDR), BT_ERR_INTERNAL_ERROR);
    // Without a service a device is reported as disconnected.
    int state = TEST_STATE_SENTINEL;
    EXPECT_EQ(gattServer->GetConnectedState(TEST_ADDR, state), BT_NO_ERROR);
    EXPECT_EQ(state, static_cast<int32_t>(BTConnectState::DISCONNECTED));
    EXPECT_NE(state, TEST_STATE_SENTINEL);

    AdapterManager::GetInstance()->UpdateBluetoothState(bluetooth::BTTransport::ADAPTER_BLE,
        bluetooth::BTStateID::STATE_TURN_OFF);
}
}  // namespace Bluetooth
}  // namespace OHOS
