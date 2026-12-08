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

#include <string>

#include "bluetooth_errorcode.h"
#include "bluetooth_phone_state.h"
#include "bluetooth_log.h"
#include "call_statemachine.h"
#include "hfp_ag_service.h"
#include "mock/hfp_ag_interface_mock.h"
#include "profile_config.h"
#include "profile_service_manager.h"
#include "remote_device_properties.h"
#include "thread_util.h"
#include "btcommon/timer_manager.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::Bluetooth;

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
    int stackChangedCount_ {0};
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
    }
    void TearDown()
    {
        if (service_ != nullptr) {
            service_->ProcessRemoveStateMachine(CALLBACK_TEST_ADDR);
        }
        ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_HFP, ThreadUtil::ENABLED);
        delete service_;
        service_ = nullptr;
    }

    void SendConnectState(::bluetooth::headset::bthf_connection_state_t state)
    {
        service_->hfpAgServiceCallback_->ConnectionStateCallback(state, &stackAddr_);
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
 * @tc.number: Hfp_Ag_Service_Callback_AudioState_0001
 * @tc.name: AudioStateCallback
 * @tc.desc: 先建立 SLC 再驱动 SCO 音频状态机（连接/断开），断言服务侧 SCO 状态
 */
HWTEST_F(HfpAgServiceCallbackCovTest, Hfp_Ag_Service_Callback_AudioState_0001, TestSize.Level1)
{
    HILOGI("Hfp_Ag_Service_Callback_AudioState_0001 start");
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
    HILOGI("Hfp_Ag_Service_Callback_AudioState_0001 end");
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

}  // namespace bluetooth
}  // namespace OHOS
