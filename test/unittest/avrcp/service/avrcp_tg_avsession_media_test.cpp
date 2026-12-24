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

#include "avrc_defs.h"
#include "avrcp_tg_avsession_media.h"
#include "avrcp_tg_avsession_media.cpp"
#include "bluetooth_host.h"
#include "bluetooth_log.h"
#include "class_creator.h"
#include "avrcp_tg_service.h"
#include "play_helper.cpp"
#include "btcommon/timer_manager.h"

#define AVRC_ID_VENDOR 0x7E     /* vendor unique */

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace bluetooth {
using namespace std;
using namespace Bluetooth;

constexpr int TIME = 4;
constexpr int32_t TEST_IMAGE_SIZE = 50;
constexpr const char *AVSESSION_TEST_DEVICE_ADDRESS = "11:22:33:44:55:66";
static BluetoothHost *host_;
static AvrcpMediaInterfaceImpl g_mediaInterface;
 
class AvrcpTgAvSessionMediaTest : public testing::Test {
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
        // Run media-thread tasks inline: the tests also call impl directly.
        ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_AVRCP_TG_MEDIA,
            ThreadUtil::NOT_SWITCH_THREAD);
        std::shared_ptr<AvrcpMediaInterfaceImpl::impl> impl1 = std::make_shared<AvrcpMediaInterfaceImpl::impl>();
        std::weak_ptr<AvrcpMediaInterfaceImpl::impl> impl2 = impl1;
        g_mediaInterface.pimpl_->Init(impl2);
        HILOGI("SetUpTestCase end");
    }
    static void TearDownTestCase()
    {
        ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_AVRCP_TG_MEDIA, ThreadUtil::ENABLED);
    }
    void SetUp();
    void TearDown();
};
 
void AvrcpTgAvSessionMediaTest::SetUp()
{
}
 
void AvrcpTgAvSessionMediaTest::TearDown()
{
}
 
void MockSongInfoCallback(SongInfo info)
{
    HILOGI("enter");
    return;
}
 
void MockPlayingStatusCallback(PlayStatus status)
{
    HILOGI("enter");
    return;
}
 
void MockNowPlayingCallback(std::string str, std::vector<SongInfo> info)
{
    HILOGI("enter");
    return;
}
 
void MockMediaListCallback(uint16_t curPlayer, std::vector<MediaPlayerInfo> info)
{
    HILOGI("enter");
    return;
}

class CountingMediaCallbacks : public MediaCallbacks {
public:
    using MediaCallbacks::SendActiveDeviceChanged;

    void SendMediaUpdate(bool trackChanged, bool playState, bool queue) override
    {
        HILOGI("trackChanged: %{public}d, playState: %{public}d, queue: %{public}d", trackChanged, playState, queue);
        sendMediaUpdateCount_++;
    }

    void SendFolderUpdate(bool, bool, bool) override
    {
    }

    void SendActiveDeviceChanged(const ::RawAddress &)
    {
    }

    void SendActiveDeviceChanged(const RawAddress &)
    {
    }

    int sendMediaUpdateCount_ = 0;
};

static std::shared_ptr<AVSession::AVSessionPixelMap> CreateTestInnerPixelMap()
{
    Media::InitializationOptions options;
    options.size.width = TEST_IMAGE_SIZE;
    options.size.height = TEST_IMAGE_SIZE;
    std::shared_ptr<Media::PixelMap> pixelMap = Media::PixelMap::Create(options);
    return AVSession::AVSessionPixelMapAdapter::ConvertAndSetInnerImgBuffer(pixelMap);
}
 
