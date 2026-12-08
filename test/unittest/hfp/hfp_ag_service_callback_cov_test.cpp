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

#include <string>

#include "bluetooth_log.h"
#include "bluetooth_state_manager.h"
#include "hfp_ag_service.h"
#include "profile_service_manager.h"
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

    void SendConnectState(::bluetooth::headset::bthf_connection_state_t state, STACK::RawAddress &addr)
    {
        service_->hfpAgServiceCallback_->ConnectionStateCallback(state, &addr);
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
    STACK::RawAddress stackAddr;
    ASSERT_TRUE(STACK::RawAddress::FromString(CALLBACK_TEST_ADDR, stackAddr));

    SendConnectState(::bluetooth::headset::BTHF_CONNECTION_STATE_CONNECTING, stackAddr);
    EXPECT_EQ(GetStateMachineState(), HFP_AG_STATE_CONNECTING);

    SendConnectState(::bluetooth::headset::BTHF_CONNECTION_STATE_SLC_CONNECTED, stackAddr);
    EXPECT_EQ(GetStateMachineState(), HFP_AG_STATE_CONNECTED);

    SendConnectState(::bluetooth::headset::BTHF_CONNECTION_STATE_DISCONNECTING, stackAddr);
    EXPECT_EQ(GetStateMachineState(), HFP_AG_STATE_DISCONNECTING);

    SendConnectState(::bluetooth::headset::BTHF_CONNECTION_STATE_DISCONNECTED, stackAddr);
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
    STACK::RawAddress stackAddr;
    ASSERT_TRUE(STACK::RawAddress::FromString(CALLBACK_TEST_ADDR, stackAddr));
    SendConnectState(::bluetooth::headset::BTHF_CONNECTION_STATE_CONNECTING, stackAddr);
    SendConnectState(::bluetooth::headset::BTHF_CONNECTION_STATE_SLC_CONNECTED, stackAddr);
    ASSERT_EQ(GetStateMachineState(), HFP_AG_STATE_CONNECTED);

    service_->hfpAgServiceCallback_->AudioStateCallback(
        ::bluetooth::headset::BTHF_AUDIO_STATE_CONNECTING, &stackAddr);
    service_->hfpAgServiceCallback_->AudioStateCallback(
        ::bluetooth::headset::BTHF_AUDIO_STATE_CONNECTED, &stackAddr);
    EXPECT_EQ(service_->GetScoState(RawAddress(CALLBACK_TEST_ADDR)), HFP_AG_AUDIO_STATE_CONNECTED);

    service_->hfpAgServiceCallback_->AudioStateCallback(
        ::bluetooth::headset::BTHF_AUDIO_STATE_DISCONNECTING, &stackAddr);
    service_->hfpAgServiceCallback_->AudioStateCallback(
        ::bluetooth::headset::BTHF_AUDIO_STATE_DISCONNECTED, &stackAddr);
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
    STACK::RawAddress stackAddr;
    ASSERT_TRUE(STACK::RawAddress::FromString(CALLBACK_TEST_ADDR, stackAddr));
    SendConnectState(::bluetooth::headset::BTHF_CONNECTION_STATE_CONNECTING, stackAddr);

    EXPECT_EQ(HfpAgService::CovertVolumeControlTypeFromStack(::bluetooth::headset::BTHF_VOLUME_TYPE_SPK),
        HFP_AG_VOLUME_TYPE_SPK);
    EXPECT_EQ(HfpAgService::CovertVolumeControlTypeFromStack(::bluetooth::headset::BTHF_VOLUME_TYPE_MIC),
        HFP_AG_VOLUME_TYPE_MIC);
    service_->hfpAgServiceCallback_->VolumeControlCallback(
        ::bluetooth::headset::BTHF_VOLUME_TYPE_SPK, 7, &stackAddr);
    service_->hfpAgServiceCallback_->VolumeControlCallback(
        ::bluetooth::headset::BTHF_VOLUME_TYPE_MIC, 3, &stackAddr);
    HILOGI("Hfp_Ag_Service_Callback_VolumeControl_0001 end");
}
}  // namespace bluetooth
}  // namespace OHOS
