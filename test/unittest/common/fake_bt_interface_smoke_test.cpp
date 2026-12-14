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

#include "adapter_manager.h"
#include "bluetooth_hw_interface.h"
#include "fake_bt_interface.h"
#include "fake_hwif_interface.h"
#include "fake_profile_a2dp.h"
#include "fake_profile_avrcp_ct.h"
#include "fake_profile_avrcp_tg.h"
#include "fake_profile_gatt_client.h"
#include "fake_profile_gatt_server.h"
#include "fake_profile_headset.h"
#include "fake_profile_hfp_client.h"
#include "fake_profile_hid_device.h"
#include "fake_profile_hid_host.h"
#include "fake_profile_pan.h"
#include "fake_profile_sdp.h"
#include "fake_profile_sock.h"

using namespace OHOS::Bluetooth;
using namespace OHOS::bluetooth;
using namespace OHOS::Bluetooth::Test;

namespace {
class FakeBtInterfaceSmokeTest : public testing::Test {
protected:
    void SetUp() override
    {
        fake_.Reset();
    }

    void TearDown() override
    {
        if (fake_.IsInstalled()) {
            fake_.Uninstall();
        }
        fake_.ClearProfileInterfaces();
    }

    FakeBtInterface fake_;
};

int g_a2dpConnSection = 0;

void OnA2dpConnectionState(const ::RawAddress &address, btav_connection_state_t state)
{
    g_a2dpConnSection++;
}
}  // namespace

TEST_F(FakeBtInterfaceSmokeTest, InstallIsVisibleToProduct)
{
    fake_.Install();

    EXPECT_EQ(AdapterManager::GetInstance()->getBluetoothInterface(), fake_.Get());
    EXPECT_TRUE(fake_.IsInstalled());
}

TEST_F(FakeBtInterfaceSmokeTest, ProfileInterfaceIsDispatchedByProfileId)
{
    fake_.Install();
    int headsetPlaceholder = 0;
    int a2dpPlaceholder = 0;
    fake_.SetProfileInterface(BT_PROFILE_HANDSFREE_ID, &headsetPlaceholder);
    fake_.SetProfileInterface(BT_PROFILE_ADVANCED_AUDIO_ID, &a2dpPlaceholder);

    EXPECT_EQ(fake_.Get()->get_profile_interface(BT_PROFILE_HANDSFREE_ID), &headsetPlaceholder);
    EXPECT_EQ(fake_.Get()->get_profile_interface(BT_PROFILE_ADVANCED_AUDIO_ID), &a2dpPlaceholder);
    EXPECT_EQ(fake_.Get()->get_profile_interface(BT_PROFILE_PAN_ID), nullptr);
}

TEST_F(FakeBtInterfaceSmokeTest, InitCapturesProductCallbacks)
{
    fake_.Install();
    bt_callbacks_t callbacks {};
    callbacks.size = sizeof(bt_callbacks_t);

    EXPECT_EQ(fake_.Get()->init(&callbacks, false, false, 0, nullptr, false), BT_STATUS_SUCCESS);
    EXPECT_EQ(fake_.GetCallbacks(), &callbacks);
    EXPECT_EQ(fake_.InitCalls(), 1);

    fake_.Get()->cleanup();
    EXPECT_EQ(fake_.GetCallbacks(), nullptr);
}

TEST_F(FakeBtInterfaceSmokeTest, EnableAndDisableResultsAreConfigurable)
{
    fake_.Install();
    fake_.SetEnableResult(BT_STATUS_FAIL);
    fake_.SetDisableResult(BT_STATUS_NOT_READY);

    EXPECT_EQ(fake_.Get()->enable(), BT_STATUS_FAIL);
    EXPECT_EQ(fake_.Get()->disable(), BT_STATUS_NOT_READY);
    EXPECT_EQ(fake_.EnableCalls(), 1);
    EXPECT_EQ(fake_.DisableCalls(), 1);
}

TEST_F(FakeBtInterfaceSmokeTest, UninstallClearsProductView)
{
    fake_.Install();
    fake_.Uninstall();

    EXPECT_EQ(AdapterManager::GetInstance()->getBluetoothInterface(), nullptr);
    EXPECT_FALSE(fake_.IsInstalled());
}

TEST_F(FakeBtInterfaceSmokeTest, UninstallKeepsAnotherFakeInPlace)
{
    auto first = std::make_unique<FakeBtInterface>();
    first->Install();
    FakeBtInterface second;
    second.Install();
    EXPECT_EQ(AdapterManager::GetInstance()->getBluetoothInterface(), second.Get());

    first->Uninstall();
    EXPECT_EQ(AdapterManager::GetInstance()->getBluetoothInterface(), second.Get());

    second.Uninstall();
    EXPECT_EQ(AdapterManager::GetInstance()->getBluetoothInterface(), nullptr);
}

TEST_F(FakeBtInterfaceSmokeTest, UnboundVtableSlotsHaveSafeDefaults)
{
    fake_.Install();

    EXPECT_NE(fake_.Get()->start_discovery, nullptr);
    EXPECT_NE(fake_.Get()->create_bond, nullptr);
    EXPECT_NE(fake_.Get()->get_remote_device_properties, nullptr);
    EXPECT_EQ(fake_.Get()->start_discovery(), BT_STATUS_SUCCESS);
    EXPECT_EQ(fake_.Get()->obfuscate_address(::RawAddress()), std::string());
    EXPECT_EQ(fake_.Get()->get_avrcp_service(), nullptr);
}