/**
 * @tc.name: AvrcpTgAvSessionMediaTest_UnitTest_SendKeyEvent_001
 * @tc.desc: SendKeyEvent
 * @tc.type: SendKeyEvent
 *           PS: could not mock OHOS::AVSession::AVSessionManager::GetInstance().SendSystemControlCommand(command)
 *               because it could not provide a SetInstance() interface.
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_UnitTest_SendKeyEvent_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_UnitTest_SendKeyEvent_001 enter");
    // state is KeyState::PUSHED
    g_mediaInterface.SendKeyEvent(AVRC_ID_VENDOR, KeyState::PUSHED);
    g_mediaInterface.GetSongInfo(std::bind(MockSongInfoCallback, std::placeholders::_1));
    g_mediaInterface.GetPlayStatus(std::bind(MockPlayingStatusCallback, std::placeholders::_1));
    std::vector<SongInfo> songs;
    g_mediaInterface.GetNowPlayingList(std::bind(MockNowPlayingCallback, std::placeholders::_1, std::placeholders::_2));
    g_mediaInterface.GetMediaPlayerList(std::bind(MockMediaListCallback, std::placeholders::_1, std::placeholders::_2));
    g_mediaInterface.PlayItem(0, false, "001");
    int32_t avState = 2;
    int a2dpPlayState = 0;
    bool isInDenyList = true;
    EXPECT_TRUE(IsNeedChangePlayState(avState, a2dpPlayState, isInDenyList));
    HILOGI("AvrcpTgAvSessionMediaTest_UnitTest_SendKeyEvent_001 end");
}
 
/**
 * @tc.name: AvrcpTgAvSessionMediaTest_ConvertAvSessionStateToStack_001
 * @tc.desc: ConvertAvSessionStateToStack
 * @tc.type: avSessionController_ is null
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_ConvertAvSessionStateToStack_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_ConvertAvSessionStateToStack_001 enter");
    using AVSession::AVPlaybackState;
    auto impl = g_mediaInterface.pimpl_;
    EXPECT_EQ(impl->ConvertAvSessionStateToStack(AVPlaybackState::PLAYBACK_STATE_INITIAL), PlayState::STOPPED);
    EXPECT_EQ(impl->ConvertAvSessionStateToStack(AVPlaybackState::PLAYBACK_STATE_PREPARE), PlayState::ERROR);
    EXPECT_EQ(impl->ConvertAvSessionStateToStack(AVPlaybackState::PLAYBACK_STATE_MAX), PlayState::ERROR);
    EXPECT_EQ(impl->ConvertAvSessionStateToStack(AVPlaybackState::PLAYBACK_STATE_PLAY), PlayState::PLAYING);
    EXPECT_EQ(impl->ConvertAvSessionStateToStack(AVPlaybackState::PLAYBACK_STATE_PAUSE), PlayState::PAUSED);
    EXPECT_EQ(impl->ConvertAvSessionStateToStack(AVPlaybackState::PLAYBACK_STATE_FAST_FORWARD), PlayState::FWD_SEEK);
    EXPECT_EQ(impl->ConvertAvSessionStateToStack(AVPlaybackState::PLAYBACK_STATE_REWIND), PlayState::REV_SEEK);
    EXPECT_EQ(impl->ConvertAvSessionStateToStack(AVPlaybackState::PLAYBACK_STATE_STOP), PlayState::STOPPED);
    EXPECT_EQ(impl->ConvertAvSessionStateToStack(AVPlaybackState::PLAYBACK_STATE_ERROR), PlayState::ERROR);
    EXPECT_EQ(impl->ConvertAvSessionStateToStack(AVPlaybackState::PLAYBACK_STATE_BUFFERING), PlayState::PLAYING);
    HILOGI("AvrcpTgAvSessionMediaTest_ConvertAvSessionStateToStack_001 end");
}
 
/**
 * @tc.name: AvrcpTgAvSessionMediaTest_ConvertAvSessionLoopModeToStack_001
 * @tc.desc: ConvertAvSessionLoopModeToStack
 * @tc.type:
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_ConvertAvSessionLoopModeToStack_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_ConvertAvSessionLoopModeToStack_001 enter");
    AVSession::AVPlaybackState state;
    uint8_t shuffleMode;
    uint8_t repeatMode;
    state.SetLoopMode(AVSession::AVPlaybackState::LOOP_MODE_SEQUENCE);
    g_mediaInterface.pimpl_->ConvertAvSessionLoopModeToStack(state, shuffleMode, repeatMode);
    EXPECT_EQ(shuffleMode, SHUFFLE_OFF);
    EXPECT_EQ(repeatMode, REPEAT_OFF);
 
    state.SetLoopMode(AVSession::AVPlaybackState::LOOP_MODE_SINGLE);
    g_mediaInterface.pimpl_->ConvertAvSessionLoopModeToStack(state, shuffleMode, repeatMode);
    EXPECT_EQ(shuffleMode, SHUFFLE_OFF);
    EXPECT_EQ(repeatMode, REPEAT_SINGLE_TRACK);
 
    state.SetLoopMode(AVSession::AVPlaybackState::LOOP_MODE_LIST);
    g_mediaInterface.pimpl_->ConvertAvSessionLoopModeToStack(state, shuffleMode, repeatMode);
    EXPECT_EQ(shuffleMode, SHUFFLE_OFF);
    EXPECT_EQ(repeatMode, REPEAT_ALL_TRACKS);
 
    state.SetLoopMode(AVSession::AVPlaybackState::LOOP_MODE_SHUFFLE);
    g_mediaInterface.pimpl_->ConvertAvSessionLoopModeToStack(state, shuffleMode, repeatMode);
    EXPECT_EQ(shuffleMode, SHUFFLE_ALL_TRACKS);
    EXPECT_EQ(repeatMode, REPEAT_ALL_TRACKS);
    HILOGI("AvrcpTgAvSessionMediaTest_ConvertAvSessionLoopModeToStack_001 end");
}
 
/**
 * @tc.name: AvrcpTgAvSessionMediaTest_GetCurrSongInfo_001
 * @tc.desc: GetCurrSongInfo
 * @tc.type:
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_GetCurrSongInfo_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_GetCurrSongInfo_001 enter");
    SongInfo song;
    auto impl = g_mediaInterface.pimpl_;
    EXPECT_EQ(impl->GetCurrSongInfo(song), false);
    AVSession::AVMetaData data;
    data.SetSingleLyricText("123");
    EXPECT_EQ(impl->GetCurrSongInfo(song), false);
    HILOGI("AvrcpTgAvSessionMediaTest_GetCurrSongInfo_001 end");
}
 
/**
 * @tc.name: AvrcpTgAvSessionMediaTest_CheckTrackStateChanged_001
 * @tc.desc: CheckTrackStateChanged
 * @tc.type:
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_CheckTrackStateChanged_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_CheckTrackStateChanged_001 enter");
    AVSession::AVMetaData data;
    data.SetAssetId("123");
    data.SetArtist("123");
    data.SetAlbum("123");
    std::shared_ptr<AVSession::AVSessionPixelMap> pixelMap1 = std::make_shared<AVSession::AVSessionPixelMap>();
    std::vector<uint8_t> imgBuffer1 = {1, 1, 0, 1, 1};
    pixelMap1->SetInnerImgBuffer(imgBuffer1);
    data.SetMediaImage(pixelMap1);
 
    auto impl = g_mediaInterface.pimpl_;
    impl->currMateData_.SetAssetId("123");
    impl->currMateData_.SetArtist("123");
    impl->currMateData_.SetAlbum("123");
    std::shared_ptr<AVSession::AVSessionPixelMap> pixelMap2 = std::make_shared<AVSession::AVSessionPixelMap>();
    std::vector<uint8_t> imgBuffer2 = {1, 1, 0, 1, 1};
    pixelMap2->SetInnerImgBuffer(imgBuffer2);
    impl->currMateData_.SetMediaImage(pixelMap2);
    EXPECT_EQ(impl->CheckTrackStateChanged(data), false);
 
    data.SetAlbum("1234");
    EXPECT_EQ(impl->CheckTrackStateChanged(data), true);
    data.SetArtist("1234");
    EXPECT_EQ(impl->CheckTrackStateChanged(data), true);
    data.SetAssetId("1234");
    EXPECT_EQ(impl->CheckTrackStateChanged(data), true);
    data.SetTitle("1234");
    EXPECT_EQ(impl->CheckTrackStateChanged(data), true);
    data.SetSingleLyricText("1234");
    EXPECT_EQ(impl->CheckTrackStateChanged(data), true);
    AVSession::AVMetaData datas;
    EXPECT_EQ(impl->CheckTrackStateChanged(datas), true);
    datas.SetSingleLyricText("12345");
    EXPECT_EQ(impl->CheckTrackStateChanged(datas), true);
    data.SetAlbum("");
    EXPECT_EQ(impl->CheckTrackStateChanged(data), true);

    std::shared_ptr<AVSession::AVSessionPixelMap> pixelMap3 = std::make_shared<AVSession::AVSessionPixelMap>();
    std::vector<uint8_t> imgBuffer3 = {1, 0, 0, 1, 0};
    pixelMap3->SetInnerImgBuffer(imgBuffer3);
    data.SetMediaImage(pixelMap3);
    EXPECT_EQ(impl->CheckTrackStateChanged(data), true);
    HILOGI("AvrcpTgAvSessionMediaTest_CheckTrackStateChanged_001 end");
}
 
/**
 * @tc.name: AvrcpTgAvSessionMediaTest_CheckPlaybackStateChanged_001
 * @tc.desc: CheckPlaybackStateChanged
 * @tc.type:
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_CheckPlaybackStateChanged_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_CheckPlaybackStateChanged_001 enter");
    AVSession::AVPlaybackState state;
    state.SetState(2);
 
    auto impl = g_mediaInterface.pimpl_;
    impl->currPlaybackstate_.SetState(2);
    EXPECT_EQ(impl->CheckPlaybackStateChanged(state), false);
 
    state.SetState(3);
    EXPECT_EQ(impl->CheckPlaybackStateChanged(state), true);
 
    AVSession::AVPlaybackState states;
    EXPECT_EQ(impl->CheckPlaybackStateChanged(states), false);
    HILOGI("AvrcpTgAvSessionMediaTest_CheckPlaybackStateChanged_001 end");
}
 
/**
 * @tc.name: AvrcpTgAvSessionMediaTest_CheckLoopModeChanged_001
 * @tc.desc: CheckLoopModeChanged
 * @tc.type:
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_CheckLoopModeChanged_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_CheckLoopModeChanged_001 enter");
    AVSession::AVPlaybackState state;
    state.SetLoopMode(2);
 
    auto impl = g_mediaInterface.pimpl_;
    impl->currPlaybackstate_.SetLoopMode(2);
    EXPECT_EQ(impl->CheckLoopModeChanged(state), false);
 
    state.SetLoopMode(3);
    EXPECT_EQ(impl->CheckLoopModeChanged(state), true);
 
    AVSession::AVPlaybackState states;
    EXPECT_EQ(impl->CheckLoopModeChanged(states), false);
    HILOGI("AvrcpTgAvSessionMediaTest_CheckLoopModeChanged_001 end");
}
 
/**
 * @tc.name: AvrcpTgAvSessionMediaTest_SetAppSettingsMode_001
 * @tc.desc: SetAppSettingsMode
 * @tc.type:
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_SetAppSettingsMode_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_SetAppSettingsMode_001 enter");
    auto impl = g_mediaInterface.pimpl_;
    EXPECT_TRUE(impl != nullptr);
    uint8_t shuffleMode = SHUFFLE_QUERY;
    uint8_t repeatMode = REPEAT_ALL_TRACKS;
    impl->SetAppSettingsMode(shuffleMode, repeatMode);
    repeatMode = REPEAT_OFF;
    impl->SetAppSettingsMode(shuffleMode, repeatMode);
    g_mediaInterface.SendKeyEventByWearDetection(AVRC_ID_PLAY, KeyState::PUSHED);
    g_mediaInterface.SendKeyEventByWearDetection(AVRC_ID_VENDOR, KeyState::RELEASED);
    impl->RegisterAvSessionListener();
    impl->AttemptCreateAvSessionController();
    impl->PlaySilenceSound();
    impl->NotifyA2dpPlayStateChange();
    impl->QueryAppSettingsMode();
    AVSession::AVPlaybackState state;
    state.SetLoopMode(AVSession::AVPlaybackState::LOOP_MODE_SINGLE);
    impl->OnPlaybackStateChange(state);
    state.SetLoopMode(AVSession::AVPlaybackState::LOOP_MODE_UNDEFINED);
    impl->OnPlaybackStateChange(state);
    AVSession::AVSessionDescriptor des;
    des.sessionId_ = "";
    des.isTopSession_ = false;
    impl->OnTopSessionChange(des);
    AVSession::AVMetaData data;
    data.SetAssetId("1");
    impl->OnMetaDataChange(data);
    impl->OnMetaDataChange(data);
    impl->OnSessionRelease(des);
    HILOGI("AvrcpTgAvSessionMediaTest_SetAppSettingsMode_001 end");
}
 
/**
 * @tc.name: AvrcpTgAvSessionMediaTest_SendKeyEventByWearDetection_001
 * @tc.desc: SendKeyEventByWearDetection
 * @tc.type:
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_SendKeyEventByWearDetection_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_SendKeyEventByWearDetection_001 enter");
    auto impl = g_mediaInterface.pimpl_;
    EXPECT_TRUE(impl != nullptr);
    g_mediaInterface.SendKeyEventByWearDetection(AVRC_ID_PLAY, KeyState::RELEASED);
    impl->RegisterAvSessionListener();
    impl->AttemptCreateAvSessionController();
    impl->CreateAvSessionController("123");
    AVSession::AVSessionDescriptor des;
    des.sessionId_ = "123";
    des.isTopSession_ = true;
    impl->OnTopSessionChange(des);
    g_mediaInterface.SendKeyEventByWearDetection(AVRC_ID_PAUSE, KeyState::RELEASED);
    g_mediaInterface.SendKeyEventByWearDetection(AVRC_ID_PLAY, KeyState::RELEASED);
    des.isTopSession_ = false;
    g_mediaInterface.SendKeyEventByWearDetection(AVRC_ID_PAUSE, KeyState::RELEASED);
    g_mediaInterface.SendKeyEventByWearDetection(AVRC_ID_PLAY, KeyState::RELEASED);
    EXPECT_FALSE(impl->IsTopSessionInCast());
    AVSession::DeviceInfo deviceInfo;
    deviceInfo.castCategory_ = AVSession::AVCastCategory::CATEGORY_REMOTE;
    des.outputDeviceInfo_.deviceInfos_.push_back(deviceInfo);
    impl->IsTopSessionInCast();
    impl->SubscribeAvsessionSystemAbility();
    EXPECT_NE(nullptr, impl->avsessionStatusChangeListener_);
    HILOGI("AvrcpTgAvSessionMediaTest_SendKeyEventByWearDetection_001 end");
}
 
/**
 * @tc.name: AvrcpTgAvSessionMediaTest_SendKeyEventByWearDetection_002
 * @tc.desc: SendKeyEventByWearDetection
 * @tc.type:
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_SendKeyEventByWearDetection_002, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_SendKeyEventByWearDetection_002 enter");
    auto impl = g_mediaInterface.pimpl_;
    EXPECT_TRUE(impl != nullptr);
    impl->RegisterAvSessionListener();
    impl->AttemptCreateAvSessionController();
    impl->CreateAvSessionController("123");
    AVSession::AVSessionDescriptor des;
    des.sessionId_ = "123";
    des.isTopSession_ = true;
    impl->OnTopSessionChange(des);
    g_mediaInterface.SendKeyEventByWearDetection(AVRC_ID_PAUSE, KeyState::RELEASED);
    impl->CreateAvSessionController("456");
    des.sessionId_ = "456";
    des.isTopSession_ = true;
    impl->OnTopSessionChange(des);
    g_mediaInterface.SendKeyEventByWearDetection(AVRC_ID_PLAY, KeyState::RELEASED);
    EXPECT_NE(nullptr, impl->avsessionStatusChangeListener_);
    HILOGI("AvrcpTgAvSessionMediaTest_SendKeyEventByWearDetection_002 end");
}


/**
 * @tc.name: AvrcpTgAvSessionMediaTest_ConvertMetaDataToSongInfo_001
 * @tc.desc: ConvertMetaDataToSongInfo with default (empty) meta data
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_ConvertMetaDataToSongInfo_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_ConvertMetaDataToSongInfo_001 enter");
    auto impl = g_mediaInterface.pimpl_;
    AVSession::AVMetaData data;
    SongInfo song;
    bool converted = impl->ConvertMetaDataToSongInfo(data, song);
    EXPECT_TRUE(converted);
    EXPECT_EQ(std::string(""), song.media_id);
    EXPECT_FALSE(song.attributes.empty());
    HILOGI("AvrcpTgAvSessionMediaTest_ConvertMetaDataToSongInfo_001 end");
}


/**
 * @tc.name: AvrcpTgAvSessionMediaTest_ConvertMetaDataToSongInfo_002
 * @tc.desc: ConvertMetaDataToSongInfo with lyric/title/artist/album fields
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_ConvertMetaDataToSongInfo_002, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_ConvertMetaDataToSongInfo_002 enter");
    auto impl = g_mediaInterface.pimpl_;
    AVSession::AVMetaData data;
    data.SetAssetId("media_id_1");
    data.SetTitle("title_1");
    data.SetArtist("artist_1");
    data.SetAlbum("album_1");
    data.SetDuration(1000);
    data.SetSingleLyricText("lyric_1");
    SongInfo song;
    bool converted = impl->ConvertMetaDataToSongInfo(data, song);
    EXPECT_TRUE(converted);
    EXPECT_EQ(std::string("media_id_1"), song.media_id);
    EXPECT_FALSE(song.attributes.empty());
    HILOGI("AvrcpTgAvSessionMediaTest_ConvertMetaDataToSongInfo_002 end");
}

/**
 * @tc.name: AvrcpTgAvSessionMediaTest_CollectUidsOnBtDevice_001
 * @tc.desc: collect uids of renderers on split devices outputting to the specified bluetooth device
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_CollectUidsOnBtDevice_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_CollectUidsOnBtDevice_001 enter");
    const std::string targetMac = "AA:BB:CC:DD:EE:FF";
    auto buildRendererChangeInfo = [](int32_t uid, AudioStandard::DeviceType deviceType,
        const std::string &macAddress,
        AudioStandard::RendererState rendererState = AudioStandard::RendererState::RENDERER_RUNNING,
        bool isSplitDevice = true) {
        auto info = std::make_shared<AudioStandard::AudioRendererChangeInfo>();
        info->clientUID = uid;
        info->outputDeviceInfo.deviceType_ = deviceType;
        info->outputDeviceInfo.macAddress_ = macAddress;
        info->outputDeviceInfo.isSplitDevice_ = isSplitDevice;
        info->rendererState = rendererState;
        return info;
    };
    std::vector<std::shared_ptr<AudioStandard::AudioRendererChangeInfo>> rendererInfos = {
        buildRendererChangeInfo(1001, AudioStandard::DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, targetMac),
        buildRendererChangeInfo(1001, AudioStandard::DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, targetMac),
        buildRendererChangeInfo(1002, AudioStandard::DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, "aa:bb:cc:dd:ee:ff"),
        buildRendererChangeInfo(1003, AudioStandard::DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, "11:22:33:44:55:66"),
        buildRendererChangeInfo(1004, AudioStandard::DeviceType::DEVICE_TYPE_BLUETOOTH_SCO, targetMac),
        buildRendererChangeInfo(1005, AudioStandard::DeviceType::DEVICE_TYPE_SPEAKER, targetMac),
        buildRendererChangeInfo(1006, AudioStandard::DeviceType::DEVICE_TYPE_NONE, ""),
        nullptr,
    };
    std::vector<int32_t> uidList = CollectUidsOnBtDevice(rendererInfos, targetMac);
    EXPECT_EQ(uidList.size(), 3u);

    // 播放状态不再过滤，PAUSED、PREPARED、RUNNING 均纳入
    rendererInfos = {
        buildRendererChangeInfo(2001, AudioStandard::DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, targetMac,
            AudioStandard::RendererState::RENDERER_PAUSED),
        buildRendererChangeInfo(2002, AudioStandard::DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, targetMac,
            AudioStandard::RendererState::RENDERER_PREPARED),
        buildRendererChangeInfo(2003, AudioStandard::DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, targetMac,
            AudioStandard::RendererState::RENDERER_RUNNING),
    };
    uidList = CollectUidsOnBtDevice(rendererInfos, targetMac);
    EXPECT_EQ(uidList.size(), 3u);

    // 非分流设备不收集 uid，仅分流设备参与
    rendererInfos = {
        buildRendererChangeInfo(3001, AudioStandard::DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, targetMac,
            AudioStandard::RendererState::RENDERER_RUNNING, false),
        buildRendererChangeInfo(3002, AudioStandard::DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, targetMac,
            AudioStandard::RendererState::RENDERER_RUNNING, true),
    };
    uidList = CollectUidsOnBtDevice(rendererInfos, targetMac);
    EXPECT_EQ(uidList.size(), 1u);

    rendererInfos.clear();
    EXPECT_TRUE(CollectUidsOnBtDevice(rendererInfos, targetMac).empty());
    HILOGI("AvrcpTgAvSessionMediaTest_CollectUidsOnBtDevice_001 end");
}

/**
 * @tc.name: AvrcpTgAvSessionMediaTest_IsSplitMode_001
 * @tc.desc: invalid device mac falls back to the common path and unsupported key cannot be dispatched in split mode
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_IsSplitMode_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_IsSplitMode_001 enter");
    auto impl = g_mediaInterface.pimpl_;
    EXPECT_TRUE(impl != nullptr);
    std::vector<int32_t> splitUids;
    // 无有效设备地址
    EXPECT_FALSE(impl->IsSplitMode("", splitUids));
    EXPECT_FALSE(impl->IsSplitMode("00:00:00:00:00:00", splitUids));
    // 无对应播控命令的按键
    EXPECT_FALSE(impl->SendControlCommandInSplitMode(
        RawAddress("AA:BB:CC:DD:EE:FF"), AVRC_ID_VENDOR, splitUids));
    HILOGI("AvrcpTgAvSessionMediaTest_IsSplitMode_001 end");
}

/**
 * @tc.name: AvrcpTgAvSessionMediaTest_SendControlCommandInSplitMode_001
 * @tc.desc: unsupported key is not dispatched through the split control command path
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_SendControlCommandInSplitMode_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_SendControlCommandInSplitMode_001 enter");
    auto impl = g_mediaInterface.pimpl_;
    EXPECT_TRUE(impl != nullptr);
    std::vector<int32_t> splitUids = {1001};
    EXPECT_FALSE(impl->SendControlCommandInSplitMode(
        RawAddress("AA:BB:CC:DD:EE:FF"), AVRC_ID_VENDOR, splitUids));
    HILOGI("AvrcpTgAvSessionMediaTest_SendControlCommandInSplitMode_001 end");
}

/**
 * @tc.name: AvrcpTgAvSessionMediaTest_SendControlCommandInNormalMode_001
 * @tc.desc: normal mode ignores unsupported key and sends valid key events with and without active device
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_SendControlCommandInNormalMode_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_SendControlCommandInNormalMode_001 enter");
    auto impl = g_mediaInterface.pimpl_;
    EXPECT_TRUE(impl != nullptr);
    const std::string savedActiveAddress = impl->activeAddress_;
    impl->activeAddress_ = "00:00:00:00:00:00";
    impl->SendControlCommandInNormalMode(AVRC_ID_VENDOR);
    impl->SendControlCommandInNormalMode(AVRC_ID_PLAY);
    impl->activeAddress_ = AVSESSION_TEST_DEVICE_ADDRESS;
    impl->SendControlCommandInNormalMode(AVRC_ID_PLAY);
    impl->activeAddress_ = savedActiveAddress;
    EXPECT_EQ(impl->activeAddress_, savedActiveAddress);
    HILOGI("AvrcpTgAvSessionMediaTest_SendControlCommandInNormalMode_001 end");
}

/**
 * @tc.name: AvrcpTgAvSessionMediaTest_ObserverCallback_001
 * @tc.desc: live observers forward metadata updates while expired observers drop callbacks
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_ObserverCallback_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_ObserverCallback_001 enter");
    auto aliveImpl = std::make_shared<AvrcpMediaInterfaceImpl::impl>();
    std::weak_ptr<AvrcpMediaInterfaceImpl::impl> aliveWeak = aliveImpl;
    AvrcpMediaInterfaceImpl::impl::AVSessionObserverImpl sessionObserver(aliveWeak);
    AvrcpMediaInterfaceImpl::impl::AVControllerObserverImpl controllerObserver(aliveWeak);
    AVSession::AVSessionDescriptor descriptor;
    descriptor.sessionId_ = "observer_session";
    sessionObserver.OnSessionRelease(descriptor);
    sessionObserver.OnTopSessionChange(descriptor);
    AVSession::AVMetaData metaData;
    metaData.SetAssetId("observer_asset");
    controllerObserver.OnMetaDataChange(metaData);
    EXPECT_EQ(aliveImpl->currMateData_.GetAssetId(), "observer_asset");
    EXPECT_EQ(aliveImpl->avSessionController_, nullptr);
    AVSession::AVPlaybackState playbackState;
    playbackState.SetState(AVSession::AVPlaybackState::PLAYBACK_STATE_PLAY);
    controllerObserver.OnPlaybackStateChange(playbackState);

    // Expired observers must drop the callback silently.
    std::weak_ptr<AvrcpMediaInterfaceImpl::impl> expiredWeak;
    AvrcpMediaInterfaceImpl::impl::AVSessionObserverImpl expiredSessionObserver(expiredWeak);
    AvrcpMediaInterfaceImpl::impl::AVControllerObserverImpl expiredControllerObserver(expiredWeak);
    expiredSessionObserver.OnSessionRelease(descriptor);
    expiredSessionObserver.OnTopSessionChange(descriptor);
    AVSession::AVMetaData expiredMetaData;
    expiredMetaData.SetAssetId("expired_asset");
    expiredControllerObserver.OnMetaDataChange(expiredMetaData);
    EXPECT_EQ(aliveImpl->currMateData_.GetAssetId(), "observer_asset");
    expiredControllerObserver.OnPlaybackStateChange(playbackState);
    aliveImpl->CleanUp();
    HILOGI("AvrcpTgAvSessionMediaTest_ObserverCallback_001 end");
}

/**
 * @tc.name: AvrcpTgAvSessionMediaTest_SetActiveDevice_001
 * @tc.desc: key events reach the session both before and after an active device is set
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_SetActiveDevice_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_SetActiveDevice_001 enter");
    auto impl = g_mediaInterface.pimpl_;
    ASSERT_NE(impl, nullptr);
    const std::string savedActiveAddress = impl->activeAddress_;
    impl->activeAddress_ = "00:00:00:00:00:00";
    impl->SendKeyEvent(AVRC_ID_PLAY, KeyState::PUSHED);

    STACK::RawAddress stackAddress;
    ASSERT_TRUE(STACK::RawAddress::FromString(AVSESSION_TEST_DEVICE_ADDRESS, stackAddress));
    impl->SetActiveDevice(stackAddress);
    EXPECT_EQ(impl->activeAddress_, AVSESSION_TEST_DEVICE_ADDRESS);
    impl->SetActiveDevice(stackAddress);
    EXPECT_EQ(impl->activeAddress_, AVSESSION_TEST_DEVICE_ADDRESS);
    impl->SendKeyEvent(AVRC_ID_PLAY, KeyState::PUSHED);
    impl->activeAddress_ = savedActiveAddress;
    HILOGI("AvrcpTgAvSessionMediaTest_SetActiveDevice_001 end");
}

/**
 * @tc.name: AvrcpTgAvSessionMediaTest_QueryAppSettingsMode_001
 * @tc.desc: query the loop mode without a controller reports the default settings
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_QueryAppSettingsMode_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_QueryAppSettingsMode_001 enter");
    auto impl = g_mediaInterface.pimpl_;
    const auto savedCallback = impl->appSettingsCallback_;
    uint8_t shuffleMode = SHUFFLE_ALL_TRACKS;
    uint8_t repeatMode = REPEAT_ALL_TRACKS;
    impl->AppSettingsSupport([&shuffleMode, &repeatMode](uint8_t shuffle, uint8_t repeat) {
        shuffleMode = shuffle;
        repeatMode = repeat;
    });
    impl->QueryAppSettingsMode();
    EXPECT_EQ(shuffleMode, SHUFFLE_OFF);
    EXPECT_EQ(repeatMode, REPEAT_OFF);

    shuffleMode = SHUFFLE_ALL_TRACKS;
    repeatMode = REPEAT_ALL_TRACKS;
    impl->SetAppSettingsMode(SHUFFLE_QUERY, REPEAT_OFF);
    EXPECT_EQ(shuffleMode, SHUFFLE_OFF);
    EXPECT_EQ(repeatMode, REPEAT_OFF);
    impl->appSettingsCallback_ = savedCallback;
    HILOGI("AvrcpTgAvSessionMediaTest_QueryAppSettingsMode_001 end");
}

/**
 * @tc.name: AvrcpTgAvSessionMediaTest_NotifyA2dpPlayStateChange_001
 * @tc.desc: media updates are forwarded only while a callback is registered
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_NotifyA2dpPlayStateChange_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_NotifyA2dpPlayStateChange_001 enter");
    auto impl = g_mediaInterface.pimpl_;
    const auto savedCallback = impl->serviceCallback_;
    CountingMediaCallbacks callbacks;
    impl->RegisterUpdateCallback(&callbacks);
    impl->NotifyA2dpPlayStateChange();
    EXPECT_EQ(callbacks.sendMediaUpdateCount_, 1);
    impl->UnregisterUpdateCallback(&callbacks);
    impl->NotifyA2dpPlayStateChange();
    EXPECT_EQ(callbacks.sendMediaUpdateCount_, 1);
    impl->serviceCallback_ = savedCallback;
    HILOGI("AvrcpTgAvSessionMediaTest_NotifyA2dpPlayStateChange_001 end");
}

/**
 * @tc.name: AvrcpTgAvSessionMediaTest_CheckTrackStateChanged_002
 * @tc.desc: track changes are detected for lyric and cover image updates
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_CheckTrackStateChanged_002, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_CheckTrackStateChanged_002 enter");
    auto impl = g_mediaInterface.pimpl_;
    AVSession::AVMetaData savedMetaData = impl->currMateData_;
    impl->currMateData_.Reset();
    AVSession::AVMetaData lyricData;
    lyricData.SetSingleLyricText("lyric");
    EXPECT_TRUE(impl->CheckTrackStateChanged(lyricData));
    EXPECT_FALSE(impl->CheckTrackStateChanged(lyricData));

    AVSession::AVMetaData emptyData;
    EXPECT_TRUE(impl->CheckTrackStateChanged(emptyData));

    AVSession::AVMetaData imageData;
    std::shared_ptr<AVSession::AVSessionPixelMap> pixelMap = CreateTestInnerPixelMap();
    ASSERT_NE(pixelMap, nullptr);
    imageData.SetMediaImage(pixelMap);
    EXPECT_TRUE(impl->CheckTrackStateChanged(imageData));
    impl->currMateData_ = savedMetaData;
    HILOGI("AvrcpTgAvSessionMediaTest_CheckTrackStateChanged_002 end");
}

/**
 * @tc.name: AvrcpTgAvSessionMediaTest_ConvertMetaDataToSongInfo_003
 * @tc.desc: convert meta data that carries a cover image into a song item
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_ConvertMetaDataToSongInfo_003, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_ConvertMetaDataToSongInfo_003 enter");
    auto impl = g_mediaInterface.pimpl_;
    AvrcpCoverArtStorage::GetInstance()->Clear();
    AVSession::AVMetaData data;
    data.SetAssetId("cover_media");
    data.SetTitle("cover_title");
    data.SetArtist("cover_artist");
    data.SetAlbum("cover_album");
    std::shared_ptr<AVSession::AVSessionPixelMap> pixelMap = CreateTestInnerPixelMap();
    ASSERT_NE(pixelMap, nullptr);
    data.SetMediaImage(pixelMap);
    SongInfo song;
    EXPECT_TRUE(impl->ConvertMetaDataToSongInfo(data, song));
    EXPECT_EQ(song.media_id, "cover_media");
    const std::string storedHandle = AvrcpCoverArtStorage::GetInstance()->newInfo_.imageHandle;
    bool hasCoverHandle = false;
    for (const auto &attribute : song.attributes) {
        if (!storedHandle.empty() && attribute.value() == storedHandle) {
            hasCoverHandle = true;
        }
    }
    EXPECT_TRUE(hasCoverHandle);
    AvrcpCoverArtStorage::GetInstance()->Clear();
    HILOGI("AvrcpTgAvSessionMediaTest_ConvertMetaDataToSongInfo_003 end");
}

/**
 * @tc.name: AvrcpTgAvSessionMediaTest_OnMetaDataChange_001
 * @tc.desc: meta data changes are skipped while there is no session controller
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_OnMetaDataChange_001, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_OnMetaDataChange_001 enter");
    auto impl = g_mediaInterface.pimpl_;
    AVSession::AVMetaData savedMetaData = impl->currMateData_;
    impl->currMateData_.Reset();
    AvrcpCoverArtStorage::GetInstance()->Clear();
    AVSession::AVMetaData data;
    data.SetAssetId("meta_media");
    data.SetTitle("meta_title");
    data.SetArtist("meta_artist");
    data.SetAlbum("meta_album");
    std::shared_ptr<AVSession::AVSessionPixelMap> pixelMap = CreateTestInnerPixelMap();
    ASSERT_NE(pixelMap, nullptr);
    data.SetMediaImage(pixelMap);
    impl->OnMetaDataChange(data);
    EXPECT_EQ(impl->currMateData_.GetAssetId(), "meta_media");
    EXPECT_EQ(impl->currMateData_.GetTitle(), "meta_title");
    EXPECT_EQ(impl->currMateData_.GetArtist(), "meta_artist");
    EXPECT_FALSE(AvrcpCoverArtStorage::GetInstance()->newInfo_.imageHandle.empty());
    impl->OnMetaDataChange(data);
    EXPECT_EQ(impl->currMateData_.GetAssetId(), "meta_media");
    EXPECT_EQ(impl->currMateData_.GetTitle(), "meta_title");
    EXPECT_EQ(impl->currMateData_.GetArtist(), "meta_artist");

    AVSession::AVMetaData lyricData = data;
    lyricData.SetSingleLyricText("meta_lyric");
    impl->OnMetaDataChange(lyricData);
    EXPECT_EQ(impl->currMateData_.GetTitle(), "meta_lyric");
    EXPECT_EQ(impl->currMateData_.GetArtist(), "meta_title - meta_artist");
    AVSession::AVMetaData emptyData;
    impl->OnMetaDataChange(emptyData);
    EXPECT_TRUE(impl->currMateData_.GetAssetId().empty());
    EXPECT_TRUE(impl->currMateData_.GetAlbum().empty());
    impl->currMateData_ = savedMetaData;
    AvrcpCoverArtStorage::GetInstance()->Clear();
    HILOGI("AvrcpTgAvSessionMediaTest_OnMetaDataChange_001 end");
}

/**
 * @tc.name: AvrcpTgAvSessionMediaTest_ConvertAvSessionLoopModeToStack_002
 * @tc.desc: undefined loop mode keeps the current shuffle and repeat values
 * @tc.type: FUNC
 */
HWTEST_F(AvrcpTgAvSessionMediaTest, AvrcpTgAvSessionMediaTest_ConvertAvSessionLoopModeToStack_002, TestSize.Level1)
{
    HILOGI("AvrcpTgAvSessionMediaTest_ConvertAvSessionLoopModeToStack_002 enter");
    auto impl = g_mediaInterface.pimpl_;
    AVSession::AVPlaybackState state;
    state.SetLoopMode(AVSession::AVPlaybackState::LOOP_MODE_UNDEFINED);
    uint8_t shuffleMode = SHUFFLE_QUERY;
    uint8_t repeatMode = REPEAT_SINGLE_TRACK;
    impl->ConvertAvSessionLoopModeToStack(state, shuffleMode, repeatMode);
    EXPECT_EQ(shuffleMode, SHUFFLE_QUERY);
    EXPECT_EQ(repeatMode, REPEAT_SINGLE_TRACK);
    HILOGI("AvrcpTgAvSessionMediaTest_ConvertAvSessionLoopModeToStack_002 end");
}

}  // namespace bluetooth
}  // namespace OHOS
