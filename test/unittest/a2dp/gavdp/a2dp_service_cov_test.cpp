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

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "a2dp_def.h"
#include "a2dp_service.h"
#include "a2dp_service_codec.h"
#include "a2dp_service_connection.h"
#include "a2dp_service_device.h"
#include "a2dp_service_mock.h"
#include "a2dp_service_state_machine.h"
#include "a2dp_src/a2dp_src_service.h"
#include "adapter_config.h"
#include "avrcp_tg/refuse_play_helper.h"
#include "adapter_device_config.h"
#include "adapter_manager.h"
#include "bluetooth_audio_framework_adapter.h"
#include "../../../../services/bluetooth/service/src/bluetooth_audio_manager/bluetooth_audio_manager.h"
#include "bluetooth_device.h"
#include "bluetooth_errorcode.h"
#include "bluetooth_host.h"
#include "bluetooth_hw_interface.h"
#include "bluetooth_log.h"
#include "btcommon/timer_manager.h"
#include "class_creator.h"
#include "classic_adapter.h"
#include "connect_strategy_manager.h"
#include "hfp_ag_system_interface.h"
#include "hw_a2dp_vendor_codec_common.h"
#include "profile_service_manager.h"
#include "remote_device_properties.h"
#include "thread_util.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace bluetooth {
using namespace std;
using namespace Bluetooth;
using namespace OHOS::bluetoothMock;
namespace {
constexpr const char *K_DEVICE_ADDRESS_A = "11:22:33:44:55:66";
constexpr const char *K_DEVICE_ADDRESS_B = "11:22:33:44:55:67";
constexpr const char *K_DEVICE_ADDRESS_C = "11:22:33:44:55:68";
constexpr const char *K_DEVICE_ADDRESS_D = "11:22:33:44:55:69";
constexpr const char *K_DEVICE_ADDRESS_E = "11:22:33:44:55:6A";
constexpr auto K_ENABLE_BT_WAIT = std::chrono::seconds(2);
constexpr int32_t K_OFFLOAD_PATH_MOCK_VALUE = 0;
constexpr int32_t K_LATENCY_CALLS_FRONT_APP_GAME = 1;
constexpr int32_t K_LATENCY_CALLS_STREAM_CHANGE = 2;
constexpr int32_t K_LATENCY_CALLS_CODEC_GAME = 3;
constexpr int32_t K_LATENCY_CALLS_CODEC_MUSIC = 4;
constexpr std::size_t K_CONNECTING_AND_CONNECTED_DEVICES = 2;
constexpr int32_t K_FIRST_SESSION_ID = 1;
constexpr int32_t K_SECOND_SESSION_ID = 2;
constexpr int32_t K_AUDIO_STREAM_TYPE = 1;
constexpr int32_t K_AUDIO_SAMPLE_RATE = static_cast<int32_t>(BTAV_A2DP_CODEC_SAMPLE_RATE_48000);
constexpr int32_t K_SPATIAL_AUDIO_OFF = 0;
constexpr int32_t K_UNKNOWN_APP_SCENE = -1;
constexpr int32_t K_UNKNOWN_MESSAGE = -1;
constexpr int32_t K_AUTO_PLAY_DURATION = 1;
constexpr uint8_t K_HARDWARE_ENCODING_PATH = 2;
constexpr uint8_t K_SOFTWARE_ENCODING_PATH = 1;
constexpr int32_t K_NO_ACTION = 0;
constexpr int32_t K_AUTO_CONN_SWITCH_ON = 1;
constexpr btav_connection_state_t K_UNKNOWN_CONNECTION_STATE = static_cast<btav_connection_state_t>(
    BTAV_CONNECTION_STATE_DISCONNECTING + 1);

BluetoothHost *g_bluetoothHost = nullptr;
btav_source_callbacks_t *g_covCallbacks = nullptr;
bt_interface_t *g_covBtInterface = nullptr;
bt_interface_t *g_savedBtInterface = nullptr;
bool g_covServiceEnabled = false;
bool g_incomingConnection = false;
int g_offloadStreamStartCount = 0;
int g_offloadStreamStopCount = 0;
int g_offloadEncodingPathCount = 0;
int g_changeCodecAppType = K_UNKNOWN_APP_SCENE;
int32_t g_changeCodecSampleRate = 0;
uint8_t g_changeCodecFastFlag = 0;
int g_cleanupCount = 0;
int g_setActiveDeviceCount = 0;
int g_setHdapActiveCount = 0;
int g_disconnectCount = 0;
int g_lowLatencyStatusCount = 0;
bool g_lastLowLatencyStatus = false;
int g_setActiveModeCount = 0;

class CovA2dpObserver : public IA2dpObserver {
public:
    void OnConnectionStateChanged(const RawAddress &remoteAddr, int state, int cause) override
    {
        connectionStates.emplace_back(remoteAddr, state);
        lastCause = cause;
    }

    void OnMediaStackChanged(const RawAddress &remoteAddr, int action) override
    {
        mediaStackActions.emplace_back(remoteAddr, action);
    }

    void OnVirtualDeviceChanged(int32_t action, std::string address) override
    {
        virtualDeviceChanges.emplace_back(action, address);
    }

    void OnCaptureConnectionStateChanged(const RawAddress &remoteAddr, int state,
        const A2dpSrcCodecInfo &info) override
    {
        (void)info;
        captureStates.emplace_back(remoteAddr, state);
    }

    void Reset()
    {
        connectionStates.clear();
        mediaStackActions.clear();
        virtualDeviceChanges.clear();
        captureStates.clear();
        lastCause = K_UNKNOWN_APP_SCENE;
    }

    std::vector<std::pair<RawAddress, int>> connectionStates {};
    std::vector<std::pair<RawAddress, int>> mediaStackActions {};
    std::vector<std::pair<int32_t, std::string>> virtualDeviceChanges {};
    std::vector<std::pair<RawAddress, int>> captureStates {};
    int lastCause = K_UNKNOWN_APP_SCENE;
};

void *A2dpSrcServiceCreateForCov()
{
    return new A2dpSrcService();
}

void *ClassicAdapterCreateForCov()
{
    return new ClassicAdapter();
}

bool IsIncomingConnectionCovMock(const STACK::RawAddress &addr)
{
    (void)addr;
    return g_incomingConnection;
}

bt_status_t SetActiveDeviceCovMock(const STACK::RawAddress &bdAddr)
{
    (void)bdAddr;
    g_setActiveDeviceCount++;
    return BT_STATUS_SUCCESS;
}

void CleanupCovMock(void)
{
    g_cleanupCount++;
}

void SetHdapActiveCovMock(const ::RawAddress &addr)
{
    (void)addr;
    g_setHdapActiveCount++;
}

bt_status_t DisconnectCovMock(const STACK::RawAddress &bdAddr)
{
    (void)bdAddr;
    g_disconnectCount++;
    return BT_STATUS_SUCCESS;
}

void SendLowLatencyStatusCovMock(bool isEnabled)
{
    g_lowLatencyStatusCount++;
    g_lastLowLatencyStatus = isEnabled;
}

void HwSetActiveModeCovMock(const ::RawAddress &addr)
{
    (void)addr;
    g_setActiveModeCount++;
}

int OffloadEncodingPathCovMock(const ::RawAddress &addr,
    const std::vector<HwBtA2dpSteamSessionInfo> &sessionsInfo, bool needStart)
{
    (void)addr;
    (void)sessionsInfo;
    (void)needStart;
    g_offloadEncodingPathCount++;
    return g_offloadPathValue;
}

void ChangeCodecCovMock(int32_t appType, int32_t sampleRate, uint8_t fastFlag)
{
    g_changeCodecAppType = appType;
    g_changeCodecSampleRate = sampleRate;
    g_changeCodecFastFlag = fastFlag;
}

int OffloadSetSinkStreamStartCovMock(const STACK::RawAddress &addr)
{
    (void)addr;
    g_offloadStreamStartCount++;
    return 0;
}

int OffloadSetSinkStreamStopCovMock(const STACK::RawAddress &addr)
{
    (void)addr;
    g_offloadStreamStopCount++;
    return 0;
}

bt_status_t InitCovA2dpCallbacks(btav_source_callbacks_t *callbacks, int maxConnectedAudioDevices,
    const std::vector<btav_a2dp_codec_config_t> &codecPriorities,
    const std::vector<btav_a2dp_codec_config_t> &offloadingPreference)
{
    (void)maxConnectedAudioDevices;
    (void)codecPriorities;
    (void)offloadingPreference;
    g_covCallbacks = callbacks;
    return BT_STATUS_SUCCESS;
}

const void *GetCovProfileInterface(const char *profileId)
{
    if (profileId == nullptr) {
        return nullptr;
    }
    if (strcmp(profileId, BT_PROFILE_ADVANCED_AUDIO_ID) == 0) {
        static btav_source_interface_t sourceInterface = {};
        sourceInterface.size = sizeof(sourceInterface);
        setBtAVSourceInterfaceInit(&sourceInterface);
        sourceInterface.init = InitCovA2dpCallbacks;
        sourceInterface.cleanup = CleanupCovMock;
        sourceInterface.set_active_device = SetActiveDeviceCovMock;
        sourceInterface.disconnect = DisconnectCovMock;
        return &sourceInterface;
    }
    if (strcmp(profileId, BT_VENDOR_INTERFACE_ID) == 0) {
        return &g_btHwIfTest;
    }
    return nullptr;
}

std::shared_ptr<A2dpDeviceInfo> AddCovDevice(
    A2dpService *service, const RawAddress &device, int connectState, bool playingState)
{
    std::shared_ptr<A2dpDeviceInfo> deviceInfo = std::make_shared<A2dpDeviceInfo>(device);
    deviceInfo->SetConnectState(connectState);
    deviceInfo->SetPlayingState(playingState);
    service->AddDeviceToList(device.GetAddress().c_str(), deviceInfo);
    return deviceInfo;
}

void ResetSceneFields(A2dpService *service)
{
    service->anyRenderRunning_ = false;
    service->gameRunning_ = false;
    service->musicRunning_ = false;
    service->codecChangeScene_ = CodecChangeAppScene::APP_TYPE_OTHER;
    service->lastIwareAppType_ = K_UNKNOWN_APP_SCENE;
    service->isLastOnLowLatency_ = false;
}

std::vector<A2dpSrcStreamInfo> BuildStreams(int32_t sessionId)
{
    A2dpSrcStreamInfo stream = { sessionId, K_AUDIO_STREAM_TYPE, K_AUDIO_SAMPLE_RATE, K_SPATIAL_AUDIO_OFF };
    return std::vector<A2dpSrcStreamInfo> { stream };
}

void AddStreamSession(A2dpService *service, int32_t sessionId, bool isPlaying)
{
    HwBtA2dpSteamSessionInfo session = {};
    session.sessionId = sessionId;
    session.streamType = K_AUDIO_STREAM_TYPE;
    session.sampleRate = K_AUDIO_SAMPLE_RATE;
    session.isSpatialAudio = K_SPATIAL_AUDIO_OFF;
    session.isPlaying = isPlaying ? 1 : 0;
    service->a2dpStreamSessions_.push_back(session);
}

void EnableCovA2dpService(A2dpService *service)
{
    bt_interface_t *btInterface = static_cast<bt_interface_t *>(malloc(sizeof(bt_interface_t)));
    if (btInterface == nullptr) {
        return;
    }
    btInterface->get_profile_interface = GetCovProfileInterface;
    g_savedBtInterface = AdapterManager::GetInstance()->getBluetoothInterface();
    g_covBtInterface = btInterface;
    AdapterManager::GetInstance()->setBluetoothInterface(btInterface);
    service->EnableService();
    g_covServiceEnabled = true;
}

void ReleaseCovService(A2dpService *service)
{
    if (service != nullptr && g_covServiceEnabled) {
        service->DisableService();
        g_covServiceEnabled = false;
    }
    if (g_covBtInterface != nullptr) {
        AdapterManager::GetInstance()->setBluetoothInterface(g_savedBtInterface);
        free(g_covBtInterface);
        g_covBtInterface = nullptr;
        g_savedBtInterface = nullptr;
    }
}

void ResetCovDeviceProperties(const std::vector<std::string> &addresses)
{
    std::shared_ptr<ClassicAdapter> classicAdapter = AdapterManager::GetInstance()->GetClassicAdapter();
    for (const std::string &address : addresses) {
        RawAddress device = RawAddress(address);
        std::shared_ptr<BluetoothDevice> remoteDevice =
            RemoteDeviceProperties::GetInstance()->FindRemoteDevice(device);
        if (remoteDevice == nullptr) {
            continue;
        }
        remoteDevice->SetPairedStatus(PAIR_PAIRED);
        ConnectStrategyManager::GetInstance()->SaveConnectStrategy(device, PROPERTY_A2DP_CONNECTION_POLICY,
            static_cast<int>(BTStrategyType::CONNECTION_ALLOWED));
        remoteDevice->SetPairedStatus(PAIR_NONE);
        remoteDevice->SetCloudDevice(false);
        remoteDevice->SetAutoConnSwitch(K_NO_ACTION);
        remoteDevice->SetDeviceUuids({});
        if (classicAdapter != nullptr) {
            classicAdapter->SetCloudBondState(device, CLOUD_BOND_NONE);
        }
        OHOS::bluetooth::BluetoothAudioManager::GetInstance().RemoveDisconnectDevice(address);
    }
}

void CreateCovClassicAdapter()
{
    if (AdapterManager::GetInstance()->GetClassicAdapter() != nullptr) {
        return;
    }
    AdapterManager::GetInstance()->CreateAdapters();
}

void RenderSceneFrontAppSwitch(A2dpService *service)
{
    ResetSceneFields(service);
    service->anyRenderRunning_ = true;
    service->lastIwareAppType_ = DDM_IWARE_MUSIC;
    g_currentSceneType = DDM_IWARE_GAME;
    SetOffloadRunning(false);
    // front app turns into game while the streams stay unchanged: low latency is enabled and the
    // codec is switched with the game scene, while the stream scene itself stays unchanged
    service->OnRenderSceneChange(true, false, false);
    EXPECT_EQ(service->codecChangeScene_, CodecChangeAppScene::APP_TYPE_OTHER);
    EXPECT_TRUE(service->isLastOnLowLatency_);
    EXPECT_EQ(g_changeCodecAppType, static_cast<int>(CodecChangeAppScene::APP_TYPE_GAME));
    EXPECT_EQ(g_changeCodecSampleRate, static_cast<int32_t>(BTAV_A2DP_CODEC_SAMPLE_RATE_48000));
    EXPECT_EQ(g_changeCodecFastFlag, 1);
    EXPECT_EQ(g_lowLatencyStatusCount, K_LATENCY_CALLS_FRONT_APP_GAME);
    EXPECT_TRUE(g_lastLowLatencyStatus);
    // the same render state again does not change the scene and does not switch the codec again
    g_changeCodecAppType = K_UNKNOWN_APP_SCENE;
    service->OnRenderSceneChange(true, false, false);
    EXPECT_EQ(service->codecChangeScene_, CodecChangeAppScene::APP_TYPE_OTHER);
    EXPECT_EQ(g_changeCodecAppType, K_UNKNOWN_APP_SCENE);
    EXPECT_EQ(g_lowLatencyStatusCount, K_LATENCY_CALLS_FRONT_APP_GAME);
    // front app changes to video without a stream change: the scene is not changed and no codec switch happens
    g_changeCodecAppType = K_UNKNOWN_APP_SCENE;
    service->isLastOnLowLatency_ = false;
    g_currentSceneType = DDM_IWARE_VIDEO;
    service->OnRenderSceneChange(true, false, false);
    EXPECT_EQ(service->lastIwareAppType_, DDM_IWARE_VIDEO);
    EXPECT_EQ(service->codecChangeScene_, CodecChangeAppScene::APP_TYPE_OTHER);
    EXPECT_EQ(g_changeCodecAppType, K_UNKNOWN_APP_SCENE);
    EXPECT_FALSE(service->isLastOnLowLatency_);
    EXPECT_EQ(g_lowLatencyStatusCount, K_LATENCY_CALLS_FRONT_APP_GAME);
}

void RenderSceneStreamChange(A2dpService *service)
{
    // a new game stream switches the codec scene to game
    g_changeCodecAppType = K_UNKNOWN_APP_SCENE;
    service->anyRenderRunning_ = false;
    service->gameRunning_ = false;
    service->musicRunning_ = false;
    service->lastIwareAppType_ = DDM_IWARE_VIDEO;
    service->codecChangeScene_ = CodecChangeAppScene::APP_TYPE_OTHER;
    service->isLastOnLowLatency_ = false;
    g_currentSceneType = DDM_IWARE_GAME;
    service->OnRenderSceneChange(true, true, false);
    EXPECT_EQ(service->codecChangeScene_, CodecChangeAppScene::APP_TYPE_GAME);
    EXPECT_TRUE(service->isLastOnLowLatency_);
    EXPECT_EQ(g_changeCodecAppType, static_cast<int>(CodecChangeAppScene::APP_TYPE_GAME));
    EXPECT_EQ(g_changeCodecSampleRate, static_cast<int32_t>(BTAV_A2DP_CODEC_SAMPLE_RATE_48000));
    EXPECT_EQ(g_changeCodecFastFlag, 1);
    EXPECT_EQ(service->lastIwareAppType_, DDM_IWARE_GAME);
    EXPECT_EQ(g_lowLatencyStatusCount, K_LATENCY_CALLS_STREAM_CHANGE);
    EXPECT_TRUE(g_lastLowLatencyStatus);
    // no render stream running: the scene stays unchanged and the codec is not switched
    g_changeCodecAppType = K_UNKNOWN_APP_SCENE;
    service->anyRenderRunning_ = true;
    service->gameRunning_ = false;
    service->musicRunning_ = false;
    service->lastIwareAppType_ = DDM_IWARE_MUSIC;
    service->codecChangeScene_ = CodecChangeAppScene::APP_TYPE_OTHER;
    service->isLastOnLowLatency_ = false;
    service->OnRenderSceneChange(false, false, false);
    EXPECT_EQ(service->codecChangeScene_, CodecChangeAppScene::APP_TYPE_OTHER);
    EXPECT_EQ(g_changeCodecAppType, K_UNKNOWN_APP_SCENE);
    EXPECT_EQ(service->lastIwareAppType_, DDM_IWARE_GAME);
    EXPECT_EQ(g_lowLatencyStatusCount, K_LATENCY_CALLS_STREAM_CHANGE);
}

void RenderSceneNotPlaying(A2dpService *service, const RawAddress &device)
{
    // the active device is not playing: the scene changes but the codec is switched later on play
    auto deviceInfo = service->GetDeviceFromList(device);
    ASSERT_NE(deviceInfo, nullptr);
    deviceInfo->SetPlayingState(false);
    g_changeCodecAppType = K_UNKNOWN_APP_SCENE;
    service->anyRenderRunning_ = true;
    service->gameRunning_ = false;
    service->musicRunning_ = false;
    service->lastIwareAppType_ = DDM_IWARE_MUSIC;
    service->codecChangeScene_ = CodecChangeAppScene::APP_TYPE_OTHER;
    service->isLastOnLowLatency_ = false;
    g_currentSceneType = DDM_IWARE_GAME;
    service->OnRenderSceneChange(true, false, false);
    EXPECT_EQ(service->lastIwareAppType_, DDM_IWARE_GAME);
    EXPECT_EQ(g_changeCodecAppType, K_UNKNOWN_APP_SCENE);
    EXPECT_FALSE(service->isLastOnLowLatency_);
    EXPECT_EQ(g_lowLatencyStatusCount, K_LATENCY_CALLS_STREAM_CHANGE);
}

void RenderSceneCodecSwitch(A2dpService *service, const RawAddress &device)
{
    // direct codec scene switch: game turns on low latency once and keeps it on
    auto deviceInfo = service->GetDeviceFromList(device);
    ASSERT_NE(deviceInfo, nullptr);
    deviceInfo->SetPlayingState(true);
    g_changeCodecAppType = K_UNKNOWN_APP_SCENE;
    service->codecChangeScene_ = CodecChangeAppScene::APP_TYPE_GAME;
    service->isLastOnLowLatency_ = false;
    g_currentSceneType = DDM_IWARE_GAME;
    service->ChangeCodecWithSceneSwitch();
    EXPECT_TRUE(service->isLastOnLowLatency_);
    EXPECT_EQ(g_changeCodecAppType, static_cast<int>(CodecChangeAppScene::APP_TYPE_GAME));
    EXPECT_EQ(g_changeCodecFastFlag, 1);
    EXPECT_EQ(g_lowLatencyStatusCount, K_LATENCY_CALLS_CODEC_GAME);
    EXPECT_TRUE(g_lastLowLatencyStatus);
    g_changeCodecAppType = K_UNKNOWN_APP_SCENE;
    service->ChangeCodecWithSceneSwitch();
    EXPECT_TRUE(service->isLastOnLowLatency_);
    EXPECT_EQ(g_changeCodecAppType, static_cast<int>(CodecChangeAppScene::APP_TYPE_GAME));
    EXPECT_EQ(g_lowLatencyStatusCount, K_LATENCY_CALLS_CODEC_GAME);
    // music leaves low latency mode
    g_changeCodecAppType = K_UNKNOWN_APP_SCENE;
    service->codecChangeScene_ = CodecChangeAppScene::APP_TYPE_MUSIC;
    g_currentSceneType = DDM_IWARE_MUSIC;
    service->ChangeCodecWithSceneSwitch();
    EXPECT_FALSE(service->isLastOnLowLatency_);
    EXPECT_EQ(g_changeCodecAppType, static_cast<int>(CodecChangeAppScene::APP_TYPE_MUSIC));
    EXPECT_EQ(g_changeCodecSampleRate, static_cast<int32_t>(BTAV_A2DP_CODEC_SAMPLE_RATE_96000));
    EXPECT_EQ(g_changeCodecFastFlag, 0);
    EXPECT_EQ(g_lowLatencyStatusCount, K_LATENCY_CALLS_CODEC_MUSIC);
    EXPECT_FALSE(g_lastLowLatencyStatus);
    // music keeps the low latency off state
    g_changeCodecAppType = K_UNKNOWN_APP_SCENE;
    service->ChangeCodecWithSceneSwitch();
    EXPECT_FALSE(service->isLastOnLowLatency_);
    EXPECT_EQ(g_changeCodecAppType, static_cast<int>(CodecChangeAppScene::APP_TYPE_MUSIC));
    EXPECT_EQ(g_changeCodecFastFlag, 0);
    EXPECT_EQ(g_lowLatencyStatusCount, K_LATENCY_CALLS_CODEC_MUSIC);
}

void RenderSceneCodecGuard(A2dpService *service)
{
    // other scene is ignored when the top app is not game or video
    g_changeCodecAppType = K_UNKNOWN_APP_SCENE;
    service->codecChangeScene_ = CodecChangeAppScene::APP_TYPE_OTHER;
    service->ChangeCodecWithSceneSwitch();
    EXPECT_EQ(service->codecChangeScene_, CodecChangeAppScene::APP_TYPE_OTHER);
    EXPECT_EQ(g_changeCodecAppType, K_UNKNOWN_APP_SCENE);
    // offload running keeps the current codec
    g_changeCodecAppType = K_UNKNOWN_APP_SCENE;
    SetOffloadRunning(true);
    service->codecChangeScene_ = CodecChangeAppScene::APP_TYPE_MUSIC;
    service->ChangeCodecWithSceneSwitch();
    EXPECT_EQ(service->codecChangeScene_, CodecChangeAppScene::APP_TYPE_MUSIC);
    EXPECT_EQ(g_changeCodecAppType, K_UNKNOWN_APP_SCENE);
    SetOffloadRunning(false);
}

void MiscStateDeviceQueries(A2dpService *service, const RawAddress &deviceA, const RawAddress &deviceB,
    const RawAddress &deviceC, const RawAddress &deviceE)
{
    // state filtering is done before the null device entry is added
    std::vector<int> states = { static_cast<int>(BTConnectState::CONNECTED) };
    EXPECT_EQ(service->GetDevicesByStates(states).size(), 1);
    service->AddDeviceToList(deviceB.GetAddress(), nullptr);
    // a different device, a null entry and the matching device are all traversed
    EXPECT_EQ(service->GetRemoteDeviceConnectStatus(deviceA), static_cast<int>(BTConnectState::CONNECTED));
    EXPECT_EQ(service->GetRemoteDeviceConnectStatus(deviceB), static_cast<int>(BTConnectState::DISCONNECTED));
    EXPECT_EQ(service->GetRemoteDeviceConnectStatus(deviceC), static_cast<int>(BTConnectState::DISCONNECTED));
    EXPECT_EQ(service->GetRemoteDeviceConnectStatus(deviceE), static_cast<int>(BTConnectState::DISCONNECTED));
    EXPECT_EQ(service->GetConnectingOrConnectionDevices().size(), K_CONNECTING_AND_CONNECTED_DEVICES);
    // bond state filtering
    service->NotifyBondStateChanged(BT_STATUS_SUCCESS, deviceA, BT_BOND_STATE_BONDED);
    service->NotifyBondStateChanged(BT_STATUS_SUCCESS, deviceA, BT_BOND_STATE_NONE);
    service->NotifyBondStateChanged(BT_STATUS_SUCCESS, deviceE, BT_BOND_STATE_NONE);
}

void MiscStatePlayingCallback(A2dpService *service)
{
    // playing state callback and low latency reset
    int callbackState = K_UNKNOWN_APP_SCENE;
    service->a2dpStatecallback_ = [&callbackState](int state) { callbackState = state; };
    service->isLastOnLowLatency_ = true;
    service->HandleA2dpPlayingStateChange(BTAV_AUDIO_STATE_STARTED);
    EXPECT_EQ(callbackState, BTAV_AUDIO_STATE_STARTED);
    EXPECT_TRUE(service->isLastOnLowLatency_);
    service->HandleA2dpPlayingStateChange(BTAV_AUDIO_STATE_STOPPED);
    EXPECT_FALSE(service->isLastOnLowLatency_);
    EXPECT_EQ(g_lowLatencyStatusCount, K_LATENCY_CALLS_FRONT_APP_GAME);
    EXPECT_FALSE(g_lastLowLatencyStatus);
    service->a2dpStatecallback_ = nullptr;
}

void MiscStateCodecQueries(A2dpService *service, const RawAddress &deviceA, const RawAddress &deviceE,
    const std::shared_ptr<A2dpDeviceInfo> &infoA)
{
    // codec queries for a device in the list
    A2dpSrcCodecStatus codecStatus;
    codecStatus.codecInfo.codecType = A2DP_CODEC_TYPE_LDAC_USER;
    infoA->SetCodecStatus(codecStatus);
    A2dpSrcOffloadCodecStatus offloadStatus;
    offloadStatus.codecInfo.codecType = A2DP_CODEC_TYPE_AAC_USER;
    infoA->SetOffloadCodecStatus(offloadStatus);
    EXPECT_EQ(service->GetCodecStatus(deviceA).codecInfo.codecType, A2DP_CODEC_TYPE_LDAC_USER);
    A2dpSrcCodecInfo codecInfo;
    EXPECT_EQ(service->GetCodecPreference(deviceA, codecInfo), BT_NO_ERROR);
    EXPECT_EQ(codecInfo.codecType, A2DP_CODEC_TYPE_LDAC_USER);
    EXPECT_EQ(service->GetCodecPreference(deviceE, codecInfo), BT_ERR_INVALID_PARAM);
    EXPECT_EQ(service->GetA2dpOffloadCodecStatus(deviceA).codecInfo.codecType, A2DP_CODEC_TYPE_AAC_USER);
    // playing state query for a playing device
    infoA->SetPlayingState(true);
    EXPECT_TRUE(service->IsA2dpPlaying(deviceA));
    EXPECT_FALSE(service->IsA2dpPlaying(deviceE));
    infoA->SetPlayingState(false);
}

void MiscStateActiveMode(A2dpService *service, const RawAddress &deviceA, const RawAddress &deviceE,
    const std::shared_ptr<A2dpDeviceInfo> &infoA)
{
    // active mode without a device information object and with a playing device
    g_setActiveModeCount = 0;
    service->UpdateActiveDevice(deviceE);
    service->HwSetActiveMode();
    EXPECT_EQ(g_setActiveModeCount, 0);
    service->UpdateActiveDevice(deviceA);
    infoA->SetPlayingState(true);
    service->HwSetActiveMode();
    EXPECT_EQ(g_setActiveModeCount, 0);
    infoA->SetPlayingState(false);
    service->HwSetActiveMode();
    EXPECT_EQ(g_setActiveModeCount, 1);
    // clearing the active device with empty and null addresses
    EXPECT_EQ(service->SetActiveSinkDevice(RawAddress(service->EMPTY_ADDRESS)), RET_NO_ERROR);
    EXPECT_EQ(service->GetActiveSinkDevice().GetAddress(), service->EMPTY_ADDRESS);
    EXPECT_EQ(service->SetActiveSinkDevice(RawAddress(service->NULL_ADDRESS)), RET_NO_ERROR);
    EXPECT_EQ(service->GetActiveSinkDevice().GetAddress(), service->NULL_ADDRESS);
    // mute cleanup without a running restore timer does not create a new timer
    service->SetCurrentDeviceMute();
    EXPECT_EQ(service->timerForRestoreVolumeIfPaused_, nullptr);
}

void AsyncConnectAudioCallbacks(A2dpService *service, const RawAddress &deviceA, const RawAddress &deviceB)
{
    // connecting for an unknown device adds it to the list
    g_covCallbacks->connection_state_cb(ServiceUtil::AddrToStack(deviceA), BTAV_CONNECTION_STATE_CONNECTING);
    EXPECT_NE(service->GetDeviceFromList(deviceA), nullptr);
    // connected for the known device updates the state
    g_covCallbacks->connection_state_cb(ServiceUtil::AddrToStack(deviceA), BTAV_CONNECTION_STATE_CONNECTED);
    EXPECT_EQ(service->GetDeviceState(deviceA), static_cast<int>(BTConnectState::CONNECTED));
    // audio state callback updates the playing state and the wireless charging flag
    service->UpdateActiveDevice(deviceA);
    auto infoA = service->GetDeviceFromList(deviceA);
    ASSERT_NE(infoA, nullptr);
    service->SetWirelessChargingFlag(true);
    g_covCallbacks->audio_state_cb(ServiceUtil::AddrToStack(deviceA), BTAV_AUDIO_STATE_STARTED);
    EXPECT_TRUE(infoA->GetPlayingState());
    EXPECT_FALSE(service->IsInWirelessCharging());
    g_covCallbacks->audio_state_cb(ServiceUtil::AddrToStack(deviceA), BTAV_AUDIO_STATE_STOPPED);
    EXPECT_FALSE(infoA->GetPlayingState());
    g_covCallbacks->audio_state_cb(ServiceUtil::AddrToStack(deviceA), BTAV_AUDIO_STATE_LATENCY_CHANGED);
    // disconnecting a non active device does not remove the active device
    g_covCallbacks->connection_state_cb(ServiceUtil::AddrToStack(deviceB), BTAV_CONNECTION_STATE_CONNECTING);
    auto infoB = service->GetDeviceFromList(deviceB);
    ASSERT_NE(infoB, nullptr);
    // audio state of a non active device keeps the charging flag and reports its own playing state
    service->SetWirelessChargingFlag(false);
    g_covCallbacks->audio_state_cb(ServiceUtil::AddrToStack(deviceB), BTAV_AUDIO_STATE_STARTED);
    EXPECT_TRUE(infoB->GetPlayingState());
    EXPECT_FALSE(service->IsInWirelessCharging());
    g_covCallbacks->audio_state_cb(ServiceUtil::AddrToStack(deviceB), BTAV_AUDIO_STATE_STOPPED);
    EXPECT_FALSE(infoB->GetPlayingState());
}

void AsyncDisconnectCallbacks(A2dpService *service, const RawAddress &deviceA, const RawAddress &deviceB,
    const RawAddress &deviceC, const RawAddress &deviceD)
{
    g_covCallbacks->connection_state_cb(ServiceUtil::AddrToStack(deviceB), BTAV_CONNECTION_STATE_DISCONNECTED);
    EXPECT_EQ(service->GetDeviceFromList(deviceB), nullptr);
    EXPECT_EQ(service->GetActiveSinkDevice().GetAddress(), deviceA.GetAddress());
    // playing active device disconnect clears the playing state and the active device
    auto infoA = service->GetDeviceFromList(deviceA);
    ASSERT_NE(infoA, nullptr);
    infoA->SetPlayingState(true);
    g_covCallbacks->connection_state_cb(ServiceUtil::AddrToStack(deviceA), BTAV_CONNECTION_STATE_DISCONNECTED);
    EXPECT_EQ(service->GetDeviceState(deviceA), static_cast<int>(BTConnectState::DISCONNECTED));
    // disconnecting for an unknown device does not add it
    g_covCallbacks->connection_state_cb(ServiceUtil::AddrToStack(deviceC), BTAV_CONNECTION_STATE_DISCONNECTING);
    EXPECT_EQ(service->GetDeviceFromList(deviceC), nullptr);
    // defensive input: an out-of-range stack state falls back to the connected device handling
    g_covCallbacks->connection_state_cb(ServiceUtil::AddrToStack(deviceD), K_UNKNOWN_CONNECTION_STATE);
    EXPECT_NE(service->GetDeviceFromList(deviceD), nullptr);
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::DISABLED);
}
}  // namespace

class A2dpServiceCovTest : public testing::Test {
public:
    A2dpServiceCovTest() = default;
    ~A2dpServiceCovTest() override = default;

    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp(void) override;
    void TearDown(void) override;

    CovA2dpObserver observer_;
};

void A2dpServiceCovTest::SetUpTestCase(void)
{
    HILOGI("A2dpServiceCovTest::SetUpTestCase start");
    g_bluetoothHost = &BluetoothHost::GetDefaultHost();
    if (!g_bluetoothHost->IsBrEnabled()) {
        g_bluetoothHost->EnableBle();
        g_bluetoothHost->EnableBt();
        std::this_thread::sleep_for(K_ENABLE_BT_WAIT);
    }
    ProfileConfig::GetInstance()->Load();
    AdapterConfig::GetInstance()->Load();
    AdapterDeviceConfig::GetInstance()->Load();
    ClassFactory::RegisterClass("A2dpSrcService", A2dpSrcServiceCreateForCov);
    ClassFactory::RegisterClass("ClassicAdapter", ClassicAdapterCreateForCov);
    g_btHwIfTest.isIncomingConnection = IsIncomingConnectionCovMock;
    g_btHwIfTest.a2dpOffloadGetSinkStreamEncodingPath = OffloadEncodingPathCovMock;
    g_btHwIfTest.a2dpOffloadSetSinkStreamStart = OffloadSetSinkStreamStartCovMock;
    g_btHwIfTest.a2dpOffloadSetSinkStreamStop = OffloadSetSinkStreamStopCovMock;
    g_btHwIfTest.changeCodec = ChangeCodecCovMock;
    g_btHwIfTest.setHdapActive = SetHdapActiveCovMock;
    g_btHwIfTest.sendLowLatencyStatus = SendLowLatencyStatusCovMock;
    g_btHwIfTest.hwSetActiveMode = HwSetActiveModeCovMock;
    HILOGI("A2dpServiceCovTest::SetUpTestCase end");
}

void A2dpServiceCovTest::TearDownTestCase(void)
{
    HILOGI("A2dpServiceCovTest::TearDownTestCase start");
    // The FFRT timer manager cannot be restarted once it is shut down, so the shutdown is done
    // only after the whole test suite. Pending FFRT tasks make the runner exit with SIGSEGV.
    utility::CloseAllTimer();
    g_bluetoothHost = nullptr;
    HILOGI("A2dpServiceCovTest::TearDownTestCase end");
}

void A2dpServiceCovTest::SetUp(void)
{
    HILOGI("A2dpServiceCovTest::SetUp start");
    ProfileServiceManager::GetInstance()->SetProfileService(BTTransport::ADAPTER_BREDR, "A2dpSrcService");
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::DISABLED);
    g_isOffloadRunning = true;
    g_offloadPathValue = K_OFFLOAD_PATH_MOCK_VALUE;
    g_currentSceneType = K_UNKNOWN_APP_SCENE;
    g_offloadStreamStartCount = 0;
    g_offloadStreamStopCount = 0;
    g_offloadEncodingPathCount = 0;
    g_changeCodecAppType = K_UNKNOWN_APP_SCENE;
    g_changeCodecSampleRate = 0;
    g_changeCodecFastFlag = 0;
    g_cleanupCount = 0;
    g_setActiveDeviceCount = 0;
    g_setHdapActiveCount = 0;
    g_disconnectCount = 0;
    g_lowLatencyStatusCount = 0;
    g_lastLowLatencyStatus = false;
    g_setActiveModeCount = 0;
    g_incomingConnection = false;
    g_covCallbacks = nullptr;
    g_covBtInterface = nullptr;
    g_savedBtInterface = nullptr;
    g_covServiceEnabled = false;
    observer_.Reset();
    HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_IDLE);
    BluetoothHwInterface::GetInstance()->InitBtHwInterface(&g_btHwIfTest);
    A2dpService *service = GetServiceInstance(A2DP_ROLE_SOURCE);
    if (service != nullptr) {
        service->RegisterObserver(&observer_);
    }
    HILOGI("A2dpServiceCovTest::SetUp end");
}