TEST_F(FakeBtInterfaceSmokeTest, ProductCallbackPathRunsWithInstalledFake)
{
    fake_.Install();
    // Product code may invoke its static adapter callback; with the fake in place
    // the call must not touch a null stack and must leave the fake installed.
    AdapterManager::GetInstance()->AdapterStateChangedCb(BT_STATE_ON);

    EXPECT_EQ(AdapterManager::GetInstance()->getBluetoothInterface(), fake_.Get());
}

TEST(FakeHwInterfaceSmokeTest, ProductInitCallsFakeVtable)
{
    FakeHwInterface hw;
    BluetoothHwInterface::GetInstance()->SetBtHwInterface(nullptr);

    EXPECT_TRUE(BluetoothHwInterface::GetInstance()->InitBtHwInterface(hw.Get()));
    EXPECT_EQ(hw.InitCalls(), 1);
    EXPECT_EQ(BluetoothHwInterface::GetInstance()->GetBtHwInterface(), hw.Get());

    hw.Uninstall();
    EXPECT_EQ(BluetoothHwInterface::GetInstance()->GetBtHwInterface(), nullptr);
}

TEST(FakeA2dpInterfaceSmokeTest, SourceInitCapturesCallbacks)
{
    FakeA2dpSourceInterface a2dp;
    btav_source_callbacks_t callbacks {};
    callbacks.size = sizeof(btav_source_callbacks_t);

    EXPECT_EQ(a2dp.Get()->init(&callbacks, 1, {}, {}), BT_STATUS_SUCCESS);
    EXPECT_EQ(a2dp.GetCallbacks(), &callbacks);
    EXPECT_EQ(a2dp.InitCalls(), 1);
    EXPECT_TRUE(a2dp.IsActive());
    a2dp.Get()->cleanup();
}

TEST(FakeA2dpInterfaceSmokeTest, FireConnectionStateDrivesCallback)
{
    FakeA2dpSourceInterface a2dp;
    btav_source_callbacks_t callbacks {};
    callbacks.size = sizeof(btav_source_callbacks_t);
    callbacks.connection_state_cb = OnA2dpConnectionState;
    EXPECT_EQ(a2dp.Get()->init(&callbacks, 1, {}, {}), BT_STATUS_SUCCESS);

    g_a2dpConnSection = 0;
    a2dp.FireConnectionState(::RawAddress(), BTAV_CONNECTION_STATE_CONNECTED);
    EXPECT_EQ(g_a2dpConnSection, 1);
}

TEST(FakeA2dpInterfaceSmokeTest, SinkResultIsConfigurable)
{
    FakeA2dpSinkInterface a2dp;
    a2dp.SetResult(BT_STATUS_FAIL);

    btav_sink_callbacks_t callbacks {};
    callbacks.size = sizeof(btav_sink_callbacks_t);
    EXPECT_EQ(a2dp.Get()->init(&callbacks, 1), BT_STATUS_FAIL);
    EXPECT_EQ(a2dp.InitCalls(), 1);
    EXPECT_EQ(a2dp.Get()->set_audio_focus_state != nullptr, true);
    EXPECT_EQ(a2dp.Get()->set_audio_track_gain != nullptr, true);
}

TEST(ProfileFakeTablesSmokeTest, AllProfileTablesAreBound)
{
    FakePanInterface pan;
    FakeHidHostInterface hidHost;
    FakeHidDeviceInterface hidDevice;
    FakeAvrcpTgInterface avrcpTarget;
    FakeAvrcpCtInterface avrcpController;
    FakeSockInterface sock;
    FakeSdpInterface sdp;
    FakeHfpClientInterface hfpClient;
    FakeGattClientInterface gattClient;
    FakeGattServerInterface gattServer;
    FakeHeadsetInterface headset;

    EXPECT_NE(pan.Get()->init, nullptr);
    EXPECT_NE(hidHost.Get()->init, nullptr);
    EXPECT_NE(hidDevice.Get()->init, nullptr);
    EXPECT_NE(avrcpTarget.Get()->init, nullptr);
    EXPECT_NE(avrcpController.Get()->init, nullptr);
    EXPECT_NE(sock.Get()->connect, nullptr);
    EXPECT_NE(sdp.Get()->init, nullptr);
    EXPECT_NE(hfpClient.Get()->init, nullptr);
    EXPECT_NE(gattClient.Get()->register_client, nullptr);
    EXPECT_NE(gattServer.Get()->register_server, nullptr);
    EXPECT_TRUE(headset.IsActive());
}

TEST(ProfileFakeInitSmokeTest, InitCapturesCallbacks)
{
    FakePanInterface pan;
    btpan_callbacks_t panCallbacks {};
    EXPECT_EQ(pan.Get()->init(&panCallbacks), BT_STATUS_SUCCESS);
    EXPECT_EQ(pan.GetCallbacks(), &panCallbacks);
    EXPECT_EQ(pan.InitCalls(), 1);

    FakeHidHostInterface hidHost;
    bthh_callbacks_t hidCallbacks {};
    EXPECT_EQ(hidHost.Get()->init(&hidCallbacks), BT_STATUS_SUCCESS);
    EXPECT_EQ(hidHost.GetCallbacks(), &hidCallbacks);

    FakeAvrcpTgInterface avrcpTarget;
    btrc_callbacks_t avrcpCallbacks {};
    EXPECT_EQ(avrcpTarget.Get()->init(&avrcpCallbacks), BT_STATUS_SUCCESS);
    EXPECT_EQ(avrcpTarget.GetCallbacks(), &avrcpCallbacks);

    FakeHeadsetInterface headset;
    EXPECT_EQ(headset.Init(nullptr, 1, true), BT_STATUS_SUCCESS);
    EXPECT_EQ(headset.InitCalls(), 1);
}