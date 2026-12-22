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

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <chrono>
#include <thread>

#include "avrc_defs.h"
#include "avrcp_tg_avsession_media_loader.h"
#include "a2dp_src/a2dp_src_service.h"
#include "adapter_device_config.h"
#include "bluetooth_host.h"
#include "bluetooth_log.h"
#include "bluetooth_state_manager.h"
#include "class_creator.h"
#include "hfp_ag_system_interface.h"
#include "profile_service_manager.h"
#include "refuse_play_helper.h"
#include "remote_device_properties.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace bluetooth {
using namespace std;
using namespace Bluetooth;

constexpr int TIME = 4;
static BluetoothHost *host_;

class AvrcpTgAvsessionMediaLoaderTest : public testing::Test {
public:
    static void SetUpTestCase()
    {
        HILOGI("SetUpTestCase start");
        host_ = &BluetoothHost::GetDefaultHost();
        sleep(TIME);

        bool isBrEnable = host_->IsBrEnabled();
        HILOGI("isBrEnable = %{public}d", isBrEnable);

        if (!isBrEnable) {
            host_->EnableBle();
            host_->EnableBt();
            sleep(TIME);
        }
        HILOGI("SetUpTestCase end");
        auto manager = ProfileServiceManager::GetInstance();
        string name = "HfpAgService";
        manager->SetProfileService(ADAPTER_BREDR, name);
    }
    static void TearDownTestCase()
    {}
    void SetUp();
    void TearDown();

private:
    std::shared_ptr<AvrcpTgAvsessionMediaLoader> mediaLoader_ = nullptr;
};

void AvrcpTgAvsessionMediaLoaderTest::SetUp()
{
    mediaLoader_ = std::make_shared<AvrcpTgAvsessionMediaLoader>();
}

void AvrcpTgAvsessionMediaLoaderTest::TearDown()
{
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    if (a2dpService != nullptr) {
        a2dpService->DeleteDeviceFromList(RawAddress("00:54:AF:44:55:66"));
        a2dpService->DeleteDeviceFromList(RawAddress("00:11:22:33:44:81"));
        a2dpService->DeleteDeviceFromList(RawAddress("00:11:22:33:44:83"));
        a2dpService->DeleteDeviceFromList(RawAddress("00:54:AF:44:55:84"));
        a2dpService->activeDevice_ = RawAddress("");
    }
    RefusePlayHelper *helper = RefusePlayHelper::GetInstance();
    helper->ClearRecord("");
    helper->ClearRecord("00:54:AF:44:55:66");
    helper->ClearRecord("00:11:22:33:44:81");
    helper->ClearRecord("00:11:22:33:44:83");
    helper->ClearRecord("00:54:AF:44:55:84");
    helper->ClearRecord("22:33:44:55:66:77");
    mediaLoader_ = nullptr;
}

void MockSongInfoCallback(SongInfo info)
{}
void MockPlayingStatusCallback(PlayStatus status)
{}
void MockNowPlayingCallback(std::string str, std::vector<SongInfo> info)
{}
void MockMediaListCallback(uint16_t curPlayer, std::vector<MediaPlayerInfo> info)
{}
void MockFolderItemsCallback(std::vector<ListItem> item)
{}
void MockSetBrowsedPlayerCallback(bool success, std::string rootId, uint32_t numItems)
{}
void MockAppSettingsCallback(uint8_t shuffleMode, uint8_t repeatMode)
{}

constexpr char TEST_KEY_ADDR[] = "00:11:22:33:44:81";
constexpr char TEST_HFP_AUDIO_ADDR[] = "00:11:22:33:44:83";
constexpr char TEST_WHITELIST_ADDR[] = "00:54:AF:44:55:84";
constexpr char TEST_A2DP_SERVICE_NAME[] = "A2dpSrcService";
constexpr char TEST_BIP_SERVICE_NAME[] = "BIP";
constexpr char TEST_EMPTY_UUID[] = "00000000-0000-0000-0000-000000000000";
constexpr int32_t TEST_ACTIVE_CALL_NUMBER = 1;
constexpr int32_t TEST_IDLE_CALL_NUMBER = 0;
constexpr int32_t TEST_BIP_PSM = 1234;
constexpr int32_t TEST_SOCKET_CHANNEL_AUTO = -2;
constexpr char TEST_OTHER_ADDR[] = "22:33:44:55:66:77";
constexpr int64_t TEST_AUTH_TIMEOUT_OFFSET_MS = 31 * 1000;
constexpr int64_t TEST_FUTURE_TIME_OFFSET_MS = 60 * 1000;
constexpr int64_t TEST_STALE_PAUSE_OFFSET_MS = 10 * 1000;
constexpr int64_t TEST_FAR_PAST_OFFSET_MS = 1LL << 40;
constexpr int64_t TEST_RECENT_PAUSE_OFFSET_MS = 500;

static int64_t GetNowTimeMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

static void *CreateTestA2dpSrcService()
{
    return new A2dpSrcService();
}

static A2dpService *GetTestA2dpService()
{
    A2dpService *service = GetServiceInstance(A2DP_ROLE_SOURCE);
    if (service == nullptr) {
        ClassFactory::RegisterClass(TEST_A2DP_SERVICE_NAME, CreateTestA2dpSrcService);
        ProfileServiceManager::GetInstance()->SetProfileService(BTTransport::ADAPTER_BREDR, TEST_A2DP_SERVICE_NAME);
        service = GetServiceInstance(A2DP_ROLE_SOURCE);
    }
    return service;
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_001
 * @tc.desc: LoadSuccess, call function
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_001 enter");
    bool isPushed = true;
    mediaLoader_->NeedDropPlayAfterScoEnd(isPushed);
    mediaLoader_->NeedDropPause(isPushed);
    uint8_t shuffleMode = 1;
    uint8_t repeatMode = 1;
    mediaLoader_->SetAppSettingsMode(shuffleMode, repeatMode);
    mediaLoader_->IsLibraryLoaded();
    std::string addr("11:22:33:44:55:66");
    STACK::RawAddress rawAddr;
    STACK::RawAddress::FromString(addr, rawAddr);
    mediaLoader_->SetActiveDevice(rawAddr);
    uint16_t playerId = 1;
    bool nowPlaying = true;
    std::string mediaId = "testMediaId";
    mediaLoader_->PlayItem(playerId, nowPlaying, mediaId);
    EXPECT_EQ(mediaLoader_->mediaCallbacks_, nullptr);
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_001 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_010
 * @tc.desc: PlaySilenceSound
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_010, TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_010 enter");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    if (a2dpService != nullptr) {
        RawAddress device = RawAddress("00:54:AF:44:55:66");
        std::shared_ptr<A2dpDeviceInfo> deviceInfo = std::make_shared<A2dpDeviceInfo>(device);
        if (a2dpService && deviceInfo != nullptr) {
            deviceInfo->SetConnectState(static_cast<int>(BTConnectState::CONNECTED));
            a2dpService->AddDeviceToList(device.GetAddress().c_str(), deviceInfo);
        }

        deviceInfo->SetPlayingState(A2DP_NOT_PLAYING);
        mediaLoader_->PlaySilenceSound();

        deviceInfo->SetPlayingState(A2DP_IS_PLAYING);
        mediaLoader_->PlaySilenceSound();
    }
        EXPECT_EQ(mediaLoader_->mediaCallbacks_, nullptr);
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_010 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_ProcessPushedToPlayHelper_001
 * @tc.desc: ProcessPushedToPlayHelper
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_ProcessPushedToPlayHelper_001,
    TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_ProcessPushedToPlayHelper_001 enter");
    bool isPushed = true;
    mediaLoader_->ProcessPushedToPlayHelper(isPushed);
    EXPECT_EQ(mediaLoader_->mediaCallbacks_, nullptr);
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_ProcessPushedToPlayHelper_001 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_SavePauseTimeToHelper_001
 * @tc.desc: SavePauseTimeToHelper
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_SavePauseTimeToHelper_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_SavePauseTimeToHelper_001 enter");
    mediaLoader_->SavePauseTimeToHelper();
    EXPECT_EQ(mediaLoader_->mediaCallbacks_, nullptr);
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_SavePauseTimeToHelper_001 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_NeedDropPause_001
 * @tc.desc: NeedDropPause
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_NeedDropPause_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_NeedDropPause_001 enter");
    bool isPushed = true;
    EXPECT_FALSE(mediaLoader_->NeedDropPause(isPushed));
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_NeedDropPause_001 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_IsNeededDropKeyEvent_01
 * @tc.desc: IsNeededDropKeyEvent
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_IsNeededDropKeyEvent_01, TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_IsNeededDropKeyEvent_01 enter");
    bool ret = true;
    ret = mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_REWIND, KeyState::PUSHED);
    EXPECT_EQ(ret, false);
    ret = mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_FAST_FOR, KeyState::PUSHED);
    EXPECT_EQ(ret, false);
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_IsNeededDropKeyEvent_01 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_IsNeededDropKeyEvent_02
 * @tc.desc: IsNeededDropKeyEvent
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_IsNeededDropKeyEvent_02, TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_IsNeededDropKeyEvent_02 enter");
    bool ret = false;
    HfpAgSystemInterface::GetInstance().SetActiveCallNumber(1);
    HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_INCOMING);
    ret = mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_PLAY, KeyState::PUSHED);
    EXPECT_EQ(ret, true);
    HfpAgSystemInterface::GetInstance().SetActiveCallNumber(0);
    HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_IDLE);
    RefusePlayHelper::GetInstance()->ClearRecord("");
    ret = mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_PLAY, KeyState::PUSHED);
    EXPECT_EQ(ret, false);
    HfpAgSystemInterface::GetInstance().SetActiveCallNumber(1);
    HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_INCOMING);
    ret = mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_PLAY, KeyState::PUSHED);
    EXPECT_EQ(ret, true);
    HfpAgSystemInterface::GetInstance().SetActiveCallNumber(0);
    HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_IDLE);
    RefusePlayHelper::GetInstance()->ClearRecord("");
    ret = mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_PAUSE, KeyState::PUSHED);
    EXPECT_EQ(ret, false);
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_IsNeededDropKeyEvent_02 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_IsNeededDropKeyEvent_03
 * @tc.desc: IsNeededDropKeyEvent
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_IsNeededDropKeyEvent_03, TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_IsNeededDropKeyEvent_03 enter");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    if (a2dpService != nullptr) {
        RawAddress device = RawAddress("00:54:AF:44:55:66");
        std::shared_ptr<A2dpDeviceInfo> deviceInfo = std::make_shared<A2dpDeviceInfo>(device);
        if (a2dpService && deviceInfo != nullptr) {
            deviceInfo->SetConnectState(static_cast<int>(BTConnectState::CONNECTED));
            a2dpService->AddDeviceToList(device.GetAddress().c_str(), deviceInfo);
        }

        HfpAgSystemInterface::GetInstance().SetActiveCallNumber(1);
        HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_INCOMING);
        EXPECT_TRUE(mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_PLAY, KeyState::PUSHED));
        HfpAgSystemInterface::GetInstance().SetActiveCallNumber(0);
        HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_IDLE);
        // A connected Continental whitelist sink allows pause, so the pause key is not dropped.
        EXPECT_FALSE(mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_PAUSE, KeyState::PUSHED));
    }
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_IsNeededDropKeyEvent_03 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_ReportDropPlayPauseChr_001
 * @tc.desc: ReportDropPlayPauseChr
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_ReportDropPlayPauseChr_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_ReportDropPlayPauseChr_001 enter");
    mediaLoader_->ReportDropPlayPauseChr(AVRC_ID_PLAY);
    mediaLoader_->ReportDropPlayPauseChr(AVRC_ID_PAUSE);
    mediaLoader_->ReportDropPlayPauseChr(AVRC_ID_STOP);
    EXPECT_EQ(mediaLoader_->mediaCallbacks_, nullptr);
    mediaLoader_->loader_.OnDynamicLibraryClosed();
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_ReportDropPlayPauseChr_001 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_SendKeyEvent_01
 * @tc.desc: SendKeyEvent
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_SendKeyEvent_01, TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_SendKeyEvent_01 enter");
    mediaLoader_->SendKeyEvent(AVRC_ID_PLAY, KeyState::PUSHED);
    mediaLoader_->SendKeyEvent(AVRC_ID_PLAY, KeyState::RELEASED);
    mediaLoader_->SendKeyEvent(AVRC_ID_PAUSE, KeyState::RELEASED);
    STACK::RawAddress addr;
    STACK::RawAddress::FromString("00:11:22:33:44:55", addr);
    mediaLoader_->SetActiveDevice(addr);
    mediaLoader_->SendKeyEvent(AVRC_ID_PLAY, KeyState::PUSHED);
    mediaLoader_->SendKeyEventByWearDetection(AVRC_ID_PLAY, KeyState::PUSHED);
    mediaLoader_->SendCtrlCommandToAvSession(AVRC_ID_PLAY);
    EXPECT_EQ(mediaLoader_->mediaCallbacks_, nullptr);
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_SendKeyEvent_01 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_NotifyA2dpPlayStateChange_001
 * @tc.desc: NotifyA2dpPlayStateChange
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_NotifyA2dpPlayStateChange_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_NotifyA2dpPlayStateChange_001 enter");
    mediaLoader_->NotifyA2dpPlayStateChange();
    EXPECT_EQ(mediaLoader_->mediaCallbacks_, nullptr);
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_NotifyA2dpPlayStateChange_001 end");
}

#ifdef MULTI_A2DP_ENABLED
/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_SendKeyEventByAddr_001
 * @tc.desc: Per-address multi A2DP entries: key event, active device, wear
 *           detection, play state notify and control command (lib not loaded)
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_SendKeyEventByAddr_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_SendKeyEventByAddr_001 enter");
    STACK::RawAddress addr;
    STACK::RawAddress::FromString("00:11:22:33:44:55", addr);
    mediaLoader_->SendKeyEventByAddr(AVRC_ID_PLAY, KeyState::RELEASED, addr);
    mediaLoader_->SendKeyEventByAddr(AVRC_ID_PLAY, KeyState::PUSHED, addr);
    mediaLoader_->SendKeyEventByAddr(AVRC_ID_PAUSE, KeyState::RELEASED, addr);
    mediaLoader_->AddActiveDevice(addr);
    mediaLoader_->RemoveActiveDevice(addr);
    mediaLoader_->SendKeyEventByWearDetectionByAddr(AVRC_ID_PLAY, KeyState::RELEASED, addr);
    mediaLoader_->NotifyA2dpPlayStateChangeByAddr(addr);
    mediaLoader_->PlaySilenceSoundByAddr(addr);
    EXPECT_EQ(mediaLoader_->mediaCallbacks_, nullptr);
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_SendKeyEventByAddr_001 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_SendKeyEventByAddr_002
 * @tc.desc: key event: refuse auto play after connect branch
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_SendKeyEventByAddr_002, TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_SendKeyEventByAddr_002 enter");
    STACK::RawAddress addr;
    STACK::RawAddress::FromString("00:11:22:33:44:55", addr);
    RefusePlayHelper::GetInstance()->SetLastAvrcpConnectTime(addr.ToString());
    EXPECT_TRUE(RefusePlayHelper::GetInstance()->IsRefusePlayAfterConnect(addr.ToString()));
    mediaLoader_->SendKeyEventByAddr(AVRC_ID_PLAY, KeyState::RELEASED, addr);
    EXPECT_EQ(mediaLoader_->mediaCallbacks_, nullptr);
    RefusePlayHelper::GetInstance()->ClearRecord(addr.ToString());
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_SendKeyEventByAddr_002 end");
}
#endif

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_SendKeyEventInCall_001
 * @tc.desc: A key event received during a call is dropped
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_SendKeyEventInCall_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_SendKeyEventInCall_001 enter");
    A2dpService *a2dpService = GetTestA2dpService();
    ASSERT_NE(a2dpService, nullptr);
    RawAddress previousActive = a2dpService->activeDevice_;
    a2dpService->activeDevice_ = RawAddress(TEST_KEY_ADDR);
    RefusePlayHelper::GetInstance()->ClearRecord(TEST_KEY_ADDR);
    HfpAgSystemInterface::GetInstance().SetActiveCallNumber(TEST_ACTIVE_CALL_NUMBER);
    HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_INCOMING);
    EXPECT_TRUE(mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_PLAY, KeyState::PUSHED));
    bool keyPushed = false;
    EXPECT_TRUE(RefusePlayHelper::GetInstance()->mKeyPushedMap_.Find(TEST_KEY_ADDR, keyPushed));
    EXPECT_TRUE(keyPushed);
    mediaLoader_->SendKeyEvent(AVRC_ID_PLAY, KeyState::RELEASED);
    EXPECT_FALSE(RefusePlayHelper::GetInstance()->mKeyPushedMap_.Find(TEST_KEY_ADDR, keyPushed));
    HfpAgSystemInterface::GetInstance().SetActiveCallNumber(TEST_IDLE_CALL_NUMBER);
    HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_IDLE);
    RefusePlayHelper::GetInstance()->ClearRecord(TEST_KEY_ADDR);
    a2dpService->activeDevice_ = previousActive;
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_SendKeyEventInCall_001 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_SendKeyEventPlayAfterConnect_001
 * @tc.desc: Play is sent normally and intercepted when auto play is refused after connect
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_SendKeyEventPlayAfterConnect_001,
    TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_SendKeyEventPlayAfterConnect_001 enter");
    A2dpService *a2dpService = GetTestA2dpService();
    ASSERT_NE(a2dpService, nullptr);
    RawAddress previousActive = a2dpService->activeDevice_;
    a2dpService->activeDevice_ = RawAddress(TEST_KEY_ADDR);
    std::shared_ptr<BluetoothDevice> remoteDevice =
        RemoteDeviceProperties::GetInstance()->FindRemoteDevice(RawAddress(TEST_KEY_ADDR));
    ASSERT_NE(remoteDevice, nullptr);
    RefusePlayHelper::GetInstance()->ClearRecord(TEST_KEY_ADDR);
    EXPECT_FALSE(RefusePlayHelper::GetInstance()->IsRefusePlayAfterConnect(TEST_KEY_ADDR));
    EXPECT_FALSE(mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_PAUSE, KeyState::RELEASED));
    mediaLoader_->SendKeyEvent(AVRC_ID_PLAY, KeyState::RELEASED);
    mediaLoader_->SendKeyEvent(AVRC_ID_PAUSE, KeyState::RELEASED);
    SaveAutoPlayValue(TEST_KEY_ADDR, AUTO_PLAY_NOT_ALLLOW);
    RefusePlayHelper::GetInstance()->SetLastAvrcpConnectTime(TEST_KEY_ADDR);
    EXPECT_NE(RefusePlayHelper::GetInstance()->GetLastAvrcpConnectTime(TEST_KEY_ADDR), DEFAULT_VALUE);
    EXPECT_TRUE(RefusePlayHelper::GetInstance()->IsRefusePlayAfterConnect(TEST_KEY_ADDR));
    mediaLoader_->SendKeyEvent(AVRC_ID_PLAY, KeyState::RELEASED);
    RefusePlayHelper::GetInstance()->ClearRecord(TEST_KEY_ADDR);
    SaveAutoPlayValue(TEST_KEY_ADDR, AUTO_PLAY_UNKNOWN);
    a2dpService->activeDevice_ = previousActive;
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_SendKeyEventPlayAfterConnect_001 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_SetActiveDeviceHfpAudio_001
 * @tc.desc: Set active device is dropped during sco audio and shortly after sco ends
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_SetActiveDeviceHfpAudio_001,
    TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_SetActiveDeviceHfpAudio_001 enter");
    STACK::RawAddress addr;
    STACK::RawAddress::FromString(TEST_HFP_AUDIO_ADDR, addr);

    RefusePlayHelper::GetInstance()->ClearRecord(TEST_HFP_AUDIO_ADDR);
    RefusePlayHelper::GetInstance()->SetLastHangUpTime(TEST_HFP_AUDIO_ADDR);
    EXPECT_TRUE(RefusePlayHelper::GetInstance()->NeedIgnoreSetActive());
    mediaLoader_->SetActiveDevice(addr);
    RefusePlayHelper::GetInstance()->ClearRecord(TEST_HFP_AUDIO_ADDR);

    int previousHfpState = HFP_AG_AUDIO_STATE_DISCONNECTED;
    bool hadHfpState = BluetoothStateManager::GetInstance()->FindRemoteDeviceHfpAgStateByAddr(std::string(),
        previousHfpState);
    BluetoothStateManager::GetInstance()->SetRemoteDeviceHfpAgState(std::string(),
        HFP_AG_AUDIO_STATE_CONNECTED);
    EXPECT_TRUE(mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_PLAY, KeyState::RELEASED));
    mediaLoader_->SetActiveDevice(addr);
    if (hadHfpState) {
        BluetoothStateManager::GetInstance()->SetRemoteDeviceHfpAgState(std::string(), previousHfpState);
    } else {
        BluetoothStateManager::GetInstance()->EraseRemoteDeviceHfpAgState(std::string());
    }
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_SetActiveDeviceHfpAudio_001 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_NeedDropKeyEventAfterScoEnd_001
 * @tc.desc: Play, pause and stop are dropped after sco ends, while stop and pause are kept
 *           once the sco-end record is cleared
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_NeedDropKeyEventAfterScoEnd_001,
    TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_NeedDropKeyEventAfterScoEnd_001 enter");
    A2dpService *a2dpService = GetTestA2dpService();
    ASSERT_NE(a2dpService, nullptr);
    RawAddress previousActive = a2dpService->activeDevice_;
    a2dpService->activeDevice_ = RawAddress(TEST_KEY_ADDR);
    RefusePlayHelper::GetInstance()->ClearRecord(TEST_KEY_ADDR);
    RefusePlayHelper::GetInstance()->SetLastHangUpTime(TEST_KEY_ADDR);

    EXPECT_TRUE(mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_PLAY, KeyState::RELEASED));
    EXPECT_TRUE(mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_PAUSE, KeyState::PUSHED));
    EXPECT_TRUE(mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_STOP, KeyState::RELEASED));

    RefusePlayHelper::GetInstance()->ClearRecord(TEST_KEY_ADDR);
    EXPECT_FALSE(mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_STOP, KeyState::PUSHED));
    EXPECT_FALSE(mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_PAUSE, KeyState::PUSHED));
    mediaLoader_->ReportDropPlayPauseChr(AVRC_ID_PAUSE);
    mediaLoader_->ReportDropPlayPauseChr(AVRC_ID_STOP);
    RefusePlayHelper::GetInstance()->ClearRecord(TEST_KEY_ADDR);
    a2dpService->activeDevice_ = previousActive;
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_NeedDropKeyEventAfterScoEnd_001 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_NeedDropKeyEventWhitelist_001
 * @tc.desc: Pause is allowed for a whitelisted connected sink
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_NeedDropKeyEventWhitelist_001,
    TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_NeedDropKeyEventWhitelist_001 enter");
    A2dpService *a2dpService = GetTestA2dpService();
    ASSERT_NE(a2dpService, nullptr);
    RawAddress previousActive = a2dpService->activeDevice_;
    RawAddress whitelistDevice(TEST_WHITELIST_ADDR);
    std::shared_ptr<A2dpDeviceInfo> whitelistInfo = std::make_shared<A2dpDeviceInfo>(whitelistDevice);
    whitelistInfo->SetConnectState(static_cast<int>(BTConnectState::CONNECTED));
    a2dpService->AddDeviceToList(whitelistDevice.GetAddress().c_str(), whitelistInfo);
    a2dpService->activeDevice_ = whitelistDevice;
    RefusePlayHelper::GetInstance()->ClearRecord(TEST_WHITELIST_ADDR);
    EXPECT_TRUE(RefusePlayHelper::GetInstance()->IsPauseAllowedByWhiteList());
    EXPECT_FALSE(mediaLoader_->IsNeededDropKeyEvent(AVRC_ID_PAUSE, KeyState::PUSHED));
    RefusePlayHelper::GetInstance()->ClearRecord(TEST_WHITELIST_ADDR);
    a2dpService->DeleteDeviceFromList(whitelistDevice);
    a2dpService->activeDevice_ = previousActive;
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_NeedDropKeyEventWhitelist_001 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_DisableBipService_001
 * @tc.desc: Disable BIP service resets the psm with and without a socket listener
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_DisableBipService_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_DisableBipService_001 enter");
    mediaLoader_->bipPsm_ = TEST_BIP_PSM;
    mediaLoader_->DisableBipService();
    EXPECT_EQ(mediaLoader_->GetBipPsm(), 0);

    mediaLoader_->bipPsm_ = TEST_BIP_PSM;
    mediaLoader_->obexServerSocket_ = std::make_shared<ObexServerSocket>(
        TEST_BIP_SERVICE_NAME, TEST_SOCKET_CHANNEL_AUTO, TEST_SOCKET_CHANNEL_AUTO, TEST_EMPTY_UUID, nullptr);
    mediaLoader_->DisableBipService();
    EXPECT_EQ(mediaLoader_->GetBipPsm(), 0);
    EXPECT_EQ(mediaLoader_->obexServerSocket_, nullptr);
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_DisableBipService_001 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_RefusePlayIsNeedToSendPlay_001
 * @tc.desc: IsNeedToSendPlay authorizes auto play only for the active sink within the auth window
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_RefusePlayIsNeedToSendPlay_001,
    TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_RefusePlayIsNeedToSendPlay_001 enter");
    A2dpService *a2dpService = GetTestA2dpService();
    ASSERT_NE(a2dpService, nullptr);
    RawAddress previousActive = a2dpService->activeDevice_;
    a2dpService->activeDevice_ = RawAddress(TEST_KEY_ADDR);
    RefusePlayHelper *helper = RefusePlayHelper::GetInstance();
    helper->mWatingForAuthDevices_.Insert(TEST_KEY_ADDR, GetNowTimeMs());
    EXPECT_TRUE(helper->IsNeedToSendPlay(TEST_KEY_ADDR));
    helper->mWatingForAuthDevices_.Insert(TEST_KEY_ADDR, GetNowTimeMs() - TEST_AUTH_TIMEOUT_OFFSET_MS);
    EXPECT_FALSE(helper->IsNeedToSendPlay(TEST_KEY_ADDR));
    helper->mWatingForAuthDevices_.Insert(TEST_OTHER_ADDR, GetNowTimeMs());
    EXPECT_FALSE(helper->IsNeedToSendPlay(TEST_OTHER_ADDR));
    helper->ClearRecord(TEST_KEY_ADDR);
    helper->ClearRecord(TEST_OTHER_ADDR);
    a2dpService->activeDevice_ = previousActive;
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_RefusePlayIsNeedToSendPlay_001 end");
}