void A2dpServiceCovTest::TearDown(void)
{
    HILOGI("A2dpServiceCovTest::TearDown start");
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::DISABLED);
    HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_IDLE);
    A2dpService *service = GetServiceInstance(A2DP_ROLE_SOURCE);
    if (service != nullptr) {
        if (service->offloadDelayStopTimer_ != nullptr) {
            service->offloadDelayStopTimer_->Stop();
            service->offloadDelayStopTimer_ = nullptr;
        }
        if (service->timerForRestoreVolumeIfPaused_ != nullptr) {
            service->timerForRestoreVolumeIfPaused_->Stop();
            service->timerForRestoreVolumeIfPaused_ = nullptr;
        }
    }
    ReleaseCovService(service);
    if (service != nullptr) {
        service->DeregisterObserver(&observer_);
        delete service;
    }
    ResetCovDeviceProperties({ K_DEVICE_ADDRESS_A, K_DEVICE_ADDRESS_B, K_DEVICE_ADDRESS_C, K_DEVICE_ADDRESS_D,
        K_DEVICE_ADDRESS_E });
    SaveAutoPlayValue(K_DEVICE_ADDRESS_E, AUTO_PLAY_ALLLOW);
    g_isOffloadRunning = true;
    g_offloadPathValue = K_OFFLOAD_PATH_MOCK_VALUE;
    g_currentSceneType = K_UNKNOWN_APP_SCENE;
    g_covCallbacks = nullptr;
    g_covBtInterface = nullptr;
    g_savedBtInterface = nullptr;
    g_covServiceEnabled = false;
    HILOGI("A2dpServiceCovTest::TearDown end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_FetchCurrentRenderScene_001
 * @tc.name: FetchCurrentRenderScene
 * @tc.desc: game and music stream switches return the expected codec scene.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_FetchCurrentRenderScene_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_FetchCurrentRenderScene_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    ResetSceneFields(a2dpService);

    // game stream appears
    EXPECT_EQ(a2dpService->FetchCurrentRenderScene(true, true, true, false),
        CodecChangeAppScene::APP_TYPE_GAME);
    // music stream appears with no other render stream
    EXPECT_EQ(a2dpService->FetchCurrentRenderScene(true, true, false, true),
        CodecChangeAppScene::APP_TYPE_MUSIC);
    // no render stream running
    a2dpService->anyRenderRunning_ = true;
    a2dpService->gameRunning_ = true;
    a2dpService->musicRunning_ = true;
    EXPECT_EQ(a2dpService->FetchCurrentRenderScene(true, false, false, false),
        CodecChangeAppScene::APP_TYPE_OTHER);
    // only generic render stream running
    EXPECT_EQ(a2dpService->FetchCurrentRenderScene(true, true, false, false),
        CodecChangeAppScene::APP_TYPE_OTHER);
    // render stream without game and music keeps the last scene
    a2dpService->codecChangeScene_ = CodecChangeAppScene::APP_TYPE_MUSIC;
    EXPECT_EQ(a2dpService->FetchCurrentRenderScene(true, true, false, true),
        CodecChangeAppScene::APP_TYPE_MUSIC);
    a2dpService->codecChangeScene_ = CodecChangeAppScene::APP_TYPE_GAME;
    EXPECT_EQ(a2dpService->FetchCurrentRenderScene(true, true, true, false),
        CodecChangeAppScene::APP_TYPE_GAME);
    // render stream state not changed keeps the configured scene
    a2dpService->codecChangeScene_ = CodecChangeAppScene::APP_TYPE_OTHER;
    EXPECT_EQ(a2dpService->FetchCurrentRenderScene(false, true, false, false),
        CodecChangeAppScene::APP_TYPE_OTHER);
    ResetSceneFields(a2dpService);
    HILOGI("A2dpServiceCovTest_UnitTest_FetchCurrentRenderScene_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_OnRenderSceneChange_001
 * @tc.name: OnRenderSceneChange
 * @tc.desc: front application and render stream changes switch the codec scene of a playing device.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_OnRenderSceneChange_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_OnRenderSceneChange_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    AddCovDevice(a2dpService, device, static_cast<int>(BTConnectState::CONNECTED), true);
    a2dpService->UpdateActiveDevice(device);
    RenderSceneFrontAppSwitch(a2dpService);
    RenderSceneStreamChange(a2dpService);
    RenderSceneNotPlaying(a2dpService, device);
    RenderSceneCodecSwitch(a2dpService, device);
    RenderSceneCodecGuard(a2dpService);
    ResetSceneFields(a2dpService);
    HILOGI("A2dpServiceCovTest_UnitTest_OnRenderSceneChange_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_A2dpOffloadSessions_001
 * @tc.name: A2dpOffloadUpdateSessionsState
 * @tc.desc: offload session state update, clear and query APIs.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_A2dpOffloadSessions_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_A2dpOffloadSessions_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    // empty request keeps the session list
    AddStreamSession(a2dpService, K_FIRST_SESSION_ID, false);
    a2dpService->A2dpOffloadUpdateSessionsState({}, true);
    EXPECT_EQ(a2dpService->a2dpStreamSessions_.size(), 1);
    // mark session playing
    a2dpService->A2dpOffloadUpdateSessionsState({ K_FIRST_SESSION_ID, K_SECOND_SESSION_ID }, true);
    EXPECT_TRUE(a2dpService->A2dpOffloadIsSessionOnPlaying());
    // unrelated session id is skipped
    AddStreamSession(a2dpService, K_SECOND_SESSION_ID, false);
    a2dpService->A2dpOffloadUpdateSessionsState({ K_FIRST_SESSION_ID }, true);
    EXPECT_EQ(a2dpService->a2dpStreamSessions_.size(), 2);
    // stop erases the matching session
    a2dpService->A2dpOffloadUpdateSessionsState({ K_FIRST_SESSION_ID }, false);
    EXPECT_EQ(a2dpService->a2dpStreamSessions_.size(), 1);
    EXPECT_FALSE(a2dpService->A2dpOffloadIsSessionOnPlaying());

    // add request updates an existing session and appends a new one
    a2dpService->a2dpStreamSessions_.clear();
    AddStreamSession(a2dpService, K_FIRST_SESSION_ID, false);
    a2dpService->A2dpOffloadAddRequestSessions(BuildStreams(K_FIRST_SESSION_ID));
    a2dpService->A2dpOffloadAddRequestSessions(BuildStreams(K_SECOND_SESSION_ID));
    EXPECT_EQ(a2dpService->a2dpStreamSessions_.size(), 2);
    // clear not active sessions keeps requested sessions and drops the others
    a2dpService->A2dpOffloadClearNotActiveSessions(BuildStreams(K_FIRST_SESSION_ID));
    EXPECT_EQ(a2dpService->a2dpStreamSessions_.size(), 1);
    EXPECT_EQ(a2dpService->a2dpStreamSessions_.begin()->sessionId, K_FIRST_SESSION_ID);
    a2dpService->a2dpStreamSessions_.clear();
    HILOGI("A2dpServiceCovTest_UnitTest_A2dpOffloadSessions_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_OffloadStartPlaying_001
 * @tc.name: OffloadStartPlaying
 * @tc.desc: offload start playing validates the device state and stops the delay timer.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_OffloadStartPlaying_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_OffloadStartPlaying_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    // an empty session list is rejected
    EXPECT_EQ(a2dpService->OffloadStartPlaying(device, std::vector<int>()), BT_ERR_INVALID_PARAM);
    // device entry without information object
    a2dpService->AddDeviceToList(device.GetAddress(), nullptr);
    EXPECT_EQ(a2dpService->OffloadStartPlaying(device, { K_FIRST_SESSION_ID }), BT_ERR_DEVICE_DISCONNECTED);
    a2dpService->a2dpDevices_.clear();
    // device not found
    EXPECT_EQ(a2dpService->OffloadStartPlaying(device, { K_FIRST_SESSION_ID }), BT_ERR_DEVICE_DISCONNECTED);
    // connected device with an existing session and delay timer
    AddCovDevice(a2dpService, device, static_cast<int>(BTConnectState::CONNECTED), false);
    AddStreamSession(a2dpService, K_FIRST_SESSION_ID, false);
    a2dpService->offloadDelayStopTimer_ = std::make_shared<utility::Timer>([]() {});
    EXPECT_EQ(a2dpService->OffloadStartPlaying(device, { K_FIRST_SESSION_ID }), BT_NO_ERROR);
    EXPECT_EQ(a2dpService->offloadDelayStopTimer_, nullptr);
    // connected device without sessions reports invalid state
    a2dpService->a2dpStreamSessions_.clear();
    EXPECT_EQ(a2dpService->OffloadStartPlaying(device, { K_FIRST_SESSION_ID }), BT_ERR_INVALID_STATE);
    EXPECT_TRUE(a2dpService->a2dpStreamSessions_.empty());
    a2dpService->a2dpStreamSessions_.clear();
    a2dpService->offloadDelayStopTimer_ = nullptr;
    HILOGI("A2dpServiceCovTest_UnitTest_OffloadStartPlaying_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_OffloadStopPlaying_001
 * @tc.name: OffloadStopPlaying
 * @tc.desc: offload stop playing handles idle and busy call states.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_OffloadStopPlaying_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_OffloadStopPlaying_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    // no playing session
    EXPECT_EQ(a2dpService->OffloadStopPlaying(device, { K_FIRST_SESSION_ID }), BT_NO_ERROR);
    // playing session without device entry
    AddStreamSession(a2dpService, K_FIRST_SESSION_ID, true);
    EXPECT_EQ(a2dpService->OffloadStopPlaying(device, { K_FIRST_SESSION_ID }), BT_ERR_DEVICE_DISCONNECTED);
    // playing session with busy call state triggers delay stop after timer removal
    AddCovDevice(a2dpService, device, static_cast<int>(BTConnectState::CONNECTED), false);
    a2dpService->offloadDelayStopTimer_ = std::make_shared<utility::Timer>([]() {});
    HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_INCOMING);
    EXPECT_EQ(a2dpService->OffloadStopPlaying(device, { K_FIRST_SESSION_ID }), BT_NO_ERROR);
    EXPECT_EQ(a2dpService->offloadDelayStopTimer_, nullptr);
    EXPECT_TRUE(a2dpService->a2dpStreamSessions_.empty());
    // idle call state starts the delay stop timer
    HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_IDLE);
    AddStreamSession(a2dpService, K_FIRST_SESSION_ID, true);
    EXPECT_EQ(a2dpService->OffloadStopPlaying(device, { K_FIRST_SESSION_ID }), BT_NO_ERROR);
    EXPECT_NE(a2dpService->offloadDelayStopTimer_, nullptr);
    a2dpService->offloadDelayStopTimer_->Stop();
    a2dpService->offloadDelayStopTimer_ = nullptr;
    a2dpService->a2dpStreamSessions_.clear();
    HILOGI("A2dpServiceCovTest_UnitTest_OffloadStopPlaying_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_A2dpOffloadSessionPathRequest_001
 * @tc.name: A2dpOffloadSessionPathRequest
 * @tc.desc: offload session path request covers adaptive switch, empty stream, reserve and busy states.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_A2dpOffloadSessionPathRequest_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_A2dpOffloadSessionPathRequest_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    // adaptive switch on bypasses the request
    BluetoothAudioFrameworkAdapter::BluetoothAdaptiveSpatialRenderingEnabledChangeListener::
        SetAdaptiveSwitchStatus(true);
    EXPECT_EQ(a2dpService->A2dpOffloadSessionPathRequest(device, BuildStreams(K_FIRST_SESSION_ID)),
        K_SOFTWARE_ENCODING_PATH);
    EXPECT_EQ(g_offloadEncodingPathCount, 0);
    BluetoothAudioFrameworkAdapter::BluetoothAdaptiveSpatialRenderingEnabledChangeListener::
        SetAdaptiveSwitchStatus(false);
    // empty stream asks the current encoding path
    EXPECT_EQ(a2dpService->A2dpOffloadSessionPathRequest(device, std::vector<A2dpSrcStreamInfo>()),
        g_offloadPathValue);
    EXPECT_EQ(g_offloadEncodingPathCount, 1);
    // device not in the device list returns the software path
    EXPECT_EQ(a2dpService->A2dpOffloadSessionPathRequest(device, BuildStreams(K_FIRST_SESSION_ID)),
        K_SOFTWARE_ENCODING_PATH);
    EXPECT_EQ(g_offloadEncodingPathCount, 1);
    // device not playing clears the stale sessions; busy call state returns encoding path
    auto deviceInfo = AddCovDevice(a2dpService, device, static_cast<int>(BTConnectState::CONNECTED), false);
    ASSERT_NE(deviceInfo, nullptr);
    AddStreamSession(a2dpService, K_SECOND_SESSION_ID, false);
    HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_INCOMING);
    EXPECT_EQ(a2dpService->A2dpOffloadSessionPathRequest(device, BuildStreams(K_FIRST_SESSION_ID)),
        g_offloadPathValue);
    EXPECT_EQ(g_offloadEncodingPathCount, 2);
    EXPECT_TRUE(a2dpService->a2dpStreamSessions_.empty());
    // a playing device keeps its reserved sessions while the call is busy
    deviceInfo->SetPlayingState(true);
    AddStreamSession(a2dpService, K_SECOND_SESSION_ID, false);
    EXPECT_EQ(a2dpService->A2dpOffloadSessionPathRequest(device, BuildStreams(K_FIRST_SESSION_ID)),
        g_offloadPathValue);
    EXPECT_EQ(g_offloadEncodingPathCount, 3);
    EXPECT_EQ(a2dpService->a2dpStreamSessions_.size(), 1);
    // idle call state requests sessions from the stack; the software result clears the sessions
    deviceInfo->SetPlayingState(false);
    HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_IDLE);
    a2dpService->a2dpStreamSessions_.clear();
    AddStreamSession(a2dpService, K_FIRST_SESSION_ID, true);
    EXPECT_EQ(a2dpService->A2dpOffloadSessionPathRequest(device, BuildStreams(K_FIRST_SESSION_ID)),
        g_offloadPathValue);
    EXPECT_EQ(g_offloadEncodingPathCount, 4);
    EXPECT_TRUE(a2dpService->a2dpStreamSessions_.empty());
    // a software result without playing sessions does not request the encoding path again
    a2dpService->A2dpOffloadHandleEncodingResult(K_SOFTWARE_ENCODING_PATH, device,
        BuildStreams(K_FIRST_SESSION_ID));
    EXPECT_EQ(g_offloadEncodingPathCount, 4);
    // hardware path updates the offload codec status
    a2dpService->A2dpOffloadHandleEncodingResult(K_HARDWARE_ENCODING_PATH, device,
        BuildStreams(K_FIRST_SESSION_ID));
    EXPECT_EQ(g_offloadEncodingPathCount, 4);
    a2dpService->offloadDelayStopTimer_ = nullptr;
    HILOGI("A2dpServiceCovTest_UnitTest_A2dpOffloadSessionPathRequest_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_A2dpOffloadHandleDelayStop_001
 * @tc.name: A2dpOffloadHandleDelayStop
 * @tc.desc: delay stop handles multiple sessions, playing sessions and stopped streams.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_A2dpOffloadHandleDelayStop_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_A2dpOffloadHandleDelayStop_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    // device not found
    a2dpService->A2dpOffloadHandleDelayStop(device);
    EXPECT_EQ(g_offloadEncodingPathCount, 0);
    auto deviceInfo = AddCovDevice(a2dpService, device, static_cast<int>(BTConnectState::CONNECTED), true);
    ASSERT_NE(deviceInfo, nullptr);
    // two sessions, the second one appends the comma separator
    AddStreamSession(a2dpService, K_FIRST_SESSION_ID, false);
    AddStreamSession(a2dpService, K_SECOND_SESSION_ID, false);
    a2dpService->A2dpOffloadHandleDelayStop(device);
    EXPECT_EQ(g_offloadEncodingPathCount, 0);
    // connected device playing with a session still playing requests the encoding path again
    a2dpService->a2dpStreamSessions_.clear();
    AddStreamSession(a2dpService, K_FIRST_SESSION_ID, true);
    a2dpService->A2dpOffloadHandleDelayStop(device);
    EXPECT_EQ(g_offloadEncodingPathCount, 1);
    // a disconnected device with a playing session still requests the encoding path
    deviceInfo->SetConnectState(static_cast<int>(BTConnectState::DISCONNECTED));
    a2dpService->A2dpOffloadHandleDelayStop(device);
    EXPECT_EQ(g_offloadEncodingPathCount, 2);
    deviceInfo->SetConnectState(static_cast<int>(BTConnectState::CONNECTED));
    // connected device in playing state without playing session posts the stop event
    a2dpService->a2dpStreamSessions_.clear();
    btav_source_interface_t sourceInterface = {};
    setBtAVSourceInterfaceInit(&sourceInterface);
    a2dpService->sBluetoothA2dpSrcInterface = &sourceInterface;
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::NOT_SWITCH_THREAD);
    utility::Message connectedMsg(A2DP_MSG_PROFILE_CONNECTED, A2DP_ROLE_SOURCE, &device);
    deviceInfo->GetStateMachine()->ProcessMessage(connectedMsg);
    a2dpService->A2dpOffloadHandleDelayStop(device);
    EXPECT_FALSE(deviceInfo->GetPlayingState());
    EXPECT_EQ(g_offloadStreamStopCount, 1);
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::DISABLED);
    // disconnected device does not post the stop event
    deviceInfo->SetConnectState(static_cast<int>(BTConnectState::DISCONNECTED));
    deviceInfo->SetPlayingState(true);
    a2dpService->A2dpOffloadHandleDelayStop(device);
    EXPECT_TRUE(deviceInfo->GetPlayingState());
    EXPECT_EQ(g_offloadStreamStopCount, 1);
    HILOGI("A2dpServiceCovTest_UnitTest_A2dpOffloadHandleDelayStop_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_ForceStopOffloadPlaying_001
 * @tc.name: ForceStopOffloadPlaying
 * @tc.desc: force stop offload checks the running flag and device playing state.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_ForceStopOffloadPlaying_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_ForceStopOffloadPlaying_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    btav_source_interface_t sourceInterface = {};
    setBtAVSourceInterfaceInit(&sourceInterface);
    a2dpService->sBluetoothA2dpSrcInterface = &sourceInterface;
    // offload not running does nothing
    SetOffloadRunning(false);
    a2dpService->ForceStopOffloadPlaying(device);
    // offload running without a device entry returns early
    SetOffloadRunning(true);
    a2dpService->ForceStopOffloadPlaying(device);
    // connected and playing device posts the stop event
    auto deviceInfo = AddCovDevice(a2dpService, device, static_cast<int>(BTConnectState::CONNECTED), true);
    ASSERT_NE(deviceInfo, nullptr);
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::NOT_SWITCH_THREAD);
    utility::Message connectedMsg(A2DP_MSG_PROFILE_CONNECTED, A2DP_ROLE_SOURCE, &device);
    deviceInfo->GetStateMachine()->ProcessMessage(connectedMsg);
    a2dpService->ForceStopOffloadPlaying(device);
    EXPECT_FALSE(deviceInfo->GetPlayingState());
    EXPECT_EQ(g_offloadStreamStopCount, 1);
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::DISABLED);
    // connected but not playing device is skipped
    a2dpService->ForceStopOffloadPlaying(device);
    EXPECT_FALSE(deviceInfo->GetPlayingState());
    EXPECT_EQ(g_offloadStreamStopCount, 1);
    // disconnected playing device is skipped
    deviceInfo->SetConnectState(static_cast<int>(BTConnectState::DISCONNECTED));
    deviceInfo->SetPlayingState(true);
    a2dpService->ForceStopOffloadPlaying(device);
    EXPECT_TRUE(deviceInfo->GetPlayingState());
    EXPECT_EQ(g_offloadStreamStopCount, 1);
    HILOGI("A2dpServiceCovTest_UnitTest_ForceStopOffloadPlaying_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_ProcessA2dpHdfLoad_001
 * @tc.name: ProcessA2dpHdfLoad
 * @tc.desc: hdf load and unload keeps the loaded device list and clears the active device.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_ProcessA2dpHdfLoad_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_ProcessA2dpHdfLoad_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    btav_source_interface_t sourceInterface = {};
    setBtAVSourceInterfaceInit(&sourceInterface);
    sourceInterface.set_active_device = SetActiveDeviceCovMock;
    a2dpService->sBluetoothA2dpSrcInterface = &sourceInterface;

    // unload a device that was never loaded does not touch the active device
    a2dpService->ProcessA2dpHdfLoad(static_cast<int>(BTConnectState::DISCONNECTED), device);
    EXPECT_TRUE(a2dpService->hdfLoadedDevice_.Empty());
    EXPECT_EQ(g_setActiveDeviceCount, 0);
    // load the device and keep it in the loaded list
    a2dpService->ProcessA2dpHdfLoad(static_cast<int>(BTConnectState::CONNECTED), device);
    EXPECT_TRUE(a2dpService->hdfLoadedDevice_.IsExist(device.GetAddress()));
    EXPECT_EQ(g_setActiveDeviceCount, 0);
    // unload removes the device and clears the active device when the list gets empty
    a2dpService->ProcessA2dpHdfLoad(static_cast<int>(BTConnectState::DISCONNECTED), device);
    EXPECT_TRUE(a2dpService->hdfLoadedDevice_.Empty());
    EXPECT_EQ(g_setActiveDeviceCount, 1);
    // loading and unloading without a source interface must not call set_active_device
    a2dpService->sBluetoothA2dpSrcInterface = nullptr;
    a2dpService->ProcessA2dpHdfLoad(static_cast<int>(BTConnectState::CONNECTED), device);
    EXPECT_TRUE(a2dpService->hdfLoadedDevice_.IsExist(device.GetAddress()));
    a2dpService->ProcessA2dpHdfLoad(static_cast<int>(BTConnectState::DISCONNECTED), device);
    EXPECT_TRUE(a2dpService->hdfLoadedDevice_.Empty());
    EXPECT_EQ(g_setActiveDeviceCount, 1);
    HILOGI("A2dpServiceCovTest_UnitTest_ProcessA2dpHdfLoad_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_IsConfirmCodecInfo_001
 * @tc.name: IsConfirmCodecInfo
 * @tc.desc: confirmed codec matching checks type, sample rate, bits and channel mode.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_IsConfirmCodecInfo_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_IsConfirmCodecInfo_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    A2dpSrcCodecStatus codecStatus;
    A2dpSrcCodecInfo confirmed;
    confirmed.codecType = A2DP_CODEC_TYPE_AAC_USER;
    confirmed.sampleRate = A2DP_SBC_SAMPLE_RATE_44100_USER;
    confirmed.bitsPerSample = A2DP_SAMPLE_BITS_16_USER;
    confirmed.channelMode = A2DP_SBC_CHANNEL_MODE_MONO_USER;
    codecStatus.codecInfoConfirmedCap.push_back(confirmed);

    EXPECT_TRUE(a2dpService->IsConfirmCodecInfo(codecStatus, confirmed));
    A2dpSrcCodecInfo codecInfo = confirmed;
    codecInfo.codecType = A2DP_CODEC_TYPE_LDAC_USER;
    EXPECT_FALSE(a2dpService->IsConfirmCodecInfo(codecStatus, codecInfo));
    codecInfo = confirmed;
    codecInfo.sampleRate = A2DP_SBC_SAMPLE_RATE_48000_USER;
    EXPECT_FALSE(a2dpService->IsConfirmCodecInfo(codecStatus, codecInfo));
    codecInfo = confirmed;
    codecInfo.sampleRate = A2DP_SAMPLE_RATE_NONE_USER;
    EXPECT_TRUE(a2dpService->IsConfirmCodecInfo(codecStatus, codecInfo));
    codecInfo = confirmed;
    codecInfo.bitsPerSample = A2DP_SAMPLE_BITS_24_USER;
    EXPECT_FALSE(a2dpService->IsConfirmCodecInfo(codecStatus, codecInfo));
    codecInfo = confirmed;
    codecInfo.bitsPerSample = A2DP_SAMPLE_BITS_NONE_USER;
    EXPECT_TRUE(a2dpService->IsConfirmCodecInfo(codecStatus, codecInfo));
    codecInfo = confirmed;
    codecInfo.channelMode = A2DP_SBC_CHANNEL_MODE_STEREO_USER;
    EXPECT_FALSE(a2dpService->IsConfirmCodecInfo(codecStatus, codecInfo));
    codecInfo = confirmed;
    codecInfo.channelMode = A2DP_CHANNEL_MODE_NONE_USER;
    EXPECT_TRUE(a2dpService->IsConfirmCodecInfo(codecStatus, codecInfo));
    HILOGI("A2dpServiceCovTest_UnitTest_IsConfirmCodecInfo_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_ConvertCodecConfig_001
 * @tc.name: ConvertCodecConfig
 * @tc.desc: codec info conversion maps supported fields and keeps unmapped values.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_ConvertCodecConfig_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_ConvertCodecConfig_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    btav_a2dp_codec_config_t codecConfig = {};
    A2dpSrcCodecInfo codecInfo;
    codecInfo.codecType = A2DP_CODEC_TYPE_AAC_USER;
    codecInfo.sampleRate = A2DP_SBC_SAMPLE_RATE_44100_USER;
    codecInfo.channelMode = A2DP_SBC_CHANNEL_MODE_MONO_USER;
    codecInfo.bitsPerSample = A2DP_SAMPLE_BITS_16_USER;
    a2dpService->ConvertCodecConfig(codecConfig, codecInfo);
    EXPECT_EQ(codecConfig.codec_type, BTAV_A2DP_CODEC_INDEX_SOURCE_AAC);
    EXPECT_EQ(codecConfig.channel_mode, BTAV_A2DP_CODEC_CHANNEL_MODE_MONO);
    EXPECT_EQ(codecConfig.sample_rate, BTAV_A2DP_CODEC_SAMPLE_RATE_44100);

    codecInfo.codecType = A2DP_CODEC_TYPE_LDAC_USER;
    codecInfo.bitsPerSample = A2DP_SAMPLE_BITS_32_USER;
    a2dpService->ConvertCodecConfig(codecConfig, codecInfo);
    EXPECT_EQ(codecConfig.codec_type, BTAV_A2DP_CODEC_INDEX_SOURCE_LDAC);
    EXPECT_EQ(codecConfig.bits_per_sample, BTAV_A2DP_CODEC_BITS_PER_SAMPLE_32);

    codecInfo.codecType = A2DP_CODEC_TYPE_L2HCST_USER;
    codecInfo.codecSpecific4 = A2DP_L2HCST_BIT_RATE_96K;
    a2dpService->ConvertCodecConfig(codecConfig, codecInfo);
    EXPECT_EQ(codecConfig.codec_specific_4, CodecCommon::L2HCST_USER_RATE_96K);
    codecInfo.codecType = A2DP_CODEC_TYPE_L2HCV2_USER;
    codecInfo.codecSpecific4 = A2DP_L2HCV2_BIT_RATE_320K;
    a2dpService->ConvertCodecConfig(codecConfig, codecInfo);
    EXPECT_EQ(codecConfig.codec_specific_4, CodecCommon::L2HCV2_USER_RATE_LOW);

    // channel mode, sample rate and bits without a mapping keep the previous configuration
    btav_a2dp_codec_config_t unsetConfig = {};
    unsetConfig.channel_mode = BTAV_A2DP_CODEC_CHANNEL_MODE_STEREO;
    unsetConfig.sample_rate = BTAV_A2DP_CODEC_SAMPLE_RATE_96000;
    unsetConfig.bits_per_sample = BTAV_A2DP_CODEC_BITS_PER_SAMPLE_24;
    A2dpSrcCodecInfo unmatchedInfo;
    unmatchedInfo.codecType = A2DP_CODEC_TYPE_AAC_USER;
    unmatchedInfo.sampleRate = A2DP_SBC_SAMPLE_RATE_48000_USER;
    unmatchedInfo.channelMode = A2DP_SBC_CHANNEL_MODE_STEREO_USER;
    unmatchedInfo.bitsPerSample = A2DP_SAMPLE_BITS_24_USER;
    a2dpService->ConvertCodecConfig(unsetConfig, unmatchedInfo);
    EXPECT_EQ(unsetConfig.channel_mode, BTAV_A2DP_CODEC_CHANNEL_MODE_STEREO);
    EXPECT_EQ(unsetConfig.sample_rate, BTAV_A2DP_CODEC_SAMPLE_RATE_96000);
    EXPECT_EQ(unsetConfig.bits_per_sample, BTAV_A2DP_CODEC_BITS_PER_SAMPLE_24);
    HILOGI("A2dpServiceCovTest_UnitTest_ConvertCodecConfig_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_ConvertAudioConfigCodec_001
 * @tc.name: ConvertAudioConfigCodec
 * @tc.desc: audio config codec conversion covers supported codec fields and rejects invalid values.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_ConvertAudioConfigCodec_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_ConvertAudioConfigCodec_001 start");
    btav_a2dp_codec_config_t codecConfig = {};
    A2dpSrcCodecInfo codecInfo;
    // L2HC v2 48k sample rate
    codecConfig.codec_priority = BTAV_A2DP_CODEC_PRIORITY_DEFAULT;
    codecConfig.codec_type = BTAV_A2DP_CODEC_INDEX_SOURCE_L2HC_V2;
    codecConfig.sample_rate = BTAV_A2DP_CODEC_SAMPLE_RATE_48000;
    codecConfig.bits_per_sample = BTAV_A2DP_CODEC_BITS_PER_SAMPLE_24;
    codecConfig.channel_mode = BTAV_A2DP_CODEC_CHANNEL_MODE_STEREO;
    EXPECT_TRUE(ConvertAudioConfigCodec(codecConfig, codecInfo));
    EXPECT_EQ(codecInfo.sampleRate, A2DP_L2HCV2_SAMPLE_RATE_48000_USER);

    // multiple bits per sample
    codecInfo = A2dpSrcCodecInfo();
    codecConfig.codec_type = BTAV_A2DP_CODEC_INDEX_SOURCE_SBC;
    codecConfig.bits_per_sample = static_cast<btav_a2dp_codec_bits_per_sample_t>(
        BTAV_A2DP_CODEC_BITS_PER_SAMPLE_16 | BTAV_A2DP_CODEC_BITS_PER_SAMPLE_24);
    EXPECT_TRUE(ConvertAudioConfigCodec(codecConfig, codecInfo));
    EXPECT_EQ(codecInfo.bitsPerSample, A2DP_SAMPLE_BITS_16_USER | A2DP_SAMPLE_BITS_24_USER);
    codecInfo = A2dpSrcCodecInfo();
    codecConfig.bits_per_sample = static_cast<btav_a2dp_codec_bits_per_sample_t>(
        BTAV_A2DP_CODEC_BITS_PER_SAMPLE_16 | BTAV_A2DP_CODEC_BITS_PER_SAMPLE_24 |
        BTAV_A2DP_CODEC_BITS_PER_SAMPLE_32);
    EXPECT_TRUE(ConvertAudioConfigCodec(codecConfig, codecInfo));
    EXPECT_EQ(codecInfo.bitsPerSample,
        A2DP_SAMPLE_BITS_16_USER | A2DP_SAMPLE_BITS_24_USER | A2DP_SAMPLE_BITS_32_USER);

    // invalid codec type, sample rate, bits per sample and channel mode are rejected
    btav_a2dp_codec_config_t invalidConfig = {};
    invalidConfig.codec_priority = BTAV_A2DP_CODEC_PRIORITY_DEFAULT;
    invalidConfig.codec_type = static_cast<btav_a2dp_codec_index_t>(K_UNKNOWN_MESSAGE);
    codecInfo = A2dpSrcCodecInfo();
    EXPECT_FALSE(ConvertAudioConfigCodec(invalidConfig, codecInfo));
    invalidConfig.codec_type = BTAV_A2DP_CODEC_INDEX_SOURCE_SBC;
    invalidConfig.sample_rate = static_cast<btav_a2dp_codec_sample_rate_t>(0);
    EXPECT_FALSE(ConvertAudioConfigCodec(invalidConfig, codecInfo));
    invalidConfig.sample_rate = BTAV_A2DP_CODEC_SAMPLE_RATE_48000;
    invalidConfig.bits_per_sample = static_cast<btav_a2dp_codec_bits_per_sample_t>(0);
    EXPECT_FALSE(ConvertAudioConfigCodec(invalidConfig, codecInfo));
    invalidConfig.bits_per_sample = BTAV_A2DP_CODEC_BITS_PER_SAMPLE_16;
    invalidConfig.channel_mode = static_cast<btav_a2dp_codec_channel_mode_t>(0);
    EXPECT_FALSE(ConvertAudioConfigCodec(invalidConfig, codecInfo));

    // invalid L2HC v2 and L2HC ST bitrate returns false
    codecInfo = A2dpSrcCodecInfo();
    codecInfo.codecSpecific4 = A2DP_L2HCV2_BIT_RATE_DEFAULT;
    EXPECT_FALSE(ConvertL2hcV2Bitrate(codecConfig, codecInfo));
    codecInfo.codecSpecific4 = A2DP_L2HCST_BIT_RATE_DEFAULT;
    EXPECT_FALSE(ConvertL2hcStBitrate(codecConfig, codecInfo));
    codecInfo.codecSpecific4 = A2DP_L2HCV2_BIT_RATE_2300K;
    EXPECT_TRUE(ConvertL2hcV2Bitrate(codecConfig, codecInfo));
    EXPECT_EQ(codecConfig.codec_specific_4, CodecCommon::L2HCV2_USER_RATE_2MBPS);
    HILOGI("A2dpServiceCovTest_UnitTest_ConvertAudioConfigCodec_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_CloudDeviceConnect_001
 * @tc.name: ProcCloudDeviceConnect
 * @tc.desc: cloud bonding device connects without a new connection request.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_CloudDeviceConnect_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_CloudDeviceConnect_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    // the first device operation of a fresh process runs without a classic adapter
    if (AdapterManager::GetInstance()->GetClassicAdapter() == nullptr) {
        EXPECT_FALSE(a2dpService->ProcCloudDeviceConnect(device));
    }
    CreateCovClassicAdapter();
    std::shared_ptr<ClassicAdapter> classicAdapter = AdapterManager::GetInstance()->GetClassicAdapter();
    ASSERT_NE(classicAdapter, nullptr);
    std::shared_ptr<BluetoothDevice> remoteDevice = RemoteDeviceProperties::GetInstance()->FindRemoteDevice(device);
    ASSERT_NE(remoteDevice, nullptr);
    std::vector<Uuid> remoteUuids;
    remoteUuids.push_back(Uuid::ConvertFromString(BLUETOOTH_UUID_A2DP_SINK));
    remoteDevice->SetDeviceUuids(remoteUuids);
    remoteDevice->SetCloudDevice(true);
    remoteDevice->SetPairedStatus(PAIR_PAIRED);
    classicAdapter->SetCloudBondState(device, CLOUD_BOND_BONDING);
    ASSERT_TRUE(ConnectStrategyManager::GetInstance()->SaveConnectStrategy(device,
        PROPERTY_A2DP_CONNECTION_POLICY, static_cast<int>(BTStrategyType::CONNECTION_ALLOWED)));
    // cloud bonding device is treated as connecting
    EXPECT_TRUE(a2dpService->IsInCloudBondingState(device));
    EXPECT_TRUE(a2dpService->ProcCloudDeviceConnect(device));
    // connect returns directly because the device is cloud bonding
    EXPECT_EQ(a2dpService->Connect(device), RET_NO_ERROR);
    AddCovDevice(a2dpService, device, static_cast<int>(BTConnectState::DISCONNECTED), false);
    EXPECT_EQ(a2dpService->GetDeviceState(device), static_cast<int>(BTConnectState::CONNECTING));
    // restore the cloud state and the pairing state
    classicAdapter->SetCloudBondState(device, CLOUD_BOND_NONE);
    remoteDevice->SetCloudDevice(false);
    remoteDevice->SetPairedStatus(PAIR_NONE);
    HILOGI("A2dpServiceCovTest_UnitTest_CloudDeviceConnect_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_DisableService_001
 * @tc.name: DisableService
 * @tc.desc: disable service reports connected devices and releases listeners and device entries.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_DisableService_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_DisableService_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    EnableCovA2dpService(a2dpService);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    RawAddress nullDevice = RawAddress(K_DEVICE_ADDRESS_B);
    AddCovDevice(a2dpService, device, static_cast<int>(BTConnectState::CONNECTED), false);
    a2dpService->AddDeviceToList(nullDevice.GetAddress(), nullptr);
    a2dpService->DisableService();
    g_covServiceEnabled = false;
    EXPECT_TRUE(a2dpService->GetDeviceList().empty());
    EXPECT_EQ(a2dpService->GetActiveSinkDevice().GetAddress(), std::string(""));
    EXPECT_EQ(a2dpService->subscriber_, nullptr);
    EXPECT_EQ(g_cleanupCount, 1);
    HILOGI("A2dpServiceCovTest_UnitTest_DisableService_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_ProcessConnectFrameworkCallback_001
 * @tc.name: ProcessConnectFrameworkCallback
 * @tc.desc: connection framework callback covers connected and disconnected device states.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_ProcessConnectFrameworkCallback_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_ProcessConnectFrameworkCallback_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    RawAddress otherDevice = RawAddress(K_DEVICE_ADDRESS_B);
    std::shared_ptr<BluetoothDevice> remoteDevice = RemoteDeviceProperties::GetInstance()->FindRemoteDevice(device);
    ASSERT_NE(remoteDevice, nullptr);
    // connected state updates the proactive disconnect flag and reports the connect state
    a2dpService->ProcessConnectFrameworkCallback(static_cast<int>(BTConnectState::CONNECTED), device);
    ASSERT_EQ(observer_.connectionStates.size(), 1);
    EXPECT_EQ(observer_.connectionStates[0].first.GetAddress(), device.GetAddress());
    EXPECT_EQ(observer_.connectionStates[0].second, static_cast<int>(BTConnectState::CONNECTED));
    // active device disconnected publishes the active device change and reports the disconnect state
    AddCovDevice(a2dpService, device, static_cast<int>(BTConnectState::CONNECTED), false);
    a2dpService->UpdateActiveDevice(device);
    a2dpService->ProcessConnectFrameworkCallback(static_cast<int>(BTConnectState::DISCONNECTED), device);
    ASSERT_EQ(observer_.connectionStates.size(), 2);
    EXPECT_EQ(observer_.connectionStates[1].second, static_cast<int>(BTConnectState::DISCONNECTED));
    // hdap device disconnected while not connected resets the hdap information
    std::shared_ptr<A2dpDeviceInfo> hdapInfo = std::make_shared<A2dpDeviceInfo>(device);
    hdapInfo->SetIsHdapConnected(false);
    a2dpService->SetHdapDeviceInfo(hdapInfo);
    a2dpService->ProcessConnectFrameworkCallback(static_cast<int>(BTConnectState::DISCONNECTED), device);
    ASSERT_EQ(observer_.connectionStates.size(), 3);
    EXPECT_EQ(a2dpService->GetHdapDeviceInfo(), nullptr);
    ASSERT_EQ(observer_.captureStates.size(), 1);
    EXPECT_EQ(observer_.captureStates[0].first.GetAddress(), device.GetAddress());
    EXPECT_EQ(observer_.captureStates[0].second, static_cast<int>(BTHdapConnectState::DISCONNECTED));
    EXPECT_EQ(g_setHdapActiveCount, 1);
    // connected hdap device with the same address is reported as connected
    hdapInfo->SetIsHdapConnected(true);
    a2dpService->SetHdapDeviceInfo(hdapInfo);
    a2dpService->NotifyCaptureConnStateChangedInner(device);
    ASSERT_EQ(observer_.captureStates.size(), 2);
    EXPECT_EQ(observer_.captureStates[1].second, static_cast<int>(BTHdapConnectState::CONNECTED));
    EXPECT_EQ(g_setHdapActiveCount, 1);
    // connected hdap device with another address is reported as disconnected
    a2dpService->NotifyCaptureConnStateChangedInner(otherDevice);
    ASSERT_EQ(observer_.captureStates.size(), 3);
    EXPECT_EQ(observer_.captureStates[2].first.GetAddress(), device.GetAddress());
    EXPECT_EQ(observer_.captureStates[2].second, static_cast<int>(BTHdapConnectState::DISCONNECTED));
    EXPECT_EQ(g_setHdapActiveCount, 2);
    a2dpService->SetHdapDeviceInfo(nullptr);
    // wear detection does not notify for a device without wear support
    a2dpService->NotifyWearDetectionActionAfterConnected(device);
    EXPECT_TRUE(observer_.mediaStackActions.empty());
    HILOGI("A2dpServiceCovTest_UnitTest_ProcessConnectFrameworkCallback_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_NotifyProfileState_001
 * @tc.name: NotifyProfileState
 * @tc.desc: profile status notification covers the disable and enable a2dp states.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_NotifyProfileState_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_NotifyProfileState_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::NOT_SWITCH_THREAD);
    // an unknown device has no profile status and does not notify the media stack
    a2dpService->NotifyProfileState(device);
    EXPECT_TRUE(observer_.mediaStackActions.empty());
    // a2dp disabled for the device notifies the media stack
    OHOS::bluetooth::BluetoothAudioManager::GetInstance().SetProfileStatus(device.GetAddress(),
        static_cast<uint8_t>(A2DP_STATUS_DISABLE_NO_SEIZE), static_cast<uint8_t>(A2DP_STATUS_ENABLE));
    a2dpService->NotifyProfileState(device);
    ASSERT_EQ(observer_.mediaStackActions.size(), 1);
    EXPECT_EQ(observer_.mediaStackActions[0].first.GetAddress(), device.GetAddress());
    EXPECT_EQ(observer_.mediaStackActions[0].second,
        static_cast<int>(UpdateOutputStackAction::ACTION_DISABLE_FROM_REMOTE));
    // a2dp enabled does not notify the media stack
    OHOS::bluetooth::BluetoothAudioManager::GetInstance().SetProfileStatus(device.GetAddress(),
        static_cast<uint8_t>(A2DP_STATUS_ENABLE), static_cast<uint8_t>(A2DP_STATUS_ENABLE));
    a2dpService->NotifyProfileState(device);
    EXPECT_EQ(observer_.mediaStackActions.size(), 1);
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::DISABLED);
    HILOGI("A2dpServiceCovTest_UnitTest_NotifyProfileState_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_MiscState_001
 * @tc.name: MiscState
 * @tc.desc: device query, bond state and playing state change helpers.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_MiscState_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_MiscState_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress deviceA = RawAddress(K_DEVICE_ADDRESS_A);
    RawAddress deviceB = RawAddress(K_DEVICE_ADDRESS_B);
    RawAddress deviceC = RawAddress(K_DEVICE_ADDRESS_C);
    RawAddress deviceD = RawAddress(K_DEVICE_ADDRESS_D);
    RawAddress deviceE = RawAddress(K_DEVICE_ADDRESS_E);
    auto infoA = AddCovDevice(a2dpService, deviceA, static_cast<int>(BTConnectState::CONNECTED), false);
    ASSERT_NE(infoA, nullptr);
    auto infoD = AddCovDevice(a2dpService, deviceD, static_cast<int>(BTConnectState::CONNECTING), false);
    ASSERT_NE(infoD, nullptr);
    MiscStateDeviceQueries(a2dpService, deviceA, deviceB, deviceC, deviceE);
    MiscStatePlayingCallback(a2dpService);
    MiscStateCodecQueries(a2dpService, deviceA, deviceE, infoA);
    MiscStateActiveMode(a2dpService, deviceA, deviceE, infoA);
    HILOGI("A2dpServiceCovTest_UnitTest_MiscState_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_VirtualDevice_001
 * @tc.name: UpdateVirtualDevice
 * @tc.desc: virtual device add and remove update the virtual device list.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_VirtualDevice_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_VirtualDevice_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    std::vector<std::string> virtualDevices;
    a2dpService->UpdateVirtualDevice(VIRTUAL_DEVICE_ADD, device.GetAddress());
    a2dpService->UpdateVirtualDevice(VIRTUAL_DEVICE_ADD, device.GetAddress());
    a2dpService->GetVirtualDeviceList(virtualDevices);
    EXPECT_EQ(virtualDevices.size(), 1);
    ASSERT_EQ(observer_.virtualDeviceChanges.size(), 1);
    EXPECT_EQ(observer_.virtualDeviceChanges[0].first, VIRTUAL_DEVICE_ADD);
    EXPECT_EQ(observer_.virtualDeviceChanges[0].second, device.GetAddress());
    a2dpService->UpdateVirtualDevice(VIRTUAL_DEVICE_REMOVE, device.GetAddress());
    a2dpService->UpdateVirtualDevice(VIRTUAL_DEVICE_REMOVE, device.GetAddress());
    virtualDevices.clear();
    a2dpService->GetVirtualDeviceList(virtualDevices);
    EXPECT_TRUE(virtualDevices.empty());
    ASSERT_EQ(observer_.virtualDeviceChanges.size(), 2);
    EXPECT_EQ(observer_.virtualDeviceChanges[1].first, VIRTUAL_DEVICE_REMOVE);
    EXPECT_EQ(observer_.virtualDeviceChanges[1].second, device.GetAddress());
    HILOGI("A2dpServiceCovTest_UnitTest_VirtualDevice_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_CheckDisable_001
 * @tc.name: CheckDisable
 * @tc.desc: disable request stays pending for a connected device and finishes after it disconnects.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_CheckDisable_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_CheckDisable_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    auto deviceInfo = AddCovDevice(a2dpService, device, static_cast<int>(BTConnectState::CONNECTED), false);
    ASSERT_NE(deviceInfo, nullptr);
    // a connected device keeps the disable request pending
    a2dpService->isDoDisable = true;
    a2dpService->CheckDisable();
    EXPECT_TRUE(a2dpService->isDoDisable);
    EXPECT_NE(a2dpService->GetDeviceFromList(device), nullptr);
    // a disconnected device finishes the disable flow and clears the device map
    deviceInfo->SetConnectState(static_cast<int>(BTConnectState::DISCONNECTED));
    a2dpService->CheckDisable();
    EXPECT_FALSE(a2dpService->isDoDisable);
    EXPECT_TRUE(a2dpService->GetDeviceList().empty());
    HILOGI("A2dpServiceCovTest_UnitTest_CheckDisable_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_GetAutoPlayDisabledDuration_001
 * @tc.name: GetAutoPlayDisabledDuration
 * @tc.desc: auto play disabled duration is queried for a device that disabled auto play.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_GetAutoPlayDisabledDuration_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_GetAutoPlayDisabledDuration_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_E);
    ASSERT_TRUE(SaveAutoPlayValue(device.GetAddress(), AUTO_PLAY_NOT_ALLLOW));
    int duration = K_AUTO_PLAY_DURATION;
    EXPECT_EQ(a2dpService->GetAutoPlayDisabledDuration(device, duration), BT_NO_ERROR);
    EXPECT_GE(duration, DEFAULT_CONNECT_AUTOPLAY_MAX_TIMEDIFF_MS);
    // a device without an auto play setting reports the default duration
    RawAddress unknownDevice = RawAddress(K_DEVICE_ADDRESS_C);
    int defaultDuration = K_AUTO_PLAY_DURATION;
    EXPECT_EQ(a2dpService->GetAutoPlayDisabledDuration(unknownDevice, defaultDuration), BT_NO_ERROR);
    EXPECT_EQ(defaultDuration, DEFAULT_VALUE);
    HILOGI("A2dpServiceCovTest_UnitTest_GetAutoPlayDisabledDuration_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_ProcessEvent_001
 * @tc.name: ProcessEvent
 * @tc.desc: connect, disconnect and stream events reuse the device entry and update its state.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_ProcessEvent_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_ProcessEvent_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    btav_source_interface_t sourceInterface = {};
    setBtAVSourceInterfaceInit(&sourceInterface);
    sourceInterface.connect = ConnectMock;
    sourceInterface.disconnect = DisconnectMock;
    a2dpService->sBluetoothA2dpSrcInterface = &sourceInterface;
    // connect event for a device already in the list updates the reconnect flag
    AddCovDevice(a2dpService, device, static_cast<int>(BTConnectState::DISCONNECTED), false);
    utility::Message connectEvent(A2DP_CONNECT_EVT);
    a2dpService->ProcessEvent(connectEvent, device);
    EXPECT_EQ(a2dpService->GetDeviceState(device), static_cast<int>(BTConnectState::CONNECTING));
    // disconnect and stream control events are accepted
    utility::Message disconnectEvent(A2DP_DISCONNECT_EVT);
    a2dpService->ProcessEvent(disconnectEvent, device);
    EXPECT_EQ(a2dpService->GetDeviceState(device), static_cast<int>(BTConnectState::DISCONNECTING));
    utility::Message avdtpEvent(A2DP_AVDTP_EVT, A2DP_MSG_PROFILE_AUDIO_PLAY_START);
    a2dpService->ProcessEvent(avdtpEvent, device);
    EXPECT_EQ(a2dpService->GetDeviceState(device), static_cast<int>(BTConnectState::DISCONNECTING));
    // an unknown event is ignored
    utility::Message unknownEvent(K_UNKNOWN_MESSAGE);
    a2dpService->ProcessEvent(unknownEvent, device);
    EXPECT_EQ(a2dpService->GetDeviceState(device), static_cast<int>(BTConnectState::DISCONNECTING));
    // reach max connect posts a delayed connect event
    a2dpService->postA2dpConnectEvent(true, device);
    HILOGI("A2dpServiceCovTest_UnitTest_ProcessEvent_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_ConnectManager_001
 * @tc.name: A2dpConnectManager
 * @tc.desc: connect manager counts connecting devices and handles the sink role without a service.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_ConnectManager_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_ConnectManager_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    btav_source_interface_t sourceInterface = {};
    setBtAVSourceInterfaceInit(&sourceInterface);
    a2dpService->sBluetoothA2dpSrcInterface = &sourceInterface;
    a2dpService->maxConnectNumSnk_ = 1;
    a2dpService->ConnectManager().role_ = A2DP_ROLE_SOURCE;
    // empty device list is not full
    EXPECT_TRUE(a2dpService->ConnectManager().JudgeConnectedNum());
    // a connecting device occupies the connection quota
    AddCovDevice(a2dpService, device, static_cast<int>(BTConnectState::CONNECTING), false);
    EXPECT_FALSE(a2dpService->ConnectManager().JudgeConnectedNum());
    // a connected device also occupies the connection quota
    RawAddress deviceC = RawAddress(K_DEVICE_ADDRESS_C);
    AddCovDevice(a2dpService, deviceC, static_cast<int>(BTConnectState::CONNECTED), false);
    EXPECT_FALSE(a2dpService->ConnectManager().JudgeConnectedNum());
    // connected device is detected by the exit check
    EXPECT_TRUE(A2dpConnectManager::JudgeConnectExit(device, A2DP_ROLE_SOURCE));
    // device not in the list is not connected
    EXPECT_FALSE(A2dpConnectManager::JudgeConnectExit(RawAddress(K_DEVICE_ADDRESS_B), A2DP_ROLE_SOURCE));
    // add and delete device keep the list updated
    RawAddress deviceB = RawAddress(K_DEVICE_ADDRESS_B);
    std::shared_ptr<A2dpDeviceInfo> infoB = a2dpService->ConnectManager().AddDevice(
        deviceB, static_cast<int>(BTConnectState::DISCONNECTED));
    ASSERT_NE(infoB, nullptr);
    EXPECT_NE(a2dpService->GetDeviceFromList(deviceB), nullptr);
    a2dpService->ConnectManager().DeleteDevice(deviceB);
    EXPECT_EQ(a2dpService->GetDeviceFromList(deviceB), nullptr);
    // sink role has no service instance, so device operations return false or do nothing
    A2dpConnectManager sinkManager(A2DP_ROLE_SINK);
    EXPECT_FALSE(sinkManager.JudgeConnectedNum());
    EXPECT_EQ(sinkManager.AddDevice(device, static_cast<int>(BTConnectState::DISCONNECTED)), nullptr);
    sinkManager.DeleteDevice(device);
    EXPECT_FALSE(A2dpConnectManager::JudgeConnectExit(device, A2DP_ROLE_SINK));
    // connect manager reuses the existing device entry and sends the connect message
    auto infoC = a2dpService->GetDeviceFromList(deviceC);
    ASSERT_NE(infoC, nullptr);
    infoC->SetConnectState(static_cast<int>(BTConnectState::DISCONNECTED));
    EXPECT_TRUE(a2dpService->ConnectManager().A2dpConnect(deviceC));
    EXPECT_EQ(a2dpService->GetDeviceState(deviceC), static_cast<int>(BTConnectState::CONNECTING));
    // recorded abnormal device is removed from the virtual device list
    RawAddress abnormalDevice = RawAddress(K_DEVICE_ADDRESS_D);
    a2dpService->UpdateVirtualDevice(VIRTUAL_DEVICE_ADD, abnormalDevice.GetAddress());
    a2dpService->ConnectManager().abnomalDevices_.Push(abnormalDevice.GetAddress());
    a2dpService->ConnectManager().RemoveA2dpAbnormalVirtualDevice(abnormalDevice);
    std::vector<std::string> virtualDevices;
    a2dpService->GetVirtualDeviceList(virtualDevices);
    EXPECT_TRUE(virtualDevices.empty());
    EXPECT_FALSE(a2dpService->ConnectManager().abnomalDevices_.IsExist(abnormalDevice.GetAddress()));
    // an abnormal device that is not recorded is ignored
    a2dpService->ConnectManager().RemoveA2dpAbnormalVirtualDevice(abnormalDevice);
    HILOGI("A2dpServiceCovTest_UnitTest_ConnectManager_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_A2dpConnectedDispatch_001
 * @tc.name: A2dpConnected::Dispatch
 * @tc.desc: connected state dispatches audio play start, suspend and stop messages.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_A2dpConnectedDispatch_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_A2dpConnectedDispatch_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    auto deviceInfo = AddCovDevice(a2dpService, device, static_cast<int>(BTConnectState::CONNECTED), true);
    ASSERT_NE(deviceInfo, nullptr);
    btav_source_interface_t sourceInterface = {};
    setBtAVSourceInterfaceInit(&sourceInterface);
    a2dpService->sBluetoothA2dpSrcInterface = &sourceInterface;
    BluetoothHwInterface::GetInstance()->SetBtHwInterface(&g_btHwIfTest);

    A2dpStateManager stateManager;
    stateManager.SetRole(A2DP_ROLE_SOURCE);
    stateManager.SetDevice(device);
    A2dpConnected connected(A2DP_STATE_CONNECTED, stateManager);
    utility::Message startMsg(A2DP_MSG_PROFILE_AUDIO_PLAY_START, A2DP_ROLE_SOURCE, &device);
    EXPECT_TRUE(connected.Dispatch(startMsg));
    EXPECT_TRUE(deviceInfo->GetPlayingState());
    EXPECT_EQ(g_offloadStreamStartCount, 1);
    utility::Message suspendMsg(A2DP_MSG_PROFILE_AUDIO_PLAY_SUSPEND, A2DP_ROLE_SOURCE, &device);
    EXPECT_TRUE(connected.Dispatch(suspendMsg));
    EXPECT_FALSE(deviceInfo->GetPlayingState());
    utility::Message stopMsg(A2DP_MSG_PROFILE_AUDIO_PLAY_STOP, A2DP_ROLE_SOURCE, &device);
    EXPECT_TRUE(connected.Dispatch(stopMsg));
    EXPECT_FALSE(deviceInfo->GetPlayingState());
    EXPECT_EQ(g_offloadStreamStopCount, 2);
    HILOGI("A2dpServiceCovTest_UnitTest_A2dpConnectedDispatch_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_AsyncConnectionState_001
 * @tc.name: bta2dp_connection_state_callback
 * @tc.desc: saved stack callbacks drive the asynchronous connection state handling.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_AsyncConnectionState_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_AsyncConnectionState_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    CreateCovClassicAdapter();
    EnableCovA2dpService(a2dpService);
    ASSERT_NE(g_covCallbacks, nullptr);
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::NOT_SWITCH_THREAD);
    RawAddress deviceA = RawAddress(K_DEVICE_ADDRESS_A);
    RawAddress deviceB = RawAddress(K_DEVICE_ADDRESS_B);
    RawAddress deviceC = RawAddress(K_DEVICE_ADDRESS_C);
    RawAddress deviceD = RawAddress(K_DEVICE_ADDRESS_D);
    std::shared_ptr<BluetoothDevice> remoteA = RemoteDeviceProperties::GetInstance()->FindRemoteDevice(deviceA);
    std::shared_ptr<BluetoothDevice> remoteB = RemoteDeviceProperties::GetInstance()->FindRemoteDevice(deviceB);
    ASSERT_NE(remoteA, nullptr);
    ASSERT_NE(remoteB, nullptr);
    remoteA->SetPairedStatus(PAIR_PAIRED);
    remoteB->SetPairedStatus(PAIR_PAIRED);
    ASSERT_TRUE(ConnectStrategyManager::GetInstance()->SaveConnectStrategy(deviceA,
        PROPERTY_A2DP_CONNECTION_POLICY, static_cast<int>(BTStrategyType::CONNECTION_ALLOWED)));
    ASSERT_TRUE(ConnectStrategyManager::GetInstance()->SaveConnectStrategy(deviceB,
        PROPERTY_A2DP_CONNECTION_POLICY, static_cast<int>(BTStrategyType::CONNECTION_ALLOWED)));
    remoteB->SetPairedStatus(PAIR_NONE);
    // mark the avrcp media interface as loaded to keep the media library out of the test process
    a2dpService->a2dpLoadedDevice_.Push(deviceA.GetAddress());
    a2dpService->a2dpLoadedDevice_.Push(deviceB.GetAddress());
    a2dpService->avrcpLoadedDevice_.Push(deviceA.GetAddress());
    a2dpService->avrcpLoadedDevice_.Push(deviceB.GetAddress());
    AsyncConnectAudioCallbacks(a2dpService, deviceA, deviceB);
    AsyncDisconnectCallbacks(a2dpService, deviceA, deviceB, deviceC, deviceD);
    HILOGI("A2dpServiceCovTest_UnitTest_AsyncConnectionState_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_AsyncConnectionStateReject_001
 * @tc.name: bta2dp_connection_state_callback
 * @tc.desc: forbidden connection policy rejects the callback and asks the stack to disconnect.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_AsyncConnectionStateReject_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_AsyncConnectionStateReject_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    CreateCovClassicAdapter();
    EnableCovA2dpService(a2dpService);
    ASSERT_NE(g_covCallbacks, nullptr);
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::NOT_SWITCH_THREAD);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    RawAddress deviceB = RawAddress(K_DEVICE_ADDRESS_B);
    std::shared_ptr<BluetoothDevice> remoteA = RemoteDeviceProperties::GetInstance()->FindRemoteDevice(device);
    std::shared_ptr<BluetoothDevice> remoteB = RemoteDeviceProperties::GetInstance()->FindRemoteDevice(deviceB);
    ASSERT_NE(remoteA, nullptr);
    ASSERT_NE(remoteB, nullptr);
    remoteA->SetPairedStatus(PAIR_PAIRED);
    remoteB->SetPairedStatus(PAIR_PAIRED);
    // mark the avrcp media interface as loaded to keep the media library out of the test process
    a2dpService->a2dpLoadedDevice_.Push(device.GetAddress());
    a2dpService->a2dpLoadedDevice_.Push(deviceB.GetAddress());
    a2dpService->avrcpLoadedDevice_.Push(device.GetAddress());
    a2dpService->avrcpLoadedDevice_.Push(deviceB.GetAddress());
    ASSERT_TRUE(ConnectStrategyManager::GetInstance()->SaveConnectStrategy(device,
        PROPERTY_A2DP_CONNECTION_POLICY, static_cast<int>(BTStrategyType::CONNECTION_FORBIDDEN)));
    g_covCallbacks->connection_state_cb(ServiceUtil::AddrToStack(device), BTAV_CONNECTION_STATE_CONNECTING);
    EXPECT_EQ(a2dpService->GetDeviceFromList(device), nullptr);
    EXPECT_EQ(g_disconnectCount, 1);
    // forbidden policy on the connected callback asks the stack to disconnect the device
    g_covCallbacks->connection_state_cb(ServiceUtil::AddrToStack(device), BTAV_CONNECTION_STATE_CONNECTED);
    EXPECT_NE(a2dpService->GetDeviceFromList(device), nullptr);
    EXPECT_EQ(g_disconnectCount, 2);
    // normal policy allows the connection
    ASSERT_TRUE(ConnectStrategyManager::GetInstance()->SaveConnectStrategy(deviceB,
        PROPERTY_A2DP_CONNECTION_POLICY, static_cast<int>(BTStrategyType::CONNECTION_ALLOWED)));
    g_covCallbacks->connection_state_cb(ServiceUtil::AddrToStack(deviceB), BTAV_CONNECTION_STATE_CONNECTING);
    g_covCallbacks->connection_state_cb(ServiceUtil::AddrToStack(deviceB), BTAV_CONNECTION_STATE_CONNECTED);
    EXPECT_EQ(a2dpService->GetDeviceState(deviceB), static_cast<int>(BTConnectState::CONNECTED));
    EXPECT_EQ(g_disconnectCount, 2);
    // restore the persisted policies
    ASSERT_TRUE(ConnectStrategyManager::GetInstance()->SaveConnectStrategy(device,
        PROPERTY_A2DP_CONNECTION_POLICY, static_cast<int>(BTStrategyType::CONNECTION_ALLOWED)));
    ASSERT_TRUE(ConnectStrategyManager::GetInstance()->SaveConnectStrategy(deviceB,
        PROPERTY_A2DP_CONNECTION_POLICY, static_cast<int>(BTStrategyType::CONNECTION_ALLOWED)));
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::DISABLED);
    HILOGI("A2dpServiceCovTest_UnitTest_AsyncConnectionStateReject_001 end");
}

/*
 * @tc.number: A2dpServiceCovTest_UnitTest_A2dpDisconnectedEntry_001
 * @tc.name: A2dpDisconnected::Entry
 * @tc.desc: disconnected entry reconnects a paired acl connected device and keeps the retry state otherwise.
 */
HWTEST_F(A2dpServiceCovTest, A2dpServiceCovTest_UnitTest_A2dpDisconnectedEntry_001, TestSize.Level1)
{
    HILOGI("A2dpServiceCovTest_UnitTest_A2dpDisconnectedEntry_001 start");
    A2dpService *a2dpService = GetServiceInstance(A2DP_ROLE_SOURCE);
    ASSERT_NE(a2dpService, nullptr);
    RawAddress device = RawAddress(K_DEVICE_ADDRESS_A);
    std::shared_ptr<BluetoothDevice> remoteDevice = RemoteDeviceProperties::GetInstance()->FindRemoteDevice(device);
    ASSERT_NE(remoteDevice, nullptr);
    CreateCovClassicAdapter();
    btav_source_interface_t sourceInterface = {};
    setBtAVSourceInterfaceInit(&sourceInterface);
    a2dpService->sBluetoothA2dpSrcInterface = &sourceInterface;
    auto deviceInfo = AddCovDevice(a2dpService, device, static_cast<int>(BTConnectState::DISCONNECTED), false);
    ASSERT_NE(deviceInfo, nullptr);
    deviceInfo->preConnectState_ = static_cast<int>(BTConnectState::CONNECTING);
    deviceInfo->SetTryReconnectA2dp(true);
    remoteDevice->SetPairedStatus(PAIR_PAIRED);
    remoteDevice->SetAclConnectState(static_cast<int>(BTConnectState::CONNECTED));
    remoteDevice->SetAutoConnSwitch(K_NO_ACTION);
    A2dpStateManager stateManager;
    stateManager.SetRole(A2DP_ROLE_SOURCE);
    stateManager.SetDevice(device);
    A2dpDisconnected disconnected(A2DP_STATE_DISCONNECTED, stateManager);
    // auto connect switch is off, the reconnect request is posted and the retry flag is cleared
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::NOT_SWITCH_THREAD);
    disconnected.Entry();
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::DISABLED);
    EXPECT_FALSE(deviceInfo->GetTryReconnectA2dp());
    EXPECT_EQ(deviceInfo->GetConnectState(), static_cast<int>(BTConnectState::CONNECTING));
    // auto connect switch is on, the reconnect request is ignored and the retry flag is kept
    deviceInfo->SetTryReconnectA2dp(true);
    remoteDevice->SetAutoConnSwitch(K_AUTO_CONN_SWITCH_ON);
    disconnected.Entry();
    EXPECT_TRUE(deviceInfo->GetTryReconnectA2dp());
    // not a retry connect case
    deviceInfo->preConnectState_ = static_cast<int>(BTConnectState::DISCONNECTED);
    deviceInfo->SetTryReconnectA2dp(true);
    remoteDevice->SetAutoConnSwitch(K_NO_ACTION);
    disconnected.Entry();
    EXPECT_TRUE(deviceInfo->GetTryReconnectA2dp());
    HILOGI("A2dpServiceCovTest_UnitTest_A2dpDisconnectedEntry_001 end");
}
}  // namespace bluetooth
}  // namespace OHOS
