/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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
#include <cstring>
#include "bluetooth_audio_manager.h"
#include "bluetooth_audio_manager_info.h"
#include "bluetooth_host.h"
#include "bluetooth_log.h"
#include "bluetooth_errorcode.h"
#include "raw_address.h"
#include "remote_device_properties.h"
#include "class_creator.h"
#include "a2dp_src/a2dp_src_service.h"
#include "profile_service_manager.h"
#include "bluetooth_audio_framework_adapter.h"
#include "bluetooth_state_manager.h"
#include "hfp_ag/hfp_ag_defines.h"
#if !defined(BLUETOOTH_HFP_AG_ENABLE) || \
    (__has_include("telephony_observer.h") && __has_include("bluetooth_call_client.h"))
#include "hfp_ag/hfp_ag_system_interface.h"
#define BT_AUDIO_TEST_HAS_HFP_SYSTEM_INTERFACE
#endif
#include "refuse_play_helper.h"
#include "thread_util.h"
#include "btcommon/timer_manager.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::Bluetooth;

namespace OHOS {
namespace bluetooth {
static BluetoothHost *host_;

constexpr int TIME = 2;
constexpr int DOUBLE_REMOVE_CHECK_TIME = 2000;
constexpr int MAX_RESUME_PLAY_TIME_SIMPLE = 180000L; // 180s
const std::string DEVICE_AUDIO_MANAGER_PATH = "/data/service/el1/public/bluetooth/bluetooth_audio_manager_config.xml";

constexpr int64_t TEST_PAUSE_TIME = 1000;
constexpr int64_t TEST_TIME_STEP = 500;

void *A2dpSrcServiceCreate(void)
{
    return new A2dpSrcService();
}

static void EnsureProfileService(const std::string &serviceName)
{
    auto manager = ProfileServiceManager::GetInstance();
    if (manager->GetProfileService(serviceName) == nullptr) {
        manager->SetProfileService(bluetooth::BTTransport::ADAPTER_BREDR, serviceName);
    }
}

class A2dpMediaObserver : public IA2dpObserver {
public:
    void OnMediaStackChanged(const RawAddress &, int action) override { actions.push_back(action); }
    std::vector<int> actions;
};

static void SetA2dpDeviceConnected(A2dpService *a2dpService, const std::string &address)
{
    a2dpService->DeleteDeviceFromList(RawAddress(address));
    auto deviceInfo = std::make_shared<A2dpDeviceInfo>(RawAddress(address));
    deviceInfo->SetConnectState(static_cast<int>(BTConnectState::CONNECTED));
    a2dpService->AddDeviceToList(address, deviceInfo);
}

static void RunPauseCase(A2dpService *a2dpService, BluetoothStateManager *stateManager,
    RefusePlayHelper *helper, const std::string &pendingAddr, const std::string &activeAddr,
    int hfpState, bool kept)
{
    a2dpService->activeDevice_ = RawAddress(activeAddr);
    stateManager->SetRemoteDeviceHfpAgState("", hfpState);
    TimeRecord timeRecord;
    timeRecord.pendingPlayTime = TEST_PAUSE_TIME;
    timeRecord.pendingPlayOffset = TEST_TIME_STEP;
    helper->mTimeRecordMap_.EnsureInsert(pendingAddr, timeRecord);
    BluetoothAudioManager::GetInstance().DealWithPauseStatus();
    TimeRecord result;
    EXPECT_TRUE(helper->mTimeRecordMap_.Find(pendingAddr, result));
    EXPECT_EQ(result.pendingPlayTime, kept ? TEST_PAUSE_TIME : DEFAULT_VALUE);
    EXPECT_EQ(result.pendingPlayOffset, kept ? TEST_TIME_STEP : DEFAULT_VALUE);
    helper->mTimeRecordMap_.Erase(pendingAddr);
}

class BluetoothAudioManagerTest : public testing::Test {
public:
    static void SetUpTestCase()
    {
        HILOGI("SetUpTestCase start");
        host_ = &BluetoothHost::GetDefaultHost();

        bool isBleEnable = host_->IsBleEnabled();
        bool isBrEnable = host_->IsBrEnabled();
        HILOGI("isBleEnable = %{public}d, isBrEnable = %{public}d", isBleEnable, isBrEnable);

        if (!isBrEnable) {
            host_->EnableBle();
            host_->EnableBt();
            sleep(TIME);
        }
        ClassFactory::RegisterClass("A2dpSrcService", A2dpSrcServiceCreate);
    }
    static void TearDownTestCase()
    {
        host_ = nullptr;
        utility::CloseAllTimer();
    }
    void SetUp()
    {
    }
    void TearDown()
    {
    }
};

/*
 * @tc.number:audio_manager_test_WearStateHiechoProcess_001
 * @tc.name: WearStateHiechoProcess
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_WearStateHiechoProcess_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_WearStateHiechoProcess_001 enter");
    std::string address = "00:01:02:03:04:05";
    RawAddress device(address);
    BluetoothAudioManager::GetInstance().WearStateHiechoProcess(device, 0xFF, 0xFF);
    BluetoothAudioManager::GetInstance().WearStateHiechoProcess(device, 0xFF, 1);
    BluetoothAudioManager::GetInstance().WearStateHiechoProcess(device, 1, 0xFF);
    BluetoothAudioManager::GetInstance().WearStateHiechoProcess(device, 1, 0);
    EXPECT_TRUE(BluetoothAudioManager::GetInstance().IsDeviceWearing(device));
    HILOGI("audio_manager_test_WearStateHiechoProcess_001 end");
}

/*
 * @tc.number:audio_manager_test_ChangeActiveForNotWearing_001
 * @tc.name: ChangeActiveForNotWearing
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_ChangeActiveForNotWearing_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_ChangeActiveForNotWearing_001 enter");
    std::string address = "00:01:02:03:04:05";
    BluetoothAudioManager::GetInstance().ChangeActiveForNotWearing(address, 1, 1);
    BluetoothAudioManager::GetInstance().ChangeActiveForNotWearing(address, 0, 0);
    RawAddress device = RawAddress(address);
    EXPECT_TRUE(BluetoothAudioManager::GetInstance().IsDeviceWearing(device));
    HILOGI("audio_manager_test_ChangeActiveForNotWearing_001 end");
}

/*
 * @tc.number:audio_manager_test_UpdateDeviceWearState_001
 * @tc.name: UpdateDeviceWearState
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_UpdateDeviceWearState_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_UpdateDeviceWearState_001 enter");
    std::string address = "00:01:02:03:04:05";
    RawAddress device(address);
    std::shared_ptr<BluetoothDevice> remoteDevice = RemoteDeviceProperties::GetInstance()->FindRemoteDevice(device);
    int32_t ret = BluetoothAudioManager::GetInstance().SetAudioManagerSupport(remoteDevice->GetAddress(), -1);
    EXPECT_EQ(ret, BluetoothAudioManager::SET_WEARDETECTION_SUCCESS);
    BluetoothAudioManager::GetInstance().UpdateDeviceWearState(remoteDevice, 0, 0);
    HILOGI("audio_manager_test_UpdateDeviceWearState_001 end");
}

/*
 * @tc.number:audio_manager_test_UpdateDeviceWearState_002
 * @tc.name: UpdateDeviceWearState
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_UpdateDeviceWearState_002, TestSize.Level1)
{
    HILOGI("audio_manager_test_UpdateDeviceWearState_002 enter");
    std::string address = "00:01:02:03:04:05";
    RawAddress device(address);
    std::shared_ptr<BluetoothDevice> remoteDevice = RemoteDeviceProperties::GetInstance()->FindRemoteDevice(device);
    int32_t ret = BluetoothAudioManager::GetInstance().SetAudioManagerSupport(remoteDevice->GetAddress(), 1);
    EXPECT_EQ(ret, BluetoothAudioManager::SET_WEARDETECTION_SUCCESS);
    BluetoothAudioManager::GetInstance().UpdateDeviceWearState(remoteDevice, 0, 0);
    HILOGI("audio_manager_test_UpdateDeviceWearState_002 end");
}

/*
 * @tc.number:audio_manager_test_UpdateDeviceWearState_003
 * @tc.name: UpdateDeviceWearState
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_UpdateDeviceWearState_003, TestSize.Level1)
{
    HILOGI("audio_manager_test_UpdateDeviceWearState_003 enter");
    std::string address = "00:01:02:03:04:05";
    RawAddress device(address);
    std::shared_ptr<BluetoothDevice> remoteDevice = RemoteDeviceProperties::GetInstance()->FindRemoteDevice(device);
    int32_t ret = BluetoothAudioManager::GetInstance().SetAudioManagerSupport(remoteDevice->GetAddress(), 0);
    EXPECT_EQ(ret, BluetoothAudioManager::SET_WEARDETECTION_SUCCESS);
    BluetoothAudioManager::GetInstance().UpdateDeviceWearState(remoteDevice, 0, 0);
    HILOGI("audio_manager_test_UpdateDeviceWearState_003 end");
}


/*
 * @tc.number:audio_manager_test_UpdateDeviceWearStateIfSupport_001
 * @tc.name: UpdateDeviceWearStateIfSupport
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_UpdateDeviceWearStateIfSupport_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_UpdateDeviceWearStateIfSupport_001 enter");
    std::string address = "00:01:02:03:04:05";
    BluetoothAudioManager::WearingStateRecord record(false, false);
    BluetoothAudioManager::GetInstance().mAudioManagerRecordMap_.EnsureInsert(address, record);
    RawAddress device = RawAddress(address);
    EXPECT_FALSE(BluetoothAudioManager::GetInstance().IsDeviceWearing(device));
    BluetoothAudioManager::GetInstance().UpdateDeviceWearStateIfSupport(address, 1, 1);
    HILOGI("audio_manager_test_UpdateDeviceWearStateIfSupport_001 end");
}

/*
 * @tc.number:audio_manager_test_UpdateDeviceWearStateIfSupport_002
 * @tc.name: UpdateDeviceWearStateIfSupport
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_UpdateDeviceWearStateIfSupport_002, TestSize.Level1)
{
    HILOGI("audio_manager_test_UpdateDeviceWearStateIfSupport_002 enter");
    std::string address = "00:01:02:03:04:05";
    BluetoothAudioManager::WearingStateRecord record(false, false);
    std::string recordAddr = "00:01:02:07:05:A1";
    BluetoothAudioManager::GetInstance().mAudioManagerRecordMap_.EnsureInsert(recordAddr, record);
    RawAddress device = RawAddress(recordAddr);
    EXPECT_FALSE(BluetoothAudioManager::GetInstance().IsDeviceWearing(device));
    BluetoothAudioManager::GetInstance().UpdateDeviceWearStateIfSupport(address, 1, 1);
    BluetoothAudioManager::GetInstance().UpdateDeviceWearStateIfSupport(address, 0, 0);
    HILOGI("audio_manager_test_UpdateDeviceWearStateIfSupport_002 end");
}

/*
 * @tc.number:adapter_manager_test_ChangePlayStateIfNeeded_001
 * @tc.name: ChangePlayStateIfNeeded
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, adapter_manager_test_ChangePlayStateIfNeeded_001, TestSize.Level1)
{
    HILOGI("adapter_manager_test_ChangePlayStateIfNeeded_001 enter");
    std::string address = "00:01:02:03:04:05";
    BluetoothAudioManager::WearingStateRecord record(false, false);
    BluetoothAudioManager::GetInstance().ChangePlayStateIfNeeded(address, 1, record, true, false);

    BluetoothAudioManager::WearingStateRecord record1(true, true);
    ProfileServiceManager::GetInstance()->SetProfileService(bluetooth::BTTransport::ADAPTER_BREDR, "A2dpSrcService");
    BluetoothAudioManager::GetInstance().ChangePlayStateIfNeeded(address, 0, record1, true, false);
    BluetoothAudioManager::GetInstance().ChangePlayStateIfNeeded(address, 4, record1, false, false);
    BluetoothAudioManager::GetInstance().ChangePlayStateIfNeeded(address, 4, record1, true, false);

    BluetoothAudioManager::WearingStateRecord record2(false, false);
    BluetoothAudioManager::GetInstance().ChangePlayStateIfNeeded(address, 1, record2, true, false);
    BluetoothAudioManager::GetInstance().ChangePlayStateIfNeeded(address, 1, record2, false, false);

    BluetoothAudioManager::WearingStateRecord record3(false, true);
    BluetoothAudioManager::GetInstance().ChangePlayStateIfNeeded(address, 7, record3, true, false);
    RawAddress device = RawAddress(address);
    EXPECT_FALSE(BluetoothAudioManager::GetInstance().IsDeviceWearing(device));
    HILOGI("adapter_manager_test_ChangePlayStateIfNeeded_001 end");
}

/*
 * @tc.number:adapter_manager_test_SetAudioManagerSupport_001
 * @tc.name: SetAudioManagerSupport
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, adapter_manager_test_SetAudioManagerSupport_001, TestSize.Level1)
{
    HILOGI("adapter_manager_test_SetAudioManagerSupport_001 enter");
    std::string address = "00:01:02:03:04:05";
    int32_t ret = BluetoothAudioManager::GetInstance().SetAudioManagerSupport(address, false);
    EXPECT_EQ(ret, BluetoothAudioManager::SET_WEARDETECTION_SUCCESS);
    HILOGI("adapter_manager_test_SetAudioManagerSupport_001 end");
}

/*
 * @tc.number:adapter_manager_test_SetAudioManagerSupport_002
 * @tc.name: SetAudioManagerSupport
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, adapter_manager_test_SetAudioManagerSupport_002, TestSize.Level1)
{
    HILOGI("adapter_manager_test_SetAudioManagerSupport_002 enter");
    std::string address = "00:01:02:03:04:05";
    int32_t ret = BluetoothAudioManager::GetInstance().SetAudioManagerSupport(address, true);
    EXPECT_EQ(ret, BluetoothAudioManager::SET_WEARDETECTION_SUCCESS);
    HILOGI("adapter_manager_test_SetAudioManagerSupport_002 end");
}

/*
 * @tc.number:adapter_manager_test_RemoveDisconnectDevice_001
 * @tc.name: RemoveDisconnectDevice
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, adapter_manager_test_RemoveDisconnectDevice_001, TestSize.Level1)
{
    HILOGI("adapter_manager_test_RemoveDisconnectDevice_001 enter");
    std::string address = "00:01:02:03:04:05";
    BluetoothAudioManager::GetInstance().RemoveDisconnectDevice(address);
    uint8_t a2dpState = 1;
    uint8_t hfpState = 1;
    EXPECT_FALSE(BluetoothAudioManager::GetInstance().GetProfileStatus(address, a2dpState, hfpState));
    HILOGI("adapter_manager_test_RemoveDisconnectDevice_001 end");
}

/*
 * @tc.number:adapter_manager_test_IsDeviceWearing_001
 * @tc.name: IsDeviceWearing
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, adapter_manager_test_IsDeviceWearing_001, TestSize.Level1)
{
    HILOGI("adapter_manager_test_IsDeviceWearing_001 enter");
    std::string address = "00:01:02:03:04:05";
    RawAddress device = RawAddress(address);
    EXPECT_FALSE(BluetoothAudioManager::GetInstance().IsDeviceWearing(device));
    HILOGI("adapter_manager_test_IsDeviceWearing_001 end");
}

/*
 * @tc.number:adapter_manager_test_IsDeviceWearing_002
 * @tc.name: IsDeviceWearing
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, adapter_manager_test_IsDeviceWearing_002, TestSize.Level1)
{
    HILOGI("adapter_manager_test_IsDeviceWearing_002 enter");
    std::string address = "00:01:02:03:04:05";
    RawAddress device = RawAddress(address);
    std::shared_ptr<BluetoothAudioManagerInterface> it = std::make_shared<BluetoothAudioManagerInterface>();
    if (it != nullptr) {
        EXPECT_FALSE(it->IsDeviceWearing(device));
    }
    HILOGI("adapter_manager_test_IsDeviceWearing_002 end");
}

/*
 * @tc.number:adapter_manager_test_IsDeviceWearing_003
 * @tc.name: IsDeviceWearing
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, adapter_manager_test_IsDeviceWearing_003, TestSize.Level1)
{
    HILOGI("adapter_manager_test_IsDeviceWearing_003 enter");
    std::string address = "00:01:02:03:04:05";
    RawAddress device(address);
    std::shared_ptr<BluetoothDevice> remoteDevice = RemoteDeviceProperties::GetInstance()->FindRemoteDevice(device);
    BluetoothAudioManager::GetInstance().UpdateDeviceWearState(remoteDevice, false, false);
    EXPECT_FALSE(BluetoothAudioManager::GetInstance().IsDeviceWearing(device));
    bool isActiveDevWill = false;
    BluetoothAudioManager::GetInstance().ChangeActiveDeviceIfNeeded(address, true, false, isActiveDevWill);
    EXPECT_TRUE(BluetoothAudioManager::GetInstance().IsDeviceWearing(device));
    HILOGI("adapter_manager_test_IsDeviceWearing_003 end");
}

/*
 * @tc.number:adapter_manager_test_GetWearState_001
 * @tc.name: GetWearState
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, adapter_manager_test_GetWearState_001, TestSize.Level1)
{
    HILOGI("adapter_manager_test_GetWearState_001 enter");
    std::string address = "00:01:02:03:04:05";
    int support = -1;
    int res = BluetoothAudioManager::GetInstance().SetAudioManagerSupport(address, support);
    EXPECT_EQ(res, BluetoothAudioManager::SET_WEARDETECTION_SUCCESS);
    int ability = 0;
    int32_t ret = BluetoothAudioManager::GetInstance().GetWearState(address, ability);
    EXPECT_EQ(ret, NO_ERROR);
    std::shared_ptr<BluetoothAudioManagerInterface> it = std::make_shared<BluetoothAudioManagerInterface>();
    if (it != nullptr) {
        EXPECT_EQ(it->BtAudioManagerGetWearState(address, ability), NO_ERROR);
    }
    BluetoothAudioManager::GetInstance().ClearWearDetectionSupport(address);
    HILOGI("adapter_manager_test_GetWearState_001 end");
}

/*
 * @tc.number:audio_manager_test_GetAudioManagerSupport_001
 * @tc.name: GetAudioManagerSupport
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_GetAudioManagerSupport_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_GetAudioManagerSupport_001 enter");
    std::string address = "00:01:02:03:04:05";
    int support = 1;
    BluetoothAudioManager::GetInstance().ChangeActiveForSupportChange(address, support);
    int supportValue = BluetoothAudioManager::GetInstance().GetAudioManagerSupport(address);
    EXPECT_NE(supportValue, BluetoothAudioManager::SUPPORT_SYSTEM_ERROR);
    HILOGI("audio_manager_test_GetAudioManagerSupport_001 end");
}

/*
 * @tc.number:audio_manager_test_IsAudioOutputToBluetooth_001
 * @tc.name: IsAudioOutputToBluetooth
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_IsAudioOutputToBluetooth_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_IsAudioOutputToBluetooth_001 enter");
    bool res = BluetoothAudioManager::GetInstance().IsAudioOutputToBluetooth();
    EXPECT_EQ(res, false);
    HILOGI("audio_manager_test_IsAudioOutputToBluetooth_001 end");
}

/*
 * @tc.number:audio_manager_test_ShouldHandleAsWearAction_001
 * @tc.name: ShouldHandleAsWearAction
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_ShouldHandleAsWearAction_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_ShouldHandleAsWearAction_001 enter");
    std::string address = "00:01:02:03:04:05";
    bool res = BluetoothAudioManager::GetInstance().ShouldHandleAsWearAction(address, 0, 0);
    EXPECT_EQ(res, false);
    HILOGI("audio_manager_test_ShouldHandleAsWearAction_001 end");
}

/*
 * @tc.number:audio_manager_test_ShouldHandleAsWearAction_002
 * @tc.name: ShouldHandleAsWearAction
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_ShouldHandleAsWearAction_002, TestSize.Level1)
{
    HILOGI("audio_manager_test_ShouldHandleAsWearAction_002 enter");
    std::string address = "00:01:02:03:04:05";
    bool res = BluetoothAudioManager::GetInstance().ShouldHandleAsWearAction(address, 1, 1);
    EXPECT_EQ(res, false);
    HILOGI("audio_manager_test_ShouldHandleAsWearAction_002 end");
}

/*
 * @tc.number:audio_manager_test_ShouldHandleAsWearAction_003
 * @tc.name: ShouldHandleAsWearAction
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_ShouldHandleAsWearAction_003, TestSize.Level1)
{
    HILOGI("audio_manager_test_ShouldHandleAsWearAction_003 enter");
    std::string address = "00:01:02:03:04:05";
    bool res = BluetoothAudioManager::GetInstance().ShouldHandleAsWearAction(address, 1, 1);
    EXPECT_EQ(res, false);
    HILOGI("audio_manager_test_ShouldHandleAsWearAction_003 end");
}

/*
 * @tc.number:audio_manager_test_ResumePlayIfNeeded_001
 * @tc.name: ResumePlayIfNeeded
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_ResumePlayIfNeeded_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_ResumePlayIfNeeded_001 enter");
    std::string address = "00:01:02:03:04:05";
    BluetoothAudioManager::GetInstance().mPauseRecordMap.Clear();
    BluetoothAudioManager::GetInstance().ResumePlayIfNeeded(address, 1, 0);
    EXPECT_EQ(BluetoothAudioManager::GetInstance().mPauseRecordMap.Size(), 0);

    BluetoothAudioManager::GetInstance().mPauseRecordMap.EnsureInsert(address,
        BluetoothAudioManager::PauseRecord(BluetoothAudioManagerInfo::PAUSE_NO_NEED,
        GetTimeStamp() - MAX_RESUME_PLAY_TIME_SIMPLE));
    BluetoothAudioManager::GetInstance().ResumePlayIfNeeded(address,
        BluetoothAudioManagerInfo::ACTION_ADD_DOUBLE, GetTimeStamp());
    EXPECT_EQ(BluetoothAudioManager::GetInstance().mPauseRecordMap.Size(), 0);

    BluetoothAudioManager::GetInstance().mPauseRecordMap.EnsureInsert(address,
        BluetoothAudioManager::PauseRecord(BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_LEFT,
        GetTimeStamp() - MAX_RESUME_PLAY_TIME_SIMPLE));
    BluetoothAudioManager::GetInstance().ResumePlayIfNeeded(address,
        BluetoothAudioManagerInfo::ACTION_NONE, GetTimeStamp());
    EXPECT_EQ(BluetoothAudioManager::GetInstance().mPauseRecordMap.Size(), 0);

    BluetoothAudioManager::GetInstance().mPauseRecordMap.EnsureInsert(address,
        BluetoothAudioManager::PauseRecord(BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_LEFT,
        GetTimeStamp() - MAX_RESUME_PLAY_TIME_SIMPLE - DOUBLE_REMOVE_CHECK_TIME));
    BluetoothAudioManager::GetInstance().ResumePlayIfNeeded(address,
        BluetoothAudioManagerInfo::ACTION_NONE, GetTimeStamp());
    EXPECT_EQ(BluetoothAudioManager::GetInstance().mPauseRecordMap.Size(), 0);

    BluetoothAudioManager::GetInstance().mPauseRecordMap.EnsureInsert(address,
        BluetoothAudioManager::PauseRecord(BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_LEFT,
        GetTimeStamp() - MAX_RESUME_PLAY_TIME_SIMPLE));
    BluetoothAudioManager::GetInstance().ResumePlayIfNeeded(address,
        BluetoothAudioManagerInfo::ACTION_ADD_DOUBLE, GetTimeStamp());
    EXPECT_EQ(BluetoothAudioManager::GetInstance().mPauseRecordMap.Size(), 0);

    BluetoothAudioManager::GetInstance().mPauseRecordMap.EnsureInsert(address,
        BluetoothAudioManager::PauseRecord(BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_DOUBLE,
        GetTimeStamp() - DOUBLE_REMOVE_CHECK_TIME));
    BluetoothAudioManager::GetInstance().ResumePlayIfNeeded(address,
        BluetoothAudioManagerInfo::ACTION_NONE, GetTimeStamp());
    EXPECT_EQ(BluetoothAudioManager::GetInstance().mPauseRecordMap.Size(), 0);

    BluetoothAudioManager::GetInstance().mPauseRecordMap.EnsureInsert(address,
        BluetoothAudioManager::PauseRecord(BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_DOUBLE,
        GetTimeStamp() - MAX_RESUME_PLAY_TIME_SIMPLE - DOUBLE_REMOVE_CHECK_TIME));
    BluetoothAudioManager::GetInstance().ResumePlayIfNeeded(address,
        BluetoothAudioManagerInfo::ACTION_NONE, GetTimeStamp());
    EXPECT_EQ(BluetoothAudioManager::GetInstance().mPauseRecordMap.Size(), 0);

    HILOGI("audio_manager_test_ResumePlayIfNeeded_001 end");
}

/*
 * @tc.number:audio_manager_test_PauseMediaAndRecordIfNeeded_001
 * @tc.name: PauseMediaAndRecordIfNeeded
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_PauseMediaAndRecordIfNeeded_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_PauseMediaAndRecordIfNeeded_001 enter");
    std::string address = "00:01:02:03:04:05";
    BluetoothAudioManager::GetInstance().PauseMediaAndRecordIfNeeded(address,
        BluetoothAudioManagerInfo::PAUSE_NO_NEED, 0);
    BluetoothAudioManager::GetInstance().PauseMediaAndRecordIfNeeded(address,
        BluetoothAudioManagerInfo::PAUSE_REASON_LEFT_REMOVE_LEFT, 0);
    BluetoothAudioManager::PauseRecord pauseRecord;
    EXPECT_TRUE(BluetoothAudioManager::GetInstance().mPauseRecordMap.Find(address, pauseRecord));
    HILOGI("audio_manager_test_PauseMediaAndRecordIfNeeded_001 end");
}

/*
 * @tc.number:audio_manager_test_GetPauseReason_001
 * @tc.name: GetPauseReason
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_GetPauseReason_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_GetPauseReason_001 enter");
    std::string address = "00:01:02:03:04:05";
    int currentPlayState = 1;
    int action = 5;
    BluetoothAudioManager::WearingStateRecord record(true, false);
    int res = BluetoothAudioManager::GetInstance().GetPauseReason(address, action, record, currentPlayState);
    EXPECT_EQ(res, 1);
    HILOGI("audio_manager_test_GetPauseReason_001 end");
}

/*
 * @tc.number:audio_manager_test_GetPauseReason_002
 * @tc.name: GetPauseReason
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_GetPauseReason_002, TestSize.Level1)
{
    HILOGI("audio_manager_test_GetPauseReason_002 enter");
    std::string address = "00:01:02:03:04:05";
    int currentPlayState = 1;
    int action = 6;
    BluetoothAudioManager::WearingStateRecord record(false, true);
    int res = BluetoothAudioManager::GetInstance().GetPauseReason(address, action, record, currentPlayState);
    EXPECT_EQ(res, 2);
    HILOGI("audio_manager_test_GetPauseReason_002 end");
}

/*
 * @tc.number:audio_manager_test_GetPauseReason_003
 * @tc.name: GetPauseReason
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_GetPauseReason_003, TestSize.Level1)
{
    HILOGI("audio_manager_test_GetPauseReason_003 enter");
    std::string address = "00:01:02:03:04:05";
    int currentPlayState = 1;
    int action = 5;
    BluetoothAudioManager::WearingStateRecord record(true, true);
    int res = BluetoothAudioManager::GetInstance().GetPauseReason(address, action, record, currentPlayState);
    EXPECT_EQ(res, 3);
    HILOGI("audio_manager_test_GetPauseReason_003 end");
}

/*
 * @tc.number:audio_manager_test_GetPauseReason_004
 * @tc.name: GetPauseReason
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_GetPauseReason_004, TestSize.Level1)
{
    HILOGI("audio_manager_test_GetPauseReason_004 enter");
    std::string address = "00:01:02:03:04:05";
    int currentPlayState = 1;
    int action = 6;
    BluetoothAudioManager::WearingStateRecord record(true, true);
    int res = BluetoothAudioManager::GetInstance().GetPauseReason(address, action, record, currentPlayState);
    EXPECT_EQ(res, 4);
    HILOGI("audio_manager_test_GetPauseReason_004 end");
}

/*
 * @tc.number:audio_manager_test_GetPauseReason_005
 * @tc.name: GetPauseReason
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_GetPauseReason_005, TestSize.Level1)
{
    HILOGI("audio_manager_test_GetPauseReason_005 enter");
    std::string address = "00:01:02:03:04:05";
    int currentPlayState = 1;
    int action = 4;
    BluetoothAudioManager::WearingStateRecord record(true, true);
    int res = BluetoothAudioManager::GetInstance().GetPauseReason(address, action, record, currentPlayState);
    EXPECT_EQ(res, 5);
    HILOGI("audio_manager_test_GetPauseReason_005 end");
}

/*
 * @tc.number:audio_manager_test_GetPauseReason_006
 * @tc.name: GetPauseReason
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_GetPauseReason_006, TestSize.Level1)
{
    HILOGI("audio_manager_test_GetPauseReason_006 enter");
    std::string address = "00:01:02:03:04:05";
    int currentPlayState = 1;
    int action = -1;
    BluetoothAudioManager::WearingStateRecord record(true, true);
    int res = BluetoothAudioManager::GetInstance().GetPauseReason(address, action, record, currentPlayState);
    EXPECT_EQ(res, -1);
    HILOGI("audio_manager_test_GetPauseReason_006 end");
}

/*
 * @tc.number:audio_manager_test_GetPauseReason_007
 * @tc.name: GetPauseReason
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_GetPauseReason_007, TestSize.Level1)
{
    HILOGI("audio_manager_test_GetPauseReason_007 enter");
    std::string address = "00:01:02:03:04:05";
    int currentPlayState = 1;
    int action = -1;
    BluetoothAudioManager::WearingStateRecord record(true, true);
    int res = BluetoothAudioManager::GetInstance().GetPauseReason(address, action, record, currentPlayState);
    EXPECT_EQ(res, -1);
    HILOGI("audio_manager_test_GetPauseReason_007 end");
}

/*
 * @tc.number:audio_manager_test_GetPauseReason_008
 * @tc.name: GetPauseReason
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_GetPauseReason_008, TestSize.Level1)
{
    HILOGI("audio_manager_test_GetPauseReason_008 enter");
    std::string address = "00:01:02:03:04:05";
    int currentPlayState = 1;
    int action = -1;
    BluetoothAudioManager::WearingStateRecord record(false, false);
    int res = BluetoothAudioManager::GetInstance().GetPauseReason(address, action, record, currentPlayState);
    EXPECT_EQ(res, -1);
    HILOGI("audio_manager_test_GetPauseReason_008 end");
}

/*
 * @tc.number:audio_manager_test_GetPauseReasonNotPlaying_001
 * @tc.name: GetPauseReasonNotPlaying
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_GetPauseReasonNotPlaying_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_GetPauseReasonNotPlaying_001 enter");
    std::string address = "00:01:02:03:04:05";
    int action = -1;
    BluetoothAudioManager::WearingStateRecord record(false, false);
    BluetoothAudioManager::GetInstance().mPauseRecordMap.Clear();
    int res = BluetoothAudioManager::GetInstance().GetPauseReasonNotPlaying(address, action, record);
    EXPECT_EQ(res, -1);

    BluetoothAudioManager::GetInstance().mPauseRecordMap.EnsureInsert(address,
        BluetoothAudioManager::PauseRecord(BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_LEFT,
        GetTimeStamp() - MAX_RESUME_PLAY_TIME_SIMPLE));
    BluetoothAudioManager::WearingStateRecord record2(false, true);
    res = BluetoothAudioManager::GetInstance().GetPauseReasonNotPlaying(address,
        BluetoothAudioManagerInfo::ACTION_REMOVE_RIGHT, record2);
    EXPECT_EQ(res, BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_DOUBLE);

    BluetoothAudioManager::GetInstance().mPauseRecordMap.EnsureInsert(address,
        BluetoothAudioManager::PauseRecord(BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_RIGHT,
        GetTimeStamp() - MAX_RESUME_PLAY_TIME_SIMPLE));
    BluetoothAudioManager::WearingStateRecord record3(true, false);
    res = BluetoothAudioManager::GetInstance().GetPauseReasonNotPlaying(address,
        BluetoothAudioManagerInfo::ACTION_REMOVE_LEFT, record3);
    EXPECT_EQ(res, BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_DOUBLE);

    BluetoothAudioManager::GetInstance().mPauseRecordMap.EnsureInsert(address,
        BluetoothAudioManager::PauseRecord(BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_RIGHT,
        GetTimeStamp() - MAX_RESUME_PLAY_TIME_SIMPLE));
    BluetoothAudioManager::WearingStateRecord record4(true, false);
    res = BluetoothAudioManager::GetInstance().GetPauseReasonNotPlaying(address,
        BluetoothAudioManagerInfo::PAUSE_NO_NEED, record4);
    EXPECT_EQ(res, BluetoothAudioManagerInfo::PAUSE_NO_NEED);

    HILOGI("audio_manager_test_GetPauseReasonNotPlaying_001 end");
}

/*
 * @tc.number:audio_manager_test_IsWearDetectionSupported_001
 * @tc.name: IsWearDetectionSupported
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_IsWearDetectionSupported_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_IsWearDetectionSupported_001 enter");
    std::string address = "00:01:02:03:04:05";
    bool isActiveDevWill = false;
    BluetoothAudioManager::GetInstance().ChangeActiveDeviceIfNeeded(address, false, false, isActiveDevWill);
    RawAddress device(address);
    bool isSupport = false;
    int ret = BluetoothAudioManager::GetInstance().IsWearDetectionSupported(device, isSupport);
    EXPECT_EQ(ret, BT_NO_ERROR);
    HILOGI("audio_manager_test_IsWearDetectionSupported_001 end");
}

/*
 * @tc.number:audio_manager_test_SetProfileStatus_001
 * @tc.name: UpdateProfileStatusMap
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_SetProfileStatus_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_SetProfileStatus_001 enter");
    std::string addr = "AE:08:33:FC:00:2B";
    uint8_t a2dpState = 2;
    uint8_t hfpState = 2;
    BluetoothAudioManager::GetInstance().SetProfileStatus(addr, a2dpState, hfpState);
    EXPECT_TRUE(BluetoothAudioManager::GetInstance().GetProfileStatus(addr, a2dpState, hfpState));
    HILOGI("audio_manager_test_SetProfileStatus_001 end");
}

/*
 * @tc.number:audio_manager_test_StopOffloadWhenA2dpReleased_001
 * @tc.name: StopOffloadWhenA2dpReleased
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_StopOffloadWhenA2dpReleased_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_StopOffloadWhenA2dpReleased_001 enter");
    std::string address = "00:01:02:03:04:05";
    RawAddress device(address);
    int useA2dp = 2;
    BluetoothAudioManager::GetInstance().StopOffloadWhenA2dpReleased(device, useA2dp);
    BluetoothAudioManager::GetInstance().ProcessAudioRenderListenerWhenUserSelect(useA2dp);
    EXPECT_TRUE(BluetoothAudioFrameworkAdapter::GetInstance().audioOutputPipeCallback_ != nullptr);
    useA2dp = 1;
    BluetoothAudioManager::GetInstance().StopOffloadWhenA2dpReleased(device, useA2dp);
    BluetoothAudioManager::GetInstance().ProcessAudioRenderListenerWhenUserSelect(useA2dp);
    HILOGI("audio_manager_test_StopOffloadWhenA2dpReleased_001 end");
}

/*
 * @tc.number:audio_manager_test_SaveHiechoAvLatency_001
 * @tc.name: SaveHiechoAvLatency
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_SaveHiechoAvLatency_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_SaveHiechoAvLatency_001 enter");
    std::string address = "00:01:02:03:04:05";
    RawAddress device(address);
    BluetoothAudioManager::GetInstance().SaveHiechoAvLatency(device, 320);
    EXPECT_EQ(BluetoothAudioManager::GetInstance().avSyncManager_.GetAvSyncLatency(device), 320);
    BluetoothAudioManager::GetInstance().UpdateBtAudioLatency(device);
    BluetoothAudioManager::GetInstance().ClearLatencyInfoByAddr(device);
    BluetoothAudioManager::GetInstance().ClearLatencyInfo();
    HILOGI("audio_manager_test_SaveHiechoAvLatency_001 end");
}

/*
 * @tc.number:audio_manager_test_SetSharedPreVirtualAutoConnSwitch_001
 * @tc.name: SetSharedPreVirtualAutoConnSwitch
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_SetSharedPreVirtualAutoConnSwitch_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_SetSharedPreVirtualAutoConnSwitch_001 enter");
    std::string address = "00:01:02:03:04:05";
    BluetoothAudioManager::GetInstance().SetSharedPreVirtualAutoConnSwitch(address, false);
    bool ret = BluetoothAudioManager::GetInstance().GetSharedPreVirtualAutoConnSwitchValue(address);
    EXPECT_EQ(ret, false);
    BluetoothAudioManager::GetInstance().SetSharedPreVirtualAutoConnSwitch(address, true);
    ret = BluetoothAudioManager::GetInstance().GetSharedPreVirtualAutoConnSwitchValue(address);
    EXPECT_EQ(ret, true);
    HILOGI("audio_manager_test_SetSharedPreVirtualAutoConnSwitch_001 end");
}

/*
 * @tc.number:audio_manager_test_UnWearActionNotifyHdapDisConnected_001
 * @tc.name: UnWearActionNotifyHdapDisConnected
 * @tc.desc:
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_UnWearActionNotifyHdapDisConnected_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_UnWearActionNotifyHdapDisConnected_001 enter");
    std::string addr = "00:01:02:03:04:05";
    RawAddress address = RawAddress(addr);
    BluetoothAudioManager::GetInstance().mAudioManagerRecordMap_.Clear();
    BluetoothAudioManager::WearingStateRecord record1(true, true);
    BluetoothAudioManager::GetInstance().mAudioManagerRecordMap_.EnsureInsert(addr, record1);
    BluetoothAudioManager::GetInstance().UnWearActionNotifyHdapDisConnected(address,
        UpdateOutputStackAction::ACTION_WEAR);

    BluetoothAudioManager::GetInstance().mAudioManagerRecordMap_.Clear();
    BluetoothAudioManager::WearingStateRecord record2(true, true);
    BluetoothAudioManager::GetInstance().mAudioManagerRecordMap_.EnsureInsert(addr, record2);
    BluetoothAudioManager::GetInstance().UnWearActionNotifyHdapDisConnected(address,
        UpdateOutputStackAction::ACTION_UNWEAR);

    BluetoothAudioManager::GetInstance().mAudioManagerRecordMap_.Clear();
    BluetoothAudioManager::WearingStateRecord record3(false, false);
    BluetoothAudioManager::GetInstance().mAudioManagerRecordMap_.EnsureInsert(addr, record3);
    BluetoothAudioManager::GetInstance().UnWearActionNotifyHdapDisConnected(address,
        UpdateOutputStackAction::ACTION_WEAR);

    BluetoothAudioManager::GetInstance().mAudioManagerRecordMap_.Clear();
    BluetoothAudioManager::WearingStateRecord record4(false, false);
    BluetoothAudioManager::GetInstance().mAudioManagerRecordMap_.EnsureInsert(addr, record4);
    RawAddress device = RawAddress(addr);
    EXPECT_FALSE(BluetoothAudioManager::GetInstance().IsDeviceWearing(device));
    BluetoothAudioManager::GetInstance().UnWearActionNotifyHdapDisConnected(address,
        UpdateOutputStackAction::ACTION_UNWEAR);
    HILOGI("audio_manager_test_UnWearActionNotifyHdapDisConnected_001 end");
}

/**
 * @tc.name: adapter_manager_test_ChangePlayStateForRemoveAction_001
 * @tc.desc: ChangePlayStateForRemoveAction evaluates last-send-play window
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothAudioManagerTest, adapter_manager_test_ChangePlayStateForRemoveAction_001, TestSize.Level1)
{
    HILOGI("adapter_manager_test_ChangePlayStateForRemoveAction_001 enter");
    std::string address = "00:11:22:33:44:55";
    BluetoothAudioManager::WearingStateRecord record(false, false);
    BluetoothAudioManager::GetInstance().lastSendPlayTime_ = 100000;
    EXPECT_NO_FATAL_FAILURE(BluetoothAudioManager::GetInstance().ChangePlayStateForRemoveAction(
        address, 1, record, -1, 100500));
    EXPECT_NO_FATAL_FAILURE(BluetoothAudioManager::GetInstance().ChangePlayStateForRemoveAction(
        address, 1, record, -1, 200000));
    HILOGI("adapter_manager_test_ChangePlayStateForRemoveAction_001 end");
}


/**
 * @tc.name: adapter_manager_test_HandleWearStateChanged_001
 * @tc.desc: wear state changed computes active device by a2dp sink/wear state
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothAudioManagerTest, adapter_manager_test_HandleWearStateChanged_001, TestSize.Level1)
{
    HILOGI("adapter_manager_test_HandleWearStateChanged_001 enter");
    std::string address = "00:11:22:33:44:55";
    BluetoothAudioManager::WearingStateRecord record(false, false);
    EXPECT_NO_FATAL_FAILURE(BluetoothAudioManager::GetInstance().HandleWearStateChanged(
        address, true, true, record));
    EXPECT_NO_FATAL_FAILURE(BluetoothAudioManager::GetInstance().HandleWearStateChanged(
        address, false, false, BluetoothAudioManager::WearingStateRecord(true, true)));
    HILOGI("adapter_manager_test_HandleWearStateChanged_001 end");
}

/**
 * @tc.name: audio_manager_test_ChangeActiveForNotWearing_002
 * @tc.desc: ChangeActiveForNotWearing handles each single-side wear state
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_ChangeActiveForNotWearing_002, TestSize.Level1)
{
    HILOGI("audio_manager_test_ChangeActiveForNotWearing_002 enter");
    const std::string address = "10:20:30:40:50:61";
    auto &manager = BluetoothAudioManager::GetInstance();
    EnsureProfileService(PROFILE_NAME_A2DP_SRC);
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    SetA2dpDeviceConnected(a2dpService, address);
    A2dpMediaObserver observer;
    a2dpService->RegisterObserver(&observer);
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::NOT_SWITCH_THREAD);
    manager.ChangeActiveForNotWearing(address, false, true);
    manager.ChangeActiveForNotWearing(address, true, false);
    manager.ChangeActiveForNotWearing(address, true, true);
    manager.ChangeActiveForNotWearing(address, false, false);
    const std::vector<int> expectedActions = {UpdateOutputStackAction::ACTION_WEAR,
        UpdateOutputStackAction::ACTION_WEAR, UpdateOutputStackAction::ACTION_WEAR,
        UpdateOutputStackAction::ACTION_UNWEAR};
    EXPECT_EQ(observer.actions, expectedActions);
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::ENABLED);
    a2dpService->DeregisterObserver(&observer);
    a2dpService->DeleteDeviceFromList(RawAddress(address));
    HILOGI("audio_manager_test_ChangeActiveForNotWearing_002 end");
}

/**
 * @tc.name: audio_manager_test_ChangeActiveDeviceIfNeeded_002
 * @tc.desc: ChangeActiveDeviceIfNeeded updates wear state for every old/new combination
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_ChangeActiveDeviceIfNeeded_002, TestSize.Level1)
{
    HILOGI("audio_manager_test_ChangeActiveDeviceIfNeeded_002 enter");
    const std::string address = "10:20:30:40:50:62";
    RawAddress device(address);
    auto &manager = BluetoothAudioManager::GetInstance();
    const bool states[] = {false, true};
    constexpr int stateCombinationCount = 16;
    for (int mask = 0; mask < stateCombinationCount; ++mask) {
        bool recordLeft = states[mask & 1];
        bool recordRight = states[(mask >> 1) & 1];
        bool newLeft = states[(mask >> 2) & 1];
        bool newRight = states[(mask >> 3) & 1];
        manager.mAudioManagerRecordMap_.EnsureInsert(address,
            BluetoothAudioManager::WearingStateRecord(recordLeft, recordRight));
        bool isActiveDevWill = false;
        manager.ChangeActiveDeviceIfNeeded(address, newLeft, newRight, isActiveDevWill);
        EXPECT_EQ(manager.IsDeviceWearing(device), newLeft || newRight);
        EXPECT_EQ(isActiveDevWill, !(recordLeft || recordRight) && (newLeft || newRight));
    }
    manager.RemoveDisconnectDevice(address);
    HILOGI("audio_manager_test_ChangeActiveDeviceIfNeeded_002 end");
}

/**
 * @tc.name: audio_manager_test_HandleWearStateChanged_002
 * @tc.desc: HandleWearStateChanged evaluates old and new wear states independently
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_HandleWearStateChanged_002, TestSize.Level1)
{
    HILOGI("audio_manager_test_HandleWearStateChanged_002 enter");
    const std::string address = "10:20:30:40:50:63";
    RawAddress device(address);
    auto &manager = BluetoothAudioManager::GetInstance();
    manager.mPauseRecordMap.Clear();
    const bool states[] = {false, true};
    constexpr int stateCombinationCount = 16;
    for (int mask = 0; mask < stateCombinationCount; ++mask) {
        bool recordLeft = states[mask & 1];
        bool recordRight = states[(mask >> 1) & 1];
        bool newLeft = states[(mask >> 2) & 1];
        bool newRight = states[(mask >> 3) & 1];
        BluetoothAudioManager::WearingStateRecord record(recordLeft, recordRight);
        manager.mAudioManagerRecordMap_.EnsureInsert(address, record);
        manager.HandleWearStateChanged(address, newLeft, newRight, record);
        EXPECT_EQ(manager.IsDeviceWearing(device), newLeft || newRight);
    }
    manager.RemoveDisconnectDevice(address);
    HILOGI("audio_manager_test_HandleWearStateChanged_002 end");
}

/**
 * @tc.name: audio_manager_test_GetPauseReason_009
 * @tc.desc: GetPauseReason classifies pause reasons while media is playing
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_GetPauseReason_009, TestSize.Level1)
{
    HILOGI("audio_manager_test_GetPauseReason_009 enter");
    const std::string address = "10:20:30:40:50:64";
    auto &manager = BluetoothAudioManager::GetInstance();
    const struct {
        bool recordLeft;
        bool recordRight;
        int action;
        int expected;
    } cases[] = {
        {true, false, BluetoothAudioManagerInfo::ACTION_REMOVE_LEFT,
            BluetoothAudioManagerInfo::PAUSE_REASON_LEFT_REMOVE_LEFT},
        {true, false, BluetoothAudioManagerInfo::ACTION_REMOVE_RIGHT,
            BluetoothAudioManagerInfo::PAUSE_NO_NEED},
        {false, true, BluetoothAudioManagerInfo::ACTION_REMOVE_RIGHT,
            BluetoothAudioManagerInfo::PAUSE_REASON_RIGHT_REMOVE_RIGHT},
        {false, true, BluetoothAudioManagerInfo::ACTION_REMOVE_LEFT,
            BluetoothAudioManagerInfo::PAUSE_NO_NEED},
        {true, true, BluetoothAudioManagerInfo::ACTION_REMOVE_LEFT,
            BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_LEFT},
        {true, true, BluetoothAudioManagerInfo::ACTION_REMOVE_RIGHT,
            BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_RIGHT},
        {true, true, BluetoothAudioManagerInfo::ACTION_REMOVE_DOUBLE,
            BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_DOUBLE},
        {true, true, BluetoothAudioManagerInfo::ACTION_NONE, BluetoothAudioManagerInfo::PAUSE_NO_NEED},
        {false, false, BluetoothAudioManagerInfo::ACTION_REMOVE_LEFT,
            BluetoothAudioManagerInfo::PAUSE_NO_NEED},
    };
    for (const auto &item : cases) {
        BluetoothAudioManager::WearingStateRecord record(item.recordLeft, item.recordRight);
        int pauseReason = manager.GetPauseReason(address, item.action, record,
            static_cast<int>(::bluetooth::avrcp::PlayState::PLAYING));
        EXPECT_EQ(pauseReason, item.expected);
    }
    HILOGI("audio_manager_test_GetPauseReason_009 end");
}

/**
 * @tc.name: audio_manager_test_GetPauseReasonNotPlaying_002
 * @tc.desc: GetPauseReasonNotPlaying evaluates pause record time and wear-state pairs
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_GetPauseReasonNotPlaying_002, TestSize.Level1)
{
    HILOGI("audio_manager_test_GetPauseReasonNotPlaying_002 enter");
    const std::string address = "10:20:30:40:50:65";
    auto &manager = BluetoothAudioManager::GetInstance();
    manager.mPauseRecordMap.Clear();
    const int64_t now = GetTimeStamp();
    BluetoothAudioManager::WearingStateRecord rightWear(false, true);

    manager.mPauseRecordMap.EnsureInsert(address,
        BluetoothAudioManager::PauseRecord(BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_LEFT,
        static_cast<long>(now - 1)));
    EXPECT_EQ(manager.GetPauseReasonNotPlaying(address, BluetoothAudioManagerInfo::ACTION_REMOVE_RIGHT,
        rightWear), BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_DOUBLE);

    manager.mPauseRecordMap.EnsureInsert(address,
        BluetoothAudioManager::PauseRecord(BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_LEFT,
        static_cast<long>(now - MAX_RESUME_PLAY_TIME_SIMPLE)));
    BluetoothAudioManager::WearingStateRecord noWear(false, false);
    BluetoothAudioManager::WearingStateRecord doubleWear(true, true);
    EXPECT_EQ(manager.GetPauseReasonNotPlaying(address, BluetoothAudioManagerInfo::ACTION_REMOVE_RIGHT,
        noWear), BluetoothAudioManagerInfo::PAUSE_NO_NEED);
    EXPECT_EQ(manager.GetPauseReasonNotPlaying(address, BluetoothAudioManagerInfo::ACTION_REMOVE_RIGHT,
        doubleWear), BluetoothAudioManagerInfo::PAUSE_NO_NEED);
    EXPECT_EQ(manager.GetPauseReasonNotPlaying(address, BluetoothAudioManagerInfo::ACTION_REMOVE_LEFT,
        rightWear), BluetoothAudioManagerInfo::PAUSE_NO_NEED);
    manager.mPauseRecordMap.Clear();
    HILOGI("audio_manager_test_GetPauseReasonNotPlaying_002 end");
}

/**
 * @tc.name: audio_manager_test_PauseAndResumeRecord_002
 * @tc.desc: pause recording skips duplicate sends and resume honors the valid time window
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_PauseAndResumeRecord_002, TestSize.Level1)
{
    HILOGI("audio_manager_test_PauseAndResumeRecord_002 enter");
    const std::string address = "10:20:30:40:50:66";
    auto &manager = BluetoothAudioManager::GetInstance();
    manager.mPauseRecordMap.Clear();
    const int pauseReason = BluetoothAudioManagerInfo::PAUSE_REASON_LEFT_REMOVE_LEFT;
    manager.PauseMediaAndRecordIfNeeded(address, pauseReason, static_cast<long>(TEST_PAUSE_TIME));
    manager.PauseMediaAndRecordIfNeeded(address, pauseReason, static_cast<long>(TEST_PAUSE_TIME + TEST_TIME_STEP));
    BluetoothAudioManager::PauseRecord pauseRecord;
    EXPECT_TRUE(manager.mPauseRecordMap.Find(address, pauseRecord));
    EXPECT_EQ(pauseRecord.pauseReason_, pauseReason);

    manager.lastSendPlayTime_ = 0;
    manager.TryResumePlayByRecord(address, TEST_PAUSE_TIME,
        BluetoothAudioManager::PauseRecord(pauseReason, static_cast<long>(TEST_PAUSE_TIME + TEST_TIME_STEP)));
    EXPECT_EQ(manager.lastSendPlayTime_, 0);
    manager.TryResumePlayByRecord(address, TEST_PAUSE_TIME + TEST_TIME_STEP,
        BluetoothAudioManager::PauseRecord(pauseReason, static_cast<long>(TEST_PAUSE_TIME)));
    EXPECT_GT(manager.lastSendPlayTime_, 0);
    const int64_t lastSendTime = manager.lastSendPlayTime_;
    manager.TryResumePlayByRecord(address, TEST_PAUSE_TIME + MAX_RESUME_PLAY_TIME_SIMPLE + TEST_TIME_STEP,
        BluetoothAudioManager::PauseRecord(pauseReason, static_cast<long>(TEST_PAUSE_TIME)));
    EXPECT_EQ(manager.lastSendPlayTime_, lastSendTime);
    manager.lastSendPlayTime_ = 0;
    manager.mPauseRecordMap.Clear();
    HILOGI("audio_manager_test_PauseAndResumeRecord_002 end");
}

/**
 * @tc.name: audio_manager_test_ChangePlayStateIfNeeded_002
 * @tc.desc: ChangePlayStateIfNeeded dispatches remove and add actions by active state
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_ChangePlayStateIfNeeded_002, TestSize.Level1)
{
    HILOGI("audio_manager_test_ChangePlayStateIfNeeded_002 enter");
    const std::string address = "10:20:30:40:50:68";
    EnsureProfileService(PROFILE_NAME_A2DP_SRC);
    auto &manager = BluetoothAudioManager::GetInstance();
    const int32_t savedPlayState = BluetoothAudioManager::playStatusState_.load();
    manager.mPauseRecordMap.Clear();
    manager.lastSendPlayTime_ = 0;
    BluetoothAudioManager::playStatusState_.store(
        static_cast<int32_t>(::bluetooth::avrcp::PlayState::PLAYING));
    BluetoothAudioManager::WearingStateRecord doubleWear(true, true);
    BluetoothAudioManager::PauseRecord pauseRecord;

    manager.ChangePlayStateIfNeeded(address, BluetoothAudioManagerInfo::ACTION_REMOVE_DOUBLE,
        doubleWear, true, false);
    EXPECT_TRUE(manager.mPauseRecordMap.Find(address, pauseRecord));
    EXPECT_EQ(pauseRecord.pauseReason_, BluetoothAudioManagerInfo::PAUSE_REASON_DOUBLE_REMOVE_DOUBLE);
    manager.mPauseRecordMap.Clear();
    manager.mPauseRecordMap.EnsureInsert(address,
        BluetoothAudioManager::PauseRecord(BluetoothAudioManagerInfo::PAUSE_REASON_LEFT_REMOVE_LEFT, 0));
    manager.ChangePlayStateIfNeeded(address, BluetoothAudioManagerInfo::ACTION_ADD_DOUBLE,
        doubleWear, false, false);
    EXPECT_FALSE(manager.mPauseRecordMap.Find(address, pauseRecord));
    manager.mPauseRecordMap.EnsureInsert(address,
        BluetoothAudioManager::PauseRecord(BluetoothAudioManagerInfo::PAUSE_REASON_LEFT_REMOVE_LEFT, 0));
    manager.ChangePlayStateIfNeeded(address, BluetoothAudioManagerInfo::ACTION_NONE,
        doubleWear, true, true);
    EXPECT_TRUE(manager.mPauseRecordMap.Find(address, pauseRecord));

    manager.ChangePlayStateIfNeeded(address, BluetoothAudioManagerInfo::ACTION_ADD_LEFT,
        doubleWear, true, false);
    EXPECT_FALSE(manager.mPauseRecordMap.Find(address, pauseRecord));
    manager.mPauseRecordMap.EnsureInsert(address,
        BluetoothAudioManager::PauseRecord(BluetoothAudioManagerInfo::PAUSE_REASON_LEFT_REMOVE_LEFT, 0));
    manager.ChangePlayStateIfNeeded(address, BluetoothAudioManagerInfo::ACTION_ADD_RIGHT,
        doubleWear, false, true);
    EXPECT_FALSE(manager.mPauseRecordMap.Find(address, pauseRecord));
    manager.mPauseRecordMap.Clear();
    manager.lastSendPlayTime_ = 0;
    BluetoothAudioManager::playStatusState_.store(savedPlayState);
    HILOGI("audio_manager_test_ChangePlayStateIfNeeded_002 end");
}

/**
 * @tc.name: audio_manager_test_DealWithNewPlayingStatus_001
 * @tc.desc: stale pause records are dropped when a new playing status arrives
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_DealWithNewPlayingStatus_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_DealWithNewPlayingStatus_001 enter");
    const std::string staleAddress = "10:20:30:40:50:69";
    const std::string freshAddress = "10:20:30:40:50:6A";
    auto &manager = BluetoothAudioManager::GetInstance();
    manager.mPauseRecordMap.Clear();
    const int64_t now = GetTimeStamp();
    manager.mPauseRecordMap.EnsureInsert(staleAddress,
        BluetoothAudioManager::PauseRecord(BluetoothAudioManagerInfo::PAUSE_REASON_LEFT_REMOVE_LEFT,
        static_cast<long>(now - DOUBLE_REMOVE_CHECK_TIME - 1)));
    manager.mPauseRecordMap.EnsureInsert(freshAddress,
        BluetoothAudioManager::PauseRecord(BluetoothAudioManagerInfo::PAUSE_REASON_LEFT_REMOVE_LEFT,
        static_cast<long>(now)));
    manager.DealWithNewPlayingStatus();
    BluetoothAudioManager::PauseRecord pauseRecord;
    EXPECT_FALSE(manager.mPauseRecordMap.Find(staleAddress, pauseRecord));
    EXPECT_TRUE(manager.mPauseRecordMap.Find(freshAddress, pauseRecord));
    manager.mPauseRecordMap.Clear();
    HILOGI("audio_manager_test_DealWithNewPlayingStatus_001 end");
}

/**
 * @tc.name: audio_manager_test_ChangeActiveForSupportChange_001
 * @tc.desc: wear detection enable/disable notifies only when the support value flips
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_ChangeActiveForSupportChange_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_ChangeActiveForSupportChange_001 enter");
    const std::string address = "10:20:30:40:50:6B";
    auto &manager = BluetoothAudioManager::GetInstance();
    EnsureProfileService(PROFILE_NAME_A2DP_SRC);
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    SetA2dpDeviceConnected(a2dpService, address);
    A2dpMediaObserver observer;
    a2dpService->RegisterObserver(&observer);
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::NOT_SWITCH_THREAD);
    EXPECT_EQ(manager.SetAudioManagerSupport(address, true), BluetoothAudioManager::SET_WEARDETECTION_SUCCESS);
    EXPECT_EQ(manager.GetAudioManagerSupport(address), BluetoothAudioManager::SUPPORT_ON);
    manager.ChangeActiveForSupportChange(address, BluetoothAudioManager::SUPPORT_OFF);
    EXPECT_EQ(manager.SetAudioManagerSupport(address, false), BluetoothAudioManager::SET_WEARDETECTION_SUCCESS);
    EXPECT_EQ(manager.GetAudioManagerSupport(address), BluetoothAudioManager::SUPPORT_OFF);
    manager.ChangeActiveForSupportChange(address, BluetoothAudioManager::SUPPORT_ON);
    manager.mAudioManagerRecordMap_.EnsureInsert(address, BluetoothAudioManager::WearingStateRecord(true, true));
    manager.ChangeActiveForSupportChange(address, BluetoothAudioManager::SUPPORT_ON);
    const std::vector<int> expectedActions = {UpdateOutputStackAction::ACTION_DISABLE_WEAR_DETECTION,
        UpdateOutputStackAction::ACTION_DISABLE_WEAR_DETECTION, UpdateOutputStackAction::ACTION_UNWEAR,
        UpdateOutputStackAction::ACTION_ENABLE_WEAR_DETECTION, UpdateOutputStackAction::ACTION_WEAR,
        UpdateOutputStackAction::ACTION_ENABLE_WEAR_DETECTION};
    EXPECT_EQ(observer.actions, expectedActions);
    manager.ClearWearDetectionSupport(address);
    EXPECT_EQ(manager.GetAudioManagerSupport(address), BluetoothAudioManager::SUPPORT_UNKNOWN);
    manager.RemoveDisconnectDevice(address);
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::ENABLED);
    a2dpService->DeregisterObserver(&observer);
    a2dpService->DeleteDeviceFromList(RawAddress(address));
    HILOGI("audio_manager_test_ChangeActiveForSupportChange_001 end");
}

/**
 * @tc.name: audio_manager_test_ShouldHandleAsWearAction_004
 * @tc.desc: wear actions are accepted when a connected profile is in the wear path
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_ShouldHandleAsWearAction_004, TestSize.Level1)
{
    HILOGI("audio_manager_test_ShouldHandleAsWearAction_004 enter");
    const std::string address = "10:20:30:40:50:6C";
    RawAddress device(address);
    auto &manager = BluetoothAudioManager::GetInstance();
    EnsureProfileService(PROFILE_NAME_A2DP_SRC);
    EXPECT_FALSE(manager.ShouldHandleAsWearAction(address, false, true));
    EXPECT_FALSE(manager.ShouldHandleAsWearAction(address, true, false));
    EnsureProfileService(PROFILE_NAME_HFP_AG);
    BluetoothStateManager *stateManager = BluetoothStateManager::GetInstance();
    int savedHfpState = 0;
    bool hasSavedHfpState = stateManager->FindRemoteDeviceHfpAgStateByAddr(address, savedHfpState);
    stateManager->SetRemoteDeviceHfpAgState(address, HFP_AG_STATE_CONNECTED);
    EXPECT_TRUE(manager.ShouldHandleAsWearAction(address, true, true));
    EXPECT_TRUE(manager.IsDeviceWearing(device));
    if (hasSavedHfpState) {
        stateManager->SetRemoteDeviceHfpAgState(address, savedHfpState);
    } else {
        stateManager->EraseRemoteDeviceHfpAgState(address);
    }
    manager.RemoveDisconnectDevice(address);
    HILOGI("audio_manager_test_ShouldHandleAsWearAction_004 end");
}

/**
 * @tc.name: audio_manager_test_DealWithPauseStatus_001
 * @tc.desc: DealWithPauseStatus skips an empty active device and call or sco sessions
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothAudioManagerTest, audio_manager_test_DealWithPauseStatus_001, TestSize.Level1)
{
    HILOGI("audio_manager_test_DealWithPauseStatus_001 enter");
    const std::string emptyDevice = "10:20:30:40:50:70";
    const std::string scoDevice = "10:20:30:40:50:72";
    const std::string normalDevice = "10:20:30:40:50:73";
    EnsureProfileService(PROFILE_NAME_A2DP_SRC);
    EnsureProfileService(PROFILE_NAME_HFP_AG);
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    const RawAddress savedActiveDevice = a2dpService->activeDevice_;
    BluetoothStateManager *stateManager = BluetoothStateManager::GetInstance();
    int savedEmptyHfpState = 0;
    bool hasSavedEmptyHfpState = stateManager->FindRemoteDeviceHfpAgStateByAddr("", savedEmptyHfpState);
    RefusePlayHelper *helper = RefusePlayHelper::GetInstance();
    RunPauseCase(a2dpService, stateManager, helper, emptyDevice, "", HFP_AG_AUDIO_STATE_DISCONNECTED, true);
#if defined(BT_AUDIO_TEST_HAS_HFP_SYSTEM_INTERFACE)
    {
        const std::string callDevice = "10:20:30:40:50:71";
        HfpAgSystemInterface &systemInterface = HfpAgSystemInterface::GetInstance();
        const int savedCallNumber = systemInterface.GetActiveCallNumber();
        const int savedCallState = systemInterface.GetCallState();
        systemInterface.SetActiveCallNumber(1);
        systemInterface.SetCallState(HFP_AG_CALL_STATE_INCOMING);
        RunPauseCase(a2dpService, stateManager, helper, callDevice, callDevice,
            HFP_AG_AUDIO_STATE_DISCONNECTED, true);
        systemInterface.SetActiveCallNumber(savedCallNumber);
        systemInterface.SetCallState(savedCallState);
    }
#endif
    RunPauseCase(a2dpService, stateManager, helper, scoDevice, scoDevice, HFP_AG_AUDIO_STATE_CONNECTED, true);
    RunPauseCase(a2dpService, stateManager, helper, normalDevice, normalDevice, HFP_AG_AUDIO_STATE_DISCONNECTED, false);
    a2dpService->activeDevice_ = savedActiveDevice;
    if (hasSavedEmptyHfpState) {
        stateManager->SetRemoteDeviceHfpAgState("", savedEmptyHfpState);
    } else {
        stateManager->EraseRemoteDeviceHfpAgState("");
    }
    HILOGI("audio_manager_test_DealWithPauseStatus_001 end");
}

}  // namespace bluetooth
}  // namespace OHOS