/**
 * @tc.name: AvrcpTgAvsessionMediaLoaderTest_RefusePlayJudgeScoPause_001
 * @tc.desc: JudgeScoPause remembers a recent pause and ignores future or stale pause records
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvsessionMediaLoaderTest, AvrcpTgAvsessionMediaLoaderTest_RefusePlayJudgeScoPause_001,
    TestSize.Level1)
{
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_RefusePlayJudgeScoPause_001 enter");
    A2dpService *a2dpService = GetTestA2dpService();
    ASSERT_NE(a2dpService, nullptr);
    RawAddress previousActive = a2dpService->activeDevice_;
    a2dpService->activeDevice_ = RawAddress(TEST_KEY_ADDR);
    RefusePlayHelper *helper = RefusePlayHelper::GetInstance();
    helper->ClearRecord(TEST_KEY_ADDR);

    TimeRecord recentPause;
    recentPause.lastPauseTime = GetNowTimeMs() - TEST_RECENT_PAUSE_OFFSET_MS;
    helper->mTimeRecordMap_.EnsureInsert(TEST_KEY_ADDR, recentPause);
    helper->JudgeScoPause(TEST_KEY_ADDR);
    bool scoPause = false;
    EXPECT_TRUE(helper->mScoPauseMap_.Find(TEST_KEY_ADDR, scoPause));
    EXPECT_TRUE(scoPause);
    helper->ClearRecord(TEST_KEY_ADDR);

    TimeRecord futurePause;
    futurePause.lastPauseTime = GetNowTimeMs() + TEST_FUTURE_TIME_OFFSET_MS;
    helper->mTimeRecordMap_.EnsureInsert(TEST_KEY_ADDR, futurePause);
    helper->JudgeScoPause(TEST_KEY_ADDR);
    EXPECT_FALSE(helper->mScoPauseMap_.Find(TEST_KEY_ADDR, scoPause));

    TimeRecord stalePause;
    stalePause.lastPauseTime = GetNowTimeMs() - TEST_STALE_PAUSE_OFFSET_MS;
    helper->mTimeRecordMap_.EnsureInsert(TEST_KEY_ADDR, stalePause);
    helper->JudgeScoPause(TEST_KEY_ADDR);
    EXPECT_FALSE(helper->mScoPauseMap_.Find(TEST_KEY_ADDR, scoPause));

    TimeRecord farPastPause;
    farPastPause.lastPauseTime = GetNowTimeMs() - TEST_FAR_PAST_OFFSET_MS;
    helper->mTimeRecordMap_.EnsureInsert(TEST_KEY_ADDR, farPastPause);
    helper->JudgeScoPause(TEST_KEY_ADDR);
    EXPECT_FALSE(helper->mScoPauseMap_.Find(TEST_KEY_ADDR, scoPause));

    helper->ClearRecord(TEST_KEY_ADDR);
    a2dpService->activeDevice_ = previousActive;
    HILOGI("AvrcpTgAvsessionMediaLoaderTest_RefusePlayJudgeScoPause_001 end");
}

}  // namespace bluetooth
}  // namespace OHOS
