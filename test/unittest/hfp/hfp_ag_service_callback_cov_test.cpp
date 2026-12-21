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

#include <memory>
#include <string>
#include <vector>

#include "bt_def.h"
#include "bluetooth_audio_manager/bluetooth_audio_manager.h"
#include "bluetooth_connection_manager.h"
#include "bluetooth_errorcode.h"
#include "bluetooth_hw_interface.h"
#include "bluetooth_log.h"
#include "bluetooth_phone_state.h"
#include "bluetooth_state_manager.h"
#include "call_statemachine.h"
#include "hfp_ag_service.h"
#include "hfp_ag_system_interface.h"
#include "mock/hfp_ag_interface_mock.h"
#include "profile_config.h"
#include "profile_service_manager.h"
#include "remote_device_properties.h"
#include "thread_util.h"
#include "btcommon/timer_manager.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::Bluetooth;

namespace {
bool g_interopMatch = false;
int g_voiceCombineState = 0;
bool g_remoteVoiceCombineAbility = false;
bool g_allowHfpAgCallHook = true;
bool g_allowConnectHfpAgScoHook = true;

extern "C" {
bt_status_t HwIfInitMock(BthwifCallbacks *callbacks)
{
    (void)callbacks;
    return BT_STATUS_SUCCESS;
}

bool InteropMatchMock(const uint16_t feature, const STACK::RawAddress &bdAddr)
{
    (void)feature;
    (void)bdAddr;
    return g_interopMatch;
}

void HwEnableHisiPcmMock(bool state)
{
    (void)state;
}

int HwGetLocalVoiceCombineFeatureStateMock()
{
    return g_voiceCombineState;
}

bool HwGetRemoteVoiceCombineAbilityMock(const STACK::RawAddress &addr)
{
    (void)addr;
    return g_remoteVoiceCombineAbility;
}

void HwSetVoiceCombineScenarioEnabledMock(const STACK::RawAddress &addr, const bool isEnabled)
{
    (void)addr;
    (void)isEnabled;
}
}

bthwif_interface_t g_btHwIfMock = {
    .size = sizeof(g_btHwIfMock),
    .Init = HwIfInitMock,
    .interopMatch = InteropMatchMock,
    .hwEnableHisiPcm = HwEnableHisiPcmMock,
    .hwGetLocalVoiceCombineFeatureState = HwGetLocalVoiceCombineFeatureStateMock,
    .hwGetRemoteVoiceCombineAbility = HwGetRemoteVoiceCombineAbilityMock,
    .hwSetVoiceCombineScenarioEnabled = HwSetVoiceCombineScenarioEnabledMock,
};
}

#ifndef BLUETOOTH_WATCH_ENABLE
extern "C" {
bool IsAllowHfpAgCallHook(void)
{
    return g_allowHfpAgCallHook;
}

bool IsAllowConnectHfpAgScoHook(void)
{
    return g_allowConnectHfpAgScoHook;
}
}
#endif

namespace OHOS {
namespace bluetooth {

const std::string CALLBACK_TEST_ADDR = "22:33:44:55:66:77";

/**
 * HFP AG 服务回调驱动夹具。
 *
 * 服务的事件处理走 PostEvent -> DoInHfpThread；把 HFP 线程状态改成
 * NOT_SWITCH_THREAD 后，PostEvent 会在当前线程同步执行，测试即可确定性地
 * 断言回调处理结果，不需要起线程、不需要等待。
 *
 * 注意：NOT_SWITCH_THREAD 下 PostTask 的 delay 参数被忽略，涉及定时器的
 * 用例必须直接调用对应的 TimeOut 方法，不能依赖延迟投递。
 */

class CountingHfpAgObserver : public HfpAgServiceObserver {
public:
    void OnHfpStackChanged(const RawAddress &device, int action) override
    {
        stackChangedCount_++;
    }
    void OnConnectionStateChanged(const RawAddress &device, int state, int cause) override
    {
        connectionStateChangedCount_++;
    }
    int stackChangedCount_ {0};
    int connectionStateChangedCount_ {0};
};

class HfpAgServiceCallbackCovTest : public testing::Test {
public:
    static void SetUpTestCase()
    {}
    static void TearDownTestCase()
    {
        utility::CloseAllTimer();
    }
    void SetUp()
    {
        auto manager = ProfileServiceManager::GetInstance();
        manager->SetProfileService(ADAPTER_BREDR, "HfpAgService");
        service_ = static_cast<HfpAgService *>(manager->GetProfileService("HfpAgService"));
        ASSERT_NE(service_, nullptr);
        ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_HFP, ThreadUtil::NOT_SWITCH_THREAD);
        ASSERT_TRUE(STACK::RawAddress::FromString(CALLBACK_TEST_ADDR, stackAddr_));
        savedHwInterface_ = BluetoothHwInterface::GetInstance()->GetBtHwInterface();
        g_interopMatch = false;
        g_voiceCombineState = 0;
        g_remoteVoiceCombineAbility = false;
        g_allowHfpAgCallHook = true;
        g_allowConnectHfpAgScoHook = true;
    }
    void TearDown()
    {
        if (service_ != nullptr) {
            service_->isShuttingDown_ = false;
            service_->StopDialingTimer();
            StopTimer(service_->voiceRecognitionTimeout_);
            StopTimer(service_->bccBlockTimer_);
            service_->ProcessRemoveStateMachine(CALLBACK_TEST_ADDR);
        }
        g_interopMatch = false;
        g_voiceCombineState = 0;
        g_remoteVoiceCombineAbility = false;
        g_allowHfpAgCallHook = true;
        g_allowConnectHfpAgScoHook = true;
        BluetoothHwInterface::GetInstance()->SetBtHwInterface(savedHwInterface_);
        HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_DISCONNECTED);
        HfpAgSystemInterface::GetInstance().SetActiveCallNumber(0);
        HfpAgSystemInterface::GetInstance().SetHeldCallNumber(0);
        BluetoothAudioManager::GetInstance().profileStatusMap_.Clear();
        BluetoothAudioManager::GetInstance().mAudioManagerRecordMap_.Clear();
        BluetoothConnectionManager::GetInstance()->brLinks_.Clear();
        auto addresses = BluetoothStateManager::GetInstance()->FindRemoteDeviceByHfpConnState<std::string, int>(
            [](const std::string, int &) -> bool { return true; });
        for (const auto &address : addresses) {
            BluetoothStateManager::GetInstance()->EraseRemoteDeviceHfpAgState(address);
        }
        ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_HFP, ThreadUtil::ENABLED);
        delete service_;
        service_ = nullptr;
    }

    void SendConnectState(::bluetooth::headset::bthf_connection_state_t state)
    {
        service_->hfpAgServiceCallback_->ConnectionStateCallback(state, &stackAddr_);
    }

    void SendConnectState(const std::string &address,
        ::bluetooth::headset::bthf_connection_state_t state)
    {
        STACK::RawAddress stackAddr;
        ASSERT_TRUE(STACK::RawAddress::FromString(address, stackAddr));
        service_->hfpAgServiceCallback_->ConnectionStateCallback(state, &stackAddr);
    }

    void SendAudioState(const std::string &address, ::bluetooth::headset::bthf_audio_state_t state)
    {
        STACK::RawAddress stackAddr;
        ASSERT_TRUE(STACK::RawAddress::FromString(address, stackAddr));
        service_->hfpAgServiceCallback_->AudioStateCallback(state, &stackAddr);
    }

    void ConnectAddressToSlc(const std::string &address)
    {
        SendConnectState(address, ::bluetooth::headset::BTHF_CONNECTION_STATE_CONNECTING);
        SendConnectState(address, ::bluetooth::headset::BTHF_CONNECTION_STATE_SLC_CONNECTED);
    }

    void ConnectToSlc()
    {
        SendConnectState(::bluetooth::headset::BTHF_CONNECTION_STATE_CONNECTING);
        SendConnectState(::bluetooth::headset::BTHF_CONNECTION_STATE_SLC_CONNECTED);
    }

    void InjectInterfaceMock()
    {
        service_->bluetoothHfpInterface = &interfaceMock_;
    }

    void InstallHwInterfaceMock()
    {
        BluetoothHwInterface::GetInstance()->SetBtHwInterface(&g_btHwIfMock);
    }

    std::unique_ptr<utility::Timer> CreateTimer()
    {
        return std::make_unique<utility::Timer>([]() {});
    }

    void StopTimer(std::unique_ptr<utility::Timer> &timer)
    {
        if (timer != nullptr) {
            timer->Stop();
            timer = nullptr;
        }
    }

    int GetStateMachineState()
    {
        auto it = service_->stateMachines_.find(CALLBACK_TEST_ADDR);
        if (it == service_->stateMachines_.end() || it->second == nullptr) {
            return -1;
        }
        return it->second->GetStateInt();
    }

    HfpAgService *service_ {nullptr};
    STACK::RawAddress stackAddr_;
    const bthwif_interface_t *savedHwInterface_ {nullptr};
    NiceMock<::bluetooth::headset::HfpAgInterfaceMock> interfaceMock_;
};

/*
 * @tc.number: Hfp_Ag_Service_Callback_ConnectionState_0001
 * @tc.name: ConnectionStateCallback
 * @tc.desc: 连接回调按栈状态同步驱动服务状态机（连接中/已连接/SLC/断开），锁死当前状态映射
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_Callback_ConnectionState_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_Callback_ConnectionState_0001 start");
    ASSERT_NE(service_->hfpAgServiceCallback_, nullptr);

    SendConnectState(::bluetooth::headset::BTHF_CONNECTION_STATE_CONNECTING);
    EXPECT_EQ(GetStateMachineState(), HFP_AG_STATE_CONNECTING);

    SendConnectState(::bluetooth::headset::BTHF_CONNECTION_STATE_SLC_CONNECTED);
    EXPECT_EQ(GetStateMachineState(), HFP_AG_STATE_CONNECTED);

    SendConnectState(::bluetooth::headset::BTHF_CONNECTION_STATE_DISCONNECTING);
    EXPECT_EQ(GetStateMachineState(), HFP_AG_STATE_DISCONNECTING);

    SendConnectState(::bluetooth::headset::BTHF_CONNECTION_STATE_DISCONNECTED);
    auto it = service_->stateMachines_.find(CALLBACK_TEST_ADDR);
    ASSERT_NE(it, service_->stateMachines_.end());
    EXPECT_EQ(it->second, nullptr);
    HILOGI("Hfp_Ag_Service_Callback_ConnectionState_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_Callback_ScoState_0001
 * @tc.name: AudioStateCallback
 * @tc.desc: 先建立 SLC 再驱动 SCO 音频状态机（连接/断开），断言服务侧 SCO 状态
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_Callback_ScoState_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_Callback_ScoState_0001 start");
    ASSERT_NE(service_->hfpAgServiceCallback_, nullptr);
    ConnectToSlc();
    ASSERT_EQ(GetStateMachineState(), HFP_AG_STATE_CONNECTED);

    service_->hfpAgServiceCallback_->AudioStateCallback(
        ::bluetooth::headset::BTHF_AUDIO_STATE_CONNECTING, &stackAddr_);
    service_->hfpAgServiceCallback_->AudioStateCallback(
        ::bluetooth::headset::BTHF_AUDIO_STATE_CONNECTED, &stackAddr_);
    EXPECT_EQ(service_->GetScoState(RawAddress(CALLBACK_TEST_ADDR)), HFP_AG_AUDIO_STATE_CONNECTED);

    service_->hfpAgServiceCallback_->AudioStateCallback(
        ::bluetooth::headset::BTHF_AUDIO_STATE_DISCONNECTING, &stackAddr_);
    service_->hfpAgServiceCallback_->AudioStateCallback(
        ::bluetooth::headset::BTHF_AUDIO_STATE_DISCONNECTED, &stackAddr_);
    EXPECT_EQ(service_->GetScoState(RawAddress(CALLBACK_TEST_ADDR)), HFP_AG_AUDIO_STATE_DISCONNECTED);
    HILOGI("Hfp_Ag_Service_Callback_ScoState_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_Callback_VolumeControl_0001
 * @tc.name: VolumeControlCallback
 * @tc.desc: 音量回调按扬声器/麦克风类型上报，并覆盖栈类型到服务类型的映射
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_Callback_VolumeControl_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_Callback_VolumeControl_0001 start");
    ASSERT_NE(service_->hfpAgServiceCallback_, nullptr);
    SendConnectState(::bluetooth::headset::BTHF_CONNECTION_STATE_CONNECTING);

    EXPECT_EQ(HfpAgService::CovertVolumeControlTypeFromStack(::bluetooth::headset::BTHF_VOLUME_TYPE_SPK),
        HFP_AG_VOLUME_TYPE_SPK);
    EXPECT_EQ(HfpAgService::CovertVolumeControlTypeFromStack(::bluetooth::headset::BTHF_VOLUME_TYPE_MIC),
        HFP_AG_VOLUME_TYPE_MIC);
    service_->hfpAgServiceCallback_->VolumeControlCallback(
        ::bluetooth::headset::BTHF_VOLUME_TYPE_SPK, 7, &stackAddr_);
    service_->hfpAgServiceCallback_->VolumeControlCallback(
        ::bluetooth::headset::BTHF_VOLUME_TYPE_MIC, 3, &stackAddr_);
    HILOGI("Hfp_Ag_Service_Callback_VolumeControl_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_Callback_AtCind_0001
 * @tc.name: AtCindCallback
 * @tc.desc: CIND 请求同步走到 CindResponse 应答
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_Callback_AtCind_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_Callback_AtCind_0001 start");
    ConnectToSlc();
    InjectInterfaceMock();
    EXPECT_CALL(interfaceMock_, CindResponse(_, _, _, _, _, _, _, _)).Times(AtLeast(1));
    service_->hfpAgServiceCallback_->AtCindCallback(&stackAddr_);
    HILOGI("Hfp_Ag_Service_Callback_AtCind_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_Callback_AtCops_0001
 * @tc.name: AtCopsCallback
 * @tc.desc: COPS 请求同步走到 CopsResponse 应答
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_Callback_AtCops_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_Callback_AtCops_0001 start");
    ConnectToSlc();
    InjectInterfaceMock();
    EXPECT_CALL(interfaceMock_, CopsResponse(_, _)).Times(AtLeast(1));
    service_->hfpAgServiceCallback_->AtCopsCallback(&stackAddr_);
    HILOGI("Hfp_Ag_Service_Callback_AtCops_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_Callback_AtCnum_0001
 * @tc.name: AtCnumCallback
 * @tc.desc: CNUM 请求同步走到 AtResponse 应答
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_Callback_AtCnum_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_Callback_AtCnum_0001 start");
    ConnectToSlc();
    InjectInterfaceMock();
    EXPECT_CALL(interfaceMock_, AtResponse(_, _, _)).Times(AtLeast(1));
    service_->hfpAgServiceCallback_->AtCnumCallback(&stackAddr_);
    HILOGI("Hfp_Ag_Service_Callback_AtCnum_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_Callback_AtChld_0001
 * @tc.name: AtChldCallback
 * @tc.desc: CHLD 请求同步走到 AtResponse 应答
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_Callback_AtChld_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_Callback_AtChld_0001 start");
    ConnectToSlc();
    InjectInterfaceMock();
    EXPECT_CALL(interfaceMock_, AtResponse(_, _, _)).Times(AtLeast(1));
    service_->hfpAgServiceCallback_->AtChldCallback(::bluetooth::headset::BTHF_CHLD_TYPE_RELEASEHELD, &stackAddr_);
    HILOGI("Hfp_Ag_Service_Callback_AtChld_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_Callback_UnknownAt_0001
 * @tc.name: UnknownAtCallback
 * @tc.desc: 未知 AT 命令同步走到错误应答
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_Callback_UnknownAt_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_Callback_UnknownAt_0001 start");
    ConnectToSlc();
    InjectInterfaceMock();
    EXPECT_CALL(interfaceMock_, AtResponse(_, _, _)).Times(AtLeast(1));
    char atString[] = "+UNKNOWN";
    service_->hfpAgServiceCallback_->UnknownAtCallback(atString, &stackAddr_);
    HILOGI("Hfp_Ag_Service_Callback_UnknownAt_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_Callback_ConverterMapping_0001
 * @tc.name: CovertNoiseReductionFromStack
 * @tc.desc: 噪声抑制/WBS/VR 栈类型到服务类型的映射
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_Callback_ConverterMapping_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_Callback_ConverterMapping_0001 start");
    EXPECT_TRUE(HfpAgService::CovertNoiseReductionFromStack(::bluetooth::headset::BTHF_NREC_START));
    EXPECT_FALSE(HfpAgService::CovertNoiseReductionFromStack(::bluetooth::headset::BTHF_NREC_STOP));
    EXPECT_EQ(HfpAgService::ConvetWbsConfigFromStack(::bluetooth::headset::BTHF_WBS_NO), HFP_AG_WBS_NO);
    EXPECT_EQ(HfpAgService::ConvetWbsConfigFromStack(::bluetooth::headset::BTHF_WBS_YES), HFP_AG_WBS_YES);
    EXPECT_EQ(HfpAgService::ConvetWbsConfigFromStack(::bluetooth::headset::BTHF_WBS_SUPER), HFP_AG_SWB_YES);
    EXPECT_EQ(HfpAgService::CovertVRStateFromStack(::bluetooth::headset::BTHF_VR_STATE_STOPPED),
        HFP_AG_HF_VR_ClOSED);
    EXPECT_EQ(HfpAgService::CovertVRStateFromStack(::bluetooth::headset::BTHF_VR_STATE_STARTED),
        HFP_AG_HF_VR_OPENED);
    HILOGI("Hfp_Ag_Service_Callback_ConverterMapping_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_Callback_AnswerCall_0001
 * @tc.name: AnswerCallCallback
 * @tc.desc: 接听回调通过观察者上报 HFP 栈变化
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_Callback_AnswerCall_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_Callback_AnswerCall_0001 start");
    ConnectToSlc();
    CountingHfpAgObserver observer;
    service_->RegisterObserver(observer);
    service_->hfpAgServiceCallback_->AnswerCallCallback(&stackAddr_);
    EXPECT_GE(observer.stackChangedCount_, 1);
    service_->DeregisterObserver(observer);
    HILOGI("Hfp_Ag_Service_Callback_AnswerCall_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_Callback_VoiceRecognition_0001
 * @tc.name: VoiceRecognitionCallback
 * @tc.desc: VR 开启/关闭在非活跃设备上同步走错误应答
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_Callback_VoiceRecognition_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_Callback_VoiceRecognition_0001 start");
    ConnectToSlc();
    InjectInterfaceMock();
    EXPECT_CALL(interfaceMock_, AtResponse(_, _, _)).Times(AtLeast(2));
    service_->hfpAgServiceCallback_->VoiceRecognitionCallback(
        ::bluetooth::headset::BTHF_VR_STATE_STARTED, &stackAddr_);
    service_->hfpAgServiceCallback_->VoiceRecognitionCallback(
        ::bluetooth::headset::BTHF_VR_STATE_STOPPED, &stackAddr_);
    EXPECT_FALSE(service_->isVrOpened_);
    HILOGI("Hfp_Ag_Service_Callback_VoiceRecognition_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_Callback_CoverageType_0001
 * @tc.name: 覆盖型回调
 * @tc.desc: 噪声抑制/WBS/BIEV/挂断/DTMF/BIA/BIND 无进程内 oracle，此处只保证事件同步处理不崩溃
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_Callback_CoverageType_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_Callback_CoverageType_0001 start");
    ConnectToSlc();
    InjectInterfaceMock();
    service_->hfpAgServiceCallback_->NoiseReductionCallback(
        ::bluetooth::headset::BTHF_NREC_START, &stackAddr_);
    service_->hfpAgServiceCallback_->NoiseReductionCallback(
        ::bluetooth::headset::BTHF_NREC_STOP, &stackAddr_);
    service_->hfpAgServiceCallback_->WbsCallback(::bluetooth::headset::BTHF_WBS_NO, &stackAddr_);
    service_->hfpAgServiceCallback_->WbsCallback(::bluetooth::headset::BTHF_WBS_YES, &stackAddr_);
    service_->hfpAgServiceCallback_->WbsCallback(::bluetooth::headset::BTHF_WBS_SUPER, &stackAddr_);
    service_->hfpAgServiceCallback_->AtBievCallback(
        ::bluetooth::headset::BTHF_HF_IND_ENHANCED_DRIVER_SAFETY, 1, &stackAddr_);
    service_->hfpAgServiceCallback_->HangupCallCallback(&stackAddr_);
    service_->hfpAgServiceCallback_->DtmfCmdCallback('1', &stackAddr_);
    service_->hfpAgServiceCallback_->AtBiaCallback(true, true, true, true, &stackAddr_);
    char bindString[] = "1,1,2,3";
    service_->hfpAgServiceCallback_->AtBindCallback(bindString, &stackAddr_);
    EXPECT_EQ(service_->stateMachines_.count(CALLBACK_TEST_ADDR), 1u);
    HILOGI("Hfp_Ag_Service_Callback_CoverageType_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_NonCallback_ShutDownDone_0001
 * @tc.name: ShutDownDone
 * @tc.desc: 全部断开时清理状态机与标志；仍有连接时提前返回保留状态机
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_NonCallback_ShutDownDone_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_NonCallback_ShutDownDone_0001 start");
    ConnectToSlc();
    ASSERT_EQ(GetStateMachineState(), HFP_AG_STATE_CONNECTED);
    service_->isStarted_ = true;
    service_->isShuttingDown_ = true;
    service_->ShutDownDone(false);
    EXPECT_EQ(GetStateMachineState(), HFP_AG_STATE_CONNECTED);
    EXPECT_TRUE(service_->isStarted_);

    service_->ShutDownDone(true);
    EXPECT_TRUE(service_->stateMachines_.empty());
    EXPECT_FALSE(service_->isStarted_);
    EXPECT_FALSE(service_->isShuttingDown_);
    HILOGI("Hfp_Ag_Service_NonCallback_ShutDownDone_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_NonCallback_ScoStateChanged_0001
 * @tc.name: ScoStateChanged
 * @tc.desc: SCO 断开允许再次连接，SCO 连接中禁止
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_NonCallback_ScoStateChanged_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_NonCallback_ScoStateChanged_0001 start");
    ConnectToSlc();
    service_->ScoStateChanged(CALLBACK_TEST_ADDR, HFP_AG_AUDIO_STATE_DISCONNECTED);
    EXPECT_TRUE(service_->isAllowConnectSco_);

    service_->ScoStateChanged(CALLBACK_TEST_ADDR, HFP_AG_AUDIO_STATE_CONNECTING);
    EXPECT_FALSE(service_->isAllowConnectSco_);
    HILOGI("Hfp_Ag_Service_NonCallback_ScoStateChanged_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_NonCallback_ActiveDevice_0002
 * @tc.name: SetActiveDevice
 * @tc.desc: 注入接口 mock 后，已连接设备可设为活跃设备并被清空
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_NonCallback_ActiveDevice_0002, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_NonCallback_ActiveDevice_0002 start");
    ConnectToSlc();
    InjectInterfaceMock();
    EXPECT_CALL(interfaceMock_, SetActiveDevice(_)).Times(AtLeast(1));
    EXPECT_TRUE(service_->SetActiveDevice(RawAddress(CALLBACK_TEST_ADDR)));
    EXPECT_EQ(service_->GetActiveDevice(), CALLBACK_TEST_ADDR);
    EXPECT_TRUE(service_->SetActiveDevice(RawAddress(HfpAgService::NULL_ADDRESS)));
    EXPECT_EQ(service_->GetActiveDevice(), "");
    HILOGI("Hfp_Ag_Service_NonCallback_ActiveDevice_0002 end");
}

/*
 * @tc.number: Hfp_Ag_Service_NonCallback_Connect_0001
 * @tc.name: Connect
 * @tc.desc: 已连接设备再次发起连接被拒绝
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_NonCallback_Connect_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_NonCallback_Connect_0001 start");
    ConnectToSlc();
    EXPECT_EQ(service_->Connect(RawAddress(CALLBACK_TEST_ADDR)), BT_ERR_INTERNAL_ERROR);
    HILOGI("Hfp_Ag_Service_NonCallback_Connect_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_NonCallback_CheckAndResumeSco_0001
 * @tc.name: CheckAndResumeSco
 * @tc.desc: 非单路 IDLE 通话不进入恢复流程；进入后 HFP 未使能则清空恢复设备
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_NonCallback_CheckAndResumeSco_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_NonCallback_CheckAndResumeSco_0001 start");
    service_->SetResumeDevice(CALLBACK_TEST_ADDR);
    service_->CheckAndResumeSco(0, 0, HFP_AG_CALL_STATE_IDLE);
    EXPECT_EQ(service_->GetResumeDevice(), CALLBACK_TEST_ADDR);

    service_->CheckAndResumeSco(1, 0, HFP_AG_CALL_STATE_IDLE);
    EXPECT_EQ(service_->GetResumeDevice(), HfpAgService::NULL_ADDRESS);
    HILOGI("Hfp_Ag_Service_NonCallback_CheckAndResumeSco_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_NonCallback_AtClccVirtual_0001
 * @tc.name: AtClccCallback
 * @tc.desc: 虚拟通话下 CLCC 请求同步返回两条 ClccResponse（通话项 + 0 号结束项）
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_NonCallback_AtClccVirtual_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_NonCallback_AtClccVirtual_0001 start");
    ConnectToSlc();
    InjectInterfaceMock();
    service_->callStateMachine_ = std::make_unique<CallStateMachine>(CALLBACK_TEST_ADDR);
    service_->isVirtualCallStarted_ = true;
    service_->activeAddr_ = CALLBACK_TEST_ADDR;
    EXPECT_CALL(interfaceMock_, ClccResponse(_, _, _, _, _, _, _, _)).Times(AtLeast(2));
    service_->hfpAgServiceCallback_->AtClccCallback(&stackAddr_);
    service_->isVirtualCallStarted_ = false;
    service_->callStateMachine_ = nullptr;
    HILOGI("Hfp_Ag_Service_NonCallback_AtClccVirtual_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_NonCallback_ConnectStrategy_0002
 * @tc.name: SetConnectStrategy
 * @tc.desc: ProfileConfig 可加载时，允许策略可写入并读回（不改持久化为禁止，避免污染后续用例）
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_NonCallback_ConnectStrategy_0002, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_NonCallback_ConnectStrategy_0002 start");
    auto config = ProfileConfig::GetInstance();
    ASSERT_NE(config, nullptr);
    if (!config->Load()) {
        GTEST_SKIP() << "profile config is not loadable on this device";
    }
    std::shared_ptr<BluetoothDevice> device =
        RemoteDeviceProperties::GetInstance()->FindRemoteDevice(RawAddress(CALLBACK_TEST_ADDR));
    ASSERT_NE(device, nullptr);
    device->SetPairedStatus(3);

    const int allowed = static_cast<int>(BTStrategyType::CONNECTION_ALLOWED);
    (void)service_->SetConnectStrategy(RawAddress(CALLBACK_TEST_ADDR), allowed);
    EXPECT_EQ(service_->GetConnectStrategy(RawAddress(CALLBACK_TEST_ADDR)), allowed);
    HILOGI("Hfp_Ag_Service_NonCallback_ConnectStrategy_0002 end");
}

/*
 * @tc.number: Hfp_Ag_Service_NonCallback_PhoneStateChanged_0001
 * @tc.name: PhoneStateChanged
 * @tc.desc: 单路 IDLE 通话状态同步处理不崩溃，且不启动虚拟通话
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_NonCallback_PhoneStateChanged_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_NonCallback_PhoneStateChanged_0001 start");
    ConnectToSlc();
    Bluetooth::BluetoothPhoneState phoneState;
    phoneState.SetActiveNum(1);
    phoneState.SetHeldNum(0);
    phoneState.SetCallState(HFP_AG_CALL_STATE_IDLE);
    phoneState.SetNumber("");
    service_->PhoneStateChanged(phoneState);
    EXPECT_FALSE(service_->isVirtualCallStarted_);
    EXPECT_EQ(service_->GetVirtualCallActiveNum(), 0);
    HILOGI("Hfp_Ag_Service_NonCallback_PhoneStateChanged_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_Lifecycle_StartUpShutDown_0001
 * @tc.name: StartUpAndShutDownLifecycle
 * @tc.desc: 已启动时重复启动直接返回；关闭时按是否仍有 HFP 设备走不同的收尾路径
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_Lifecycle_StartUpShutDown_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_Lifecycle_StartUpShutDown_0001 start");
    service_->isStarted_ = true;
    service_->StartUp();
    EXPECT_TRUE(service_->isStarted_);

    service_->ShutDown();
    EXPECT_FALSE(service_->isStarted_);
    EXPECT_FALSE(service_->isShuttingDown_);

    const std::string peerAddr = "A1:B2:C3:D4:E5:01";
    auto device = RemoteDeviceProperties::GetInstance()->FindRemoteDevice(RawAddress(peerAddr));
    ASSERT_NE(device, nullptr);
    BluetoothStateManager::GetInstance()->SetRemoteDeviceHfpAgState(peerAddr, HFP_AG_STATE_CONNECTING);
    service_->isStarted_ = true;
    service_->ShutDown();
    EXPECT_TRUE(service_->isStarted_);
    EXPECT_TRUE(service_->isShuttingDown_);
    service_->isStarted_ = false;
    service_->isShuttingDown_ = false;
    HILOGI("Hfp_Ag_Service_Lifecycle_StartUpShutDown_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_Lifecycle_ShutDownDoneCleanup_0001
 * @tc.name: ShutDownDoneTimerAndInterfaceCleanup
 * @tc.desc: 关闭收尾会停止语音识别与 BCC 定时器、清理底层接口，并清理完成态标志
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_Lifecycle_ShutDownDoneCleanup_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_Lifecycle_ShutDownDoneCleanup_0001 start");
    service_->HandleBccBlockTimer(true);
    service_->HandleBccBlockTimer(false);
    EXPECT_EQ(service_->bccBlockTimer_, nullptr);
    service_->HandleBccBlockTimer(true);
    service_->BccBlockTimerTimeout();
    EXPECT_FALSE(service_->IsBccBlockTimerActive());

    service_->isShuttingDown_ = true;
    service_->voiceRecognitionTimeout_ = CreateTimer();
    service_->bccBlockTimer_ = CreateTimer();
    service_->bluetoothHfpInterface = &interfaceMock_;
    EXPECT_CALL(interfaceMock_, Cleanup()).Times(1);
    service_->ProcessRemoveStateMachine(CALLBACK_TEST_ADDR);
    EXPECT_EQ(service_->voiceRecognitionTimeout_, nullptr);
    EXPECT_EQ(service_->bccBlockTimer_, nullptr);
    EXPECT_EQ(service_->bluetoothHfpInterface, nullptr);
    EXPECT_FALSE(service_->isShuttingDown_);
    HILOGI("Hfp_Ag_Service_Lifecycle_ShutDownDoneCleanup_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_StateQueries_0001
 * @tc.name: GetDevicePreState
 * @tc.desc: 状态机缺失、为空和处于连接中/已连接时，设备前态映射分别返回对应连接状态
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_StateQueries_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_StateQueries_0001 start");
    const std::string peerAddr = "A1:B2:C3:D4:E5:02";
    EXPECT_EQ(service_->GetDevicePreState(RawAddress(peerAddr)), static_cast<int>(BTConnectState::DISCONNECTED));
    service_->stateMachines_[peerAddr] = nullptr;
    EXPECT_EQ(service_->GetDevicePreState(RawAddress(peerAddr)), static_cast<int>(BTConnectState::DISCONNECTED));
    SendConnectState(peerAddr, ::bluetooth::headset::BTHF_CONNECTION_STATE_CONNECTING);
    EXPECT_EQ(service_->GetDevicePreState(RawAddress(peerAddr)), static_cast<int>(BTConnectState::CONNECTING));
    SendConnectState(peerAddr, ::bluetooth::headset::BTHF_CONNECTION_STATE_SLC_CONNECTED);
    EXPECT_EQ(service_->GetDevicePreState(RawAddress(peerAddr)), static_cast<int>(BTConnectState::CONNECTED));
    HILOGI("Hfp_Ag_Service_StateQueries_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_ProcessEvent_Interface_0001
 * @tc.name: DefaultEventAndInterfaceQueries
 * @tc.desc: 未匹配事件进入默认处理；语音识别能力查询、AT 下发和 BCC 回调按接口结果同步执行
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_ProcessEvent_Interface_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_ProcessEvent_Interface_0001 start");
    const std::string peerAddr = "A1:B2:C3:D4:E5:03";
    InjectInterfaceMock();
    bool isSupported = true;
    EXPECT_CALL(interfaceMock_, isVoiceRecognitionSupported(_))
        .WillOnce(Return(BT_STATUS_FAIL))
        .WillOnce(Return(BT_STATUS_SUCCESS));
    EXPECT_EQ(service_->IsVoiceRecognitionSupported(RawAddress(peerAddr), isSupported), BT_NO_ERROR);
    EXPECT_FALSE(isSupported);
    EXPECT_EQ(service_->IsVoiceRecognitionSupported(RawAddress(peerAddr), isSupported), BT_NO_ERROR);
    EXPECT_TRUE(isSupported);

    service_->activeAddr_ = peerAddr;
    service_->SendAtCmdByTopApptype(APP_CATEGORY_MUSIC);
    service_->stateMachines_[peerAddr] = nullptr;
    service_->SendAtCmdByTopApptype(APP_CATEGORY_MUSIC);
    service_->stateMachines_[peerAddr] = std::make_unique<HfpAgStateMachine>(peerAddr);
    service_->stateMachines_[peerAddr]->Init();
    service_->SendAtCmdByTopApptype(APP_CATEGORY_MUSIC);

    HfpAgMessage defaultEvent(HFP_AG_CONNECT_AUDIO_EVT);
    service_->ProcessEvent(defaultEvent);
    service_->voiceRecognitionTimeout_ = CreateTimer();
    HfpAgMessage timeoutEvent(HFP_AG_VOICE_RECOGNITION_TIME_OUT_EVT);
    service_->ProcessVoiceRecognitionTimeOut(timeoutEvent);
    EXPECT_EQ(service_->voiceRecognitionTimeout_, nullptr);
#ifdef BLUETOOTH_SCO_NORMALIZED_FEATURE_ENABLE
    service_->hfpAgServiceCallback_->AtBccCallback(&stackAddr_);
#endif
    HILOGI("Hfp_Ag_Service_ProcessEvent_Interface_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_ActiveDevice_0001
 * @tc.name: ActiveDeviceAndRinging
 * @tc.desc: 未连接设备不能设为活跃设备；活跃设备切换依次遇到接口失败、VR 关闭、响铃与恢复设备清理
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_ActiveDevice_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_ActiveDevice_0001 start");
    const std::string peerAddr = "A1:B2:C3:D4:E5:04";
    EXPECT_FALSE(service_->SetActiveDevice(RawAddress(peerAddr)));
    ConnectAddressToSlc(peerAddr);
    EXPECT_FALSE(service_->SetActiveDevice(RawAddress(peerAddr)));

    InjectInterfaceMock();
    EXPECT_CALL(interfaceMock_, SetActiveDevice(_)).Times(AtLeast(1));
    service_->isVrOpened_ = true;
    EXPECT_TRUE(service_->SetActiveDevice(RawAddress(peerAddr)));
    EXPECT_EQ(service_->GetActiveDevice(), peerAddr);
    EXPECT_TRUE(service_->SetActiveDevice(RawAddress(service_->NULL_ADDRESS)));

    InstallHwInterfaceMock();
    HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_INCOMING);
    g_interopMatch = false;
    EXPECT_TRUE(service_->SetActiveDevice(RawAddress(peerAddr)));
    EXPECT_TRUE(service_->SetActiveDevice(RawAddress(service_->NULL_ADDRESS)));
    g_interopMatch = true;
    EXPECT_TRUE(service_->SetActiveDevice(RawAddress(peerAddr)));
    EXPECT_TRUE(service_->SetActiveDevice(RawAddress(service_->NULL_ADDRESS)));
    HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_DISCONNECTED);

    service_->SetResumeDevice(peerAddr);
    service_->BluetoothNotifyHfpStackChanged(
        static_cast<int>(UpdateOutputStackAction::ACTION_DISABLE_FROM_REMOTE), RawAddress(peerAddr));
    EXPECT_EQ(service_->GetResumeDevice(), "");
    service_->SetResumeDevice(CALLBACK_TEST_ADDR);
    service_->BluetoothNotifyHfpStackChanged(
        static_cast<int>(UpdateOutputStackAction::ACTION_DISABLE_FROM_REMOTE), RawAddress(peerAddr));
    EXPECT_EQ(service_->GetResumeDevice(), CALLBACK_TEST_ADDR);
    HILOGI("Hfp_Ag_Service_ActiveDevice_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_ScoState_0001
 * @tc.name: ScoStateAndAudioConnected
 * @tc.desc: 活跃设备进入音频连接态时更新语音合并能力；音频已连接时拒绝再次建链和虚拟通话
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_ScoState_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_ScoState_0001 start");
    const std::string peerAddr = "A1:B2:C3:D4:E5:05";
    InstallHwInterfaceMock();
    ConnectAddressToSlc(peerAddr);
    service_->activeAddr_ = peerAddr;
    service_->ScoStateChanged(peerAddr, HFP_AG_AUDIO_STATE_CONNECTING);
    EXPECT_FALSE(service_->isAllowConnectSco_);

    BluetoothStateManager::GetInstance()->SetRemoteDeviceHfpAgState(peerAddr, HFP_AG_AUDIO_STATE_CONNECTED);
    EXPECT_FALSE(service_->ConnectSco());
    EXPECT_EQ(service_->IsAcceptVirtualCall(), BT_ERR_SCO_HAS_BEEN_CONNECTED);
    HILOGI("Hfp_Ag_Service_ScoState_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_VirtualCall_0001
 * @tc.name: VirtualCallAndCellularCall
 * @tc.desc: 虚拟通话开启/停止分别走延时与直连分支；虚拟通话存在时蜂窝接通先停虚拟通话
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_VirtualCall_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_VirtualCall_0001 start");
    const std::string peerAddr = "A1:B2:C3:D4:E5:06";
    const std::string audioAddr = "A1:B2:C3:D4:E5:07";
    service_->activeAddr_ = peerAddr;
    InstallHwInterfaceMock();
    auto stateManager = BluetoothStateManager::GetInstance();
    stateManager->SetRemoteDeviceHfpAgState(peerAddr, HFP_AG_STATE_CONNECTED);
    g_interopMatch = false;
    EXPECT_EQ(service_->StartVirtualCallSco(), BT_NO_ERROR);
    EXPECT_TRUE(service_->isVirtualCallStarted_);
    EXPECT_EQ(service_->StopVirtualCallSco(), BT_NO_ERROR);
    g_interopMatch = true;
    EXPECT_EQ(service_->StartVirtualCallSco(), BT_NO_ERROR);
    service_->ClearCallStateMachine();
    EXPECT_EQ(service_->callStateMachine_, nullptr);

    stateManager->SetRemoteDeviceHfpAgState(audioAddr, HFP_AG_AUDIO_STATE_CONNECTED);
    service_->isVirtualCallStarted_ = true;
    service_->isAllowConnectSco_ = true;
    EXPECT_EQ(service_->StartCellularCallSco(), BT_NO_ERROR);
    EXPECT_FALSE(service_->isVirtualCallStarted_);
    g_interopMatch = false;
    EXPECT_EQ(service_->StartCellularCallSco(), BT_NO_ERROR);
    HILOGI("Hfp_Ag_Service_VirtualCall_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_CloseVoiceRecognitionByHf_0001
 * @tc.name: CloseVoiceRecognitionByHf
 * @tc.desc: 远端关闭语音识别处理关闭中定时器、已打开但断音频失败及正常断音频三条路径
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_CloseVoiceRecognitionByHf_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_CloseVoiceRecognitionByHf_0001 start");
    const std::string peerAddr = "A1:B2:C3:D4:E5:08";
    service_->activeAddr_ = peerAddr;
    service_->voiceRecognitionTimeout_ = CreateTimer();
    EXPECT_TRUE(service_->CloseVoiceRecognitionByHf(peerAddr));
    EXPECT_EQ(service_->voiceRecognitionTimeout_, nullptr);

    service_->isVrOpened_ = true;
    EXPECT_FALSE(service_->CloseVoiceRecognitionByHf(peerAddr));
    BluetoothStateManager::GetInstance()->SetRemoteDeviceHfpAgState(peerAddr, HFP_AG_STATE_CONNECTED);
    service_->isVrOpened_ = true;
    EXPECT_TRUE(service_->CloseVoiceRecognitionByHf(peerAddr));
    EXPECT_FALSE(service_->isVrOpened_);
    HILOGI("Hfp_Ag_Service_CloseVoiceRecognitionByHf_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_ConnectStrategy_0001
 * @tc.name: ConnectStrategyAndLinkGuard
 * @tc.desc: 允许/禁止策略下设备各连接状态的处理分支；拒绝连接回调走底层断链；ACL 满时连接直接拒绝
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_ConnectStrategy_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_ConnectStrategy_0001 start");
    auto config = ProfileConfig::GetInstance();
    ASSERT_NE(config, nullptr);
    if (!config->Load()) {
        GTEST_SKIP() << "profile config is not loadable on this device";
    }
    const std::string peerAddr = "A1:B2:C3:D4:E5:09";
    auto device = RemoteDeviceProperties::GetInstance()->FindRemoteDevice(RawAddress(peerAddr));
    ASSERT_NE(device, nullptr);
    device->SetPairedStatus(PAIR_PAIRED);
    const int allowed = static_cast<int>(BTStrategyType::CONNECTION_ALLOWED);
    const int forbidden = static_cast<int>(BTStrategyType::CONNECTION_FORBIDDEN);
    EXPECT_EQ(service_->SetConnectStrategy(RawAddress(peerAddr), allowed), BT_NO_ERROR);
    BluetoothStateManager::GetInstance()->SetRemoteDeviceHfpAgState(peerAddr, HFP_AG_STATE_CONNECTED);
    EXPECT_EQ(service_->SetConnectStrategy(RawAddress(peerAddr), allowed), BT_NO_ERROR);
    EXPECT_EQ(service_->SetConnectStrategy(RawAddress(peerAddr), forbidden), BT_NO_ERROR);
    BluetoothStateManager::GetInstance()->SetRemoteDeviceHfpAgState(peerAddr, HFP_AG_STATE_DISCONNECTING);
    EXPECT_EQ(service_->SetConnectStrategy(RawAddress(peerAddr), forbidden), BT_NO_ERROR);
    BluetoothStateManager::GetInstance()->SetRemoteDeviceHfpAgState(peerAddr, HFP_AG_STATE_DISCONNECTED);
    EXPECT_EQ(service_->SetConnectStrategy(RawAddress(peerAddr), forbidden), BT_NO_ERROR);
    InjectInterfaceMock();
    EXPECT_CALL(interfaceMock_, Disconnect(_)).Times(AtLeast(1));
    service_->ConnectionStateCallbackInner(RawAddress(peerAddr), HFP_AG_STATE_CONNECTING);
    EXPECT_EQ(service_->SetConnectStrategy(RawAddress(peerAddr), allowed), BT_NO_ERROR);

    auto connectionManager = BluetoothConnectionManager::GetInstance();
    const std::vector<std::string> linkAddrs = {
        "B0:11:22:33:44:01", "B0:11:22:33:44:02", "B0:11:22:33:44:03",
        "B0:11:22:33:44:04", "B0:11:22:33:44:05", "B0:11:22:33:44:06"};
    for (const auto &linkAddr : linkAddrs) {
        auto linkDevice = RemoteDeviceProperties::GetInstance()->FindRemoteDevice(RawAddress(linkAddr));
        ASSERT_NE(linkDevice, nullptr);
        linkDevice->SetPairedStatus(PAIR_PAIRED);
        connectionManager->brLinks_.Push(linkAddr);
    }
    EXPECT_EQ(service_->Connect(RawAddress("A1:B2:C3:D4:E5:0A")), BT_ERR_MAX_CONNECTION);
    connectionManager->brLinks_.Clear();
    HILOGI("Hfp_Ag_Service_ConnectStrategy_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_NotifyProfileState_0001
 * @tc.name: NotifyProfileState
 * @tc.desc: 未查到 profile 状态时直接返回；查到 HFP 关闭状态时通知栈关闭输出，开启状态不上报
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_NotifyProfileState_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_NotifyProfileState_0001 start");
    const std::string peerAddr = "A1:B2:C3:D4:E5:0B";
    constexpr uint8_t a2dpEnableState = 1;
    constexpr int expectedStackChangedCount = 1;
    CountingHfpAgObserver observer;
    service_->RegisterObserver(observer);
    auto &audioManager = BluetoothAudioManager::GetInstance();
    service_->NotifyProfileState(RawAddress(peerAddr));
    EXPECT_EQ(observer.stackChangedCount_, 0);
    audioManager.SetProfileStatus(peerAddr, a2dpEnableState, HFP_STATUS_DISABLE);
    service_->NotifyProfileState(RawAddress(peerAddr));
    EXPECT_EQ(observer.stackChangedCount_, expectedStackChangedCount);
    audioManager.SetProfileStatus(peerAddr, a2dpEnableState, HFP_STATUS_ENABLE);
    service_->NotifyProfileState(RawAddress(peerAddr));
    EXPECT_EQ(observer.stackChangedCount_, expectedStackChangedCount);
    audioManager.profileStatusMap_.Erase(peerAddr);
    service_->DeregisterObserver(observer);
    HILOGI("Hfp_Ag_Service_NotifyProfileState_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_SendBsirAndVirtualDevice_0001
 * @tc.name: SendBsirAndVirtualDevice
 * @tc.desc: 多设备连接时按活跃设备下发带内铃声；剩余设备与虚拟设备增删按状态处理
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_SendBsirAndVirtualDevice_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_SendBsirAndVirtualDevice_0001 start");
    const std::string firstAddr = "A1:B2:C3:D4:E5:0D";
    const std::string secondAddr = "A1:B2:C3:D4:E5:0E";
    auto stateManager = BluetoothStateManager::GetInstance();
    stateManager->SetRemoteDeviceHfpAgState(firstAddr, HFP_AG_STATE_CONNECTED);
    stateManager->SetRemoteDeviceHfpAgState(secondAddr, HFP_AG_STATE_CONNECTED);
    service_->activeAddr_ = firstAddr;
    service_->SendBsirValue();
    service_->SendBsirToLastRemainingDevice();
    stateManager->EraseRemoteDeviceHfpAgState(secondAddr);
    service_->SendBsirToLastRemainingDevice();
    stateManager->EraseRemoteDeviceHfpAgState(firstAddr);
    service_->SendBsirToLastRemainingDevice();
    service_->UpdateVirtualDevice(VIRTUAL_DEVICE_ADD, firstAddr);
    EXPECT_TRUE(service_->virtualDevices_.IsExist(firstAddr));
    service_->UpdateVirtualDevice(VIRTUAL_DEVICE_ADD, firstAddr);
    EXPECT_TRUE(service_->virtualDevices_.IsExist(firstAddr));
    service_->UpdateVirtualDevice(VIRTUAL_DEVICE_REMOVE, firstAddr);
    EXPECT_FALSE(service_->virtualDevices_.IsExist(firstAddr));
    service_->UpdateVirtualDevice(VIRTUAL_DEVICE_REMOVE, firstAddr);
    EXPECT_FALSE(service_->virtualDevices_.IsExist(firstAddr));
    HILOGI("Hfp_Ag_Service_SendBsirAndVirtualDevice_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_PhoneStateChanged_0001
 * @tc.name: PhoneStateChangedAndA2dpState
 * @tc.desc: HFP 通话开关、带内铃声、拨号定时器与 A2DP 挂起/恢复按通话状态分支处理
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_PhoneStateChanged_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_PhoneStateChanged_0001 start");
    InstallHwInterfaceMock();
    Bluetooth::BluetoothPhoneState phoneState;
    phoneState.SetCallState(HFP_AG_CALL_STATE_INCOMING);
    g_allowHfpAgCallHook = false;
    service_->PhoneStateChanged(phoneState);
    g_allowHfpAgCallHook = true;
    g_interopMatch = true;
    service_->PhoneStateChanged(phoneState);
    g_interopMatch = false;
    service_->PhoneStateChanged(phoneState);

    Bluetooth::BluetoothPhoneState activeState;
    activeState.SetCallState(HFP_AG_CALL_STATE_ACTIVE);
    service_->dialingOutTimeout_ = CreateTimer();
    service_->PhoneStateChanged(activeState);
    EXPECT_EQ(service_->dialingOutTimeout_, nullptr);
    Bluetooth::BluetoothPhoneState dialingState;
    dialingState.SetCallState(HFP_AG_CALL_STATE_DIALING);
    service_->dialingOutTimeout_ = CreateTimer();
    service_->PhoneStateChanged(dialingState);
    EXPECT_EQ(service_->dialingOutTimeout_, nullptr);
    Bluetooth::BluetoothPhoneState idleState;
    idleState.SetCallState(HFP_AG_CALL_STATE_IDLE);
    service_->dialingOutTimeout_ = CreateTimer();
    service_->PhoneStateChanged(idleState);
    EXPECT_EQ(service_->dialingOutTimeout_, nullptr);

    HfpAgSystemInterface::GetInstance().SetActiveCallNumber(1);
    HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_ACTIVE);
    service_->HandleA2dpStateAfterCall(HFP_AG_CALL_STATE_ACTIVE, false);
    service_->HandleA2dpStateAfterCall(HFP_AG_CALL_STATE_ACTIVE, true);
    service_->HandleA2dpStateAfterCall(HFP_AG_CALL_STATE_DISCONNECTED, false);
    service_->HandleA2dpStateAfterCall(HFP_AG_CALL_STATE_DISCONNECTING, false);
    HfpAgSystemInterface::GetInstance().SetActiveCallNumber(0);
    HfpAgSystemInterface::GetInstance().SetCallState(HFP_AG_CALL_STATE_IDLE);
    service_->HandleA2dpStateAfterCall(HFP_AG_CALL_STATE_IDLE, false);

    g_allowConnectHfpAgScoHook = false;
    EXPECT_TRUE(service_->IsNoNeedConnectSco());
    g_allowConnectHfpAgScoHook = true;
    EXPECT_FALSE(service_->IsNoNeedConnectSco());
    HILOGI("Hfp_Ag_Service_PhoneStateChanged_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_NotifyConnStateChanged_0001
 * @tc.name: NotifyConnStateChangedInnerRetry
 * @tc.desc: 连接状态通知处理状态机缺失、为空与不回连；状态机可回连且前态匹配时投递重连事件
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_NotifyConnStateChanged_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_NotifyConnStateChanged_0001 start");
    const std::string peerAddr = "A1:B2:C3:D4:E5:0F";
    constexpr int expectedConnStateChangedCount = 5;
    auto device = RemoteDeviceProperties::GetInstance()->FindRemoteDevice(RawAddress(peerAddr));
    ASSERT_NE(device, nullptr);
    CountingHfpAgObserver observer;
    service_->RegisterObserver(observer);
    service_->NotifyConnStateChangedInner(
        RawAddress(peerAddr), static_cast<int>(BTConnectState::DISCONNECTED), 0);
    service_->stateMachines_[peerAddr] = nullptr;
    service_->NotifyConnStateChangedInner(
        RawAddress(peerAddr), static_cast<int>(BTConnectState::DISCONNECTED), 0);
    service_->stateMachines_[peerAddr] = std::make_unique<HfpAgStateMachine>(peerAddr);
    service_->stateMachines_[peerAddr]->Init();
    service_->NotifyConnStateChangedInner(
        RawAddress(peerAddr), static_cast<int>(BTConnectState::DISCONNECTED), 0);

    SendConnectState(peerAddr, ::bluetooth::headset::BTHF_CONNECTION_STATE_CONNECTING);
    service_->stateMachines_[peerAddr]->SetTryReconnectHfp(true);
    device->SetAclConnectState(1);
    service_->NotifyConnStateChangedInner(
        RawAddress(peerAddr), static_cast<int>(BTConnectState::DISCONNECTED), 0);
    EXPECT_EQ(observer.connectionStateChangedCount_, expectedConnStateChangedCount);
    service_->DeregisterObserver(observer);
    HILOGI("Hfp_Ag_Service_NotifyConnStateChanged_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_NullServiceCallbacks_0001
 * @tc.name: CallbacksWhenServiceRemoved
 * @tc.desc: 服务未注册到管理器时，各回调与通知入口在取不到服务时直接返回
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_NullServiceCallbacks_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_NullServiceCallbacks_0001 start");
    ProfileServiceManager::GetInstance()->Stop();
    service_ = nullptr;
    HfpAgService localService;
    ASSERT_EQ(HfpAgService::GetService(), nullptr);
    localService.hfpAgServiceCallback_->AudioStateCallback(
        ::bluetooth::headset::BTHF_AUDIO_STATE_CONNECTED, &stackAddr_);
    localService.hfpAgServiceCallback_->VoiceRecognitionCallback(
        ::bluetooth::headset::BTHF_VR_STATE_STARTED, &stackAddr_);
    localService.hfpAgServiceCallback_->AnswerCallCallback(&stackAddr_);
    localService.hfpAgServiceCallback_->HangupCallCallback(&stackAddr_);
    localService.hfpAgServiceCallback_->VolumeControlCallback(
        ::bluetooth::headset::BTHF_VOLUME_TYPE_SPK, 0, &stackAddr_);
    char number[] = "dial";
    localService.hfpAgServiceCallback_->DialCallCallback(number, &stackAddr_);
    localService.hfpAgServiceCallback_->DtmfCmdCallback('1', &stackAddr_);
    localService.hfpAgServiceCallback_->NoiseReductionCallback(
        ::bluetooth::headset::BTHF_NREC_START, &stackAddr_);
    localService.hfpAgServiceCallback_->WbsCallback(::bluetooth::headset::BTHF_WBS_NO, &stackAddr_);
    localService.hfpAgServiceCallback_->AtChldCallback(
        ::bluetooth::headset::BTHF_CHLD_TYPE_RELEASEHELD, &stackAddr_);
    localService.hfpAgServiceCallback_->AtCnumCallback(&stackAddr_);
    localService.hfpAgServiceCallback_->AtCindCallback(&stackAddr_);
    localService.hfpAgServiceCallback_->AtCopsCallback(&stackAddr_);
    localService.hfpAgServiceCallback_->AtClccCallback(&stackAddr_);
    char unknown[] = "+UNKNOWN";
    localService.hfpAgServiceCallback_->UnknownAtCallback(unknown, &stackAddr_);
    char bind[] = "1,1";
    localService.hfpAgServiceCallback_->AtBindCallback(bind, &stackAddr_);
#ifdef BLUETOOTH_SCO_NORMALIZED_FEATURE_ENABLE
    localService.hfpAgServiceCallback_->AtBccCallback(&stackAddr_);
#endif
    localService.hfpAgServiceCallback_->AtBievCallback(
        ::bluetooth::headset::BTHF_HF_IND_ENHANCED_DRIVER_SAFETY, 0, &stackAddr_);
    localService.hfpAgServiceCallback_->AtBiaCallback(false, false, false, false, &stackAddr_);
    localService.StopVoiceRecognitionToStack(CALLBACK_TEST_ADDR);
    localService.NotifyPhonebookAuthResult(RawAddress(CALLBACK_TEST_ADDR), 0, 0);
    HILOGI("Hfp_Ag_Service_NullServiceCallbacks_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_VirtualDeviceAndCloud_0001
 * @tc.name: UpdateVirtualDeviceByHfpConnectState
 * @tc.desc: 车机设备根据连接/断开状态维护虚拟设备；云配对未命中时连接流程继续向下走
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_VirtualDeviceAndCloud_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_VirtualDeviceAndCloud_0001 start");
    const std::string peerAddr = "A1:B2:C3:D4:E5:10";
    auto device = RemoteDeviceProperties::GetInstance()->FindRemoteDevice(RawAddress(peerAddr));
    ASSERT_NE(device, nullptr);
    device->SetHwRemoteDeviceType(HW_CAR_DEVICE_TYPE);
    service_->UpdateVirtualDeviceByHfpConnectState(
        RawAddress(peerAddr), static_cast<int>(BTConnectState::CONNECTED));
    service_->UpdateVirtualDeviceByHfpConnectState(
        RawAddress(peerAddr), static_cast<int>(BTConnectState::DISCONNECTED));
    EXPECT_FALSE(service_->ProcCloudDeviceConnect(RawAddress(peerAddr)));
    HILOGI("Hfp_Ag_Service_VirtualDeviceAndCloud_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_AudioStateUtilities_0001
 * @tc.name: SetAudioParametersAndWaiters
 * @tc.desc: 音频参数遍历空状态机与音频已连接状态机；等待接口在条件满足时立即返回并更新语音合并开关
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_AudioStateUtilities_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_AudioStateUtilities_0001 start");
    const std::string peerAddr = "A1:B2:C3:D4:E5:11";
    service_->stateMachines_[peerAddr] = nullptr;
    service_->SetAudioParameters();
    SendConnectState(peerAddr, ::bluetooth::headset::BTHF_CONNECTION_STATE_CONNECTING);
    SendConnectState(peerAddr, ::bluetooth::headset::BTHF_CONNECTION_STATE_SLC_CONNECTED);
    service_->SetAudioParameters();
    SendAudioState(peerAddr, ::bluetooth::headset::BTHF_AUDIO_STATE_CONNECTING);
    SendAudioState(peerAddr, ::bluetooth::headset::BTHF_AUDIO_STATE_CONNECTED);
    service_->SetAudioParameters();
    EXPECT_EQ(service_->GetScoState(RawAddress(peerAddr)), HFP_AG_AUDIO_STATE_CONNECTED);

    service_->isVirtualCallStarted_ = false;
    service_->WaitForStopVirtualCall();
    service_->isAllowConnectSco_ = true;
    service_->WaitForScoDisconnected();
    InstallHwInterfaceMock();
    g_voiceCombineState = 0;
    service_->UpdateLocalVoiceCombineStateForScoStateChanged(peerAddr, true);
    g_voiceCombineState = 1;
    service_->UpdateLocalVoiceCombineStateForScoStateChanged(peerAddr, true);
    HILOGI("Hfp_Ag_Service_AudioStateUtilities_0001 end");
}

/*
 * @tc.number: Hfp_Ag_Service_CheckAndResumeSco_0001
 * @tc.name: CheckAndResumeSco
 * @tc.desc: 非单路空闲通话提前返回；单路空闲时在音频配置允许且记录设备一致时恢复 SCO
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_CheckAndResumeSco_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_CheckAndResumeSco_0001 start");
    const std::string peerAddr = "A1:B2:C3:D4:E5:12";
    constexpr uint8_t a2dpEnableState = 1;
    service_->activeAddr_ = peerAddr;
    BluetoothAudioManager::GetInstance().SetProfileStatus(
        peerAddr, a2dpEnableState, HFP_STATUS_ENABLE);
    service_->SetResumeDevice(peerAddr);
    service_->CheckAndResumeSco(0, 0, HFP_AG_CALL_STATE_IDLE);
    EXPECT_EQ(service_->GetResumeDevice(), peerAddr);
    service_->CheckAndResumeSco(1, 1, HFP_AG_CALL_STATE_IDLE);
    EXPECT_EQ(service_->GetResumeDevice(), peerAddr);
    service_->CheckAndResumeSco(1, 0, HFP_AG_CALL_STATE_INCOMING);
    EXPECT_EQ(service_->GetResumeDevice(), peerAddr);
    service_->CheckAndResumeSco(1, 0, HFP_AG_CALL_STATE_IDLE);
    EXPECT_EQ(service_->GetResumeDevice(), "");
    BluetoothAudioManager::GetInstance().profileStatusMap_.Erase(peerAddr);
    HILOGI("Hfp_Ag_Service_CheckAndResumeSco_0001 end");
}

}  // namespace bluetooth
}  // namespace OHOS
