/*
 * Copyright (C) 2025 Huawei Device Co., Ltd.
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
#include "a2dp_hfp_recover.h"
#include "bluetooth_host.h"
#include "bluetooth_device.h"
#include "remote_device_properties.h"
#include "log.h"
#include "bluetooth_access_token_mock.h"
#include "class_creator.h"
#include "profile_service_manager.h"
#include "hfp_ag_service.h"
#include "a2dp_src_service.h"
#include "a2dp_service.h"
#include "a2dp_service_device.h"
#include "bluetooth_state_manager.h"
#include "connect_strategy_manager.h"
#include "profile_config.h"
#include "thread_util.h"

using namespace testing::ext;

namespace OHOS {
namespace bluetooth {
using namespace OHOS::Bluetooth;

void *A2dpHfpRecoverCreate(void)
{
    return new A2dpHfpRecover();
}

void *HfpAgServiceCreate(void)
{
    return new HfpAgService();
}

void *A2dpSrcServiceCreate(void)
{
    return new A2dpSrcService();
}

constexpr int TIME = 1;
constexpr const char *RECOVER_TEST_DEVICE_ADDR = "10:20:30:40:50:60";
constexpr int RECOVER_TEST_DENY_MODEL_ID = 279;
constexpr int RECOVER_TEST_ALLOWED_MODEL_ID = 100;
constexpr int RECOVER_TEST_WEAR_SUPPORTED = 1;
constexpr int RECOVER_TEST_WEAR_UNSUPPORTED = 0;
static BluetoothHost *host_ = nullptr;

class RecoverTest : public testing::Test {
public:
    static void SetUpTestCase(void)
    {
        HILOGI("SetUpTestCase start");
        host_ = &BluetoothHost::GetDefaultHost();
        BluetoothAccessTokenMock::SetNativeTokenInfo();

        bool isBleEnable = host_->IsBleEnabled();
        bool isBrEnable = host_->IsBrEnabled();
        HILOGI("isBleEnable = %{public}d, isBrEnable = %{public}d", isBleEnable, isBrEnable);

        if (!isBrEnable) {
            host_->EnableBle();
            host_->EnableBt();
            sleep(TIME);
        }

        ClassFactory::RegisterClass("A2dpHfpRecover", A2dpHfpRecoverCreate);
        ClassFactory::RegisterClass("HfpAgService", HfpAgServiceCreate);
        ClassFactory::RegisterClass("A2dpSrcService", A2dpSrcServiceCreate);
        HILOGI("SetUpTestCase end");
    }
    static void TearDownTestCase(void)
    {
        utility::CloseAllTimer();
        host_ = nullptr;
    }
    void SetUp()
    {
        auto manager = ProfileServiceManager::GetInstance();
        manager->SetProfileService(ADAPTER_BREDR, PROFILE_NAME_HFP_AG);
        manager->SetProfileService(ADAPTER_BREDR, PROFILE_NAME_A2DP_SRC);
        ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_A2DP, ThreadUtil::DISABLED);
        ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_HFP, ThreadUtil::DISABLED);
    }
    void TearDown()
    {
        auto manager = ProfileServiceManager::GetInstance();
        A2dpSrcService *a2dpSrcService = static_cast<A2dpSrcService *>(manager->GetProfileService("A2dpSrcService"));
        delete a2dpSrcService;
        HfpAgService *hfpAgService = static_cast<HfpAgService *>(manager->GetProfileService("HfpAgService"));
        delete hfpAgService;
    }
};

class RecoverSceneTest : public RecoverTest {
public:
    void SetUp() override
    {
        RecoverTest::SetUp();
        a2dpService_ = GetServiceInstance(A2DP_ROLE_SOURCE);
        hfpAgService_ = HfpAgService::GetService();
    }

    void TearDown() override
    {
        StopRecoverTimers();
        if (a2dpService_ != nullptr) {
            a2dpService_->DeleteDeviceFromList(RawAddress(RECOVER_TEST_DEVICE_ADDR));
        }
        if (hfpAgService_ != nullptr) {
            hfpAgService_->stateMachines_.erase(RECOVER_TEST_DEVICE_ADDR);
        }
        RestoreConnectionStrategy();
        BluetoothStateManager::GetInstance()->EraseRemoteDeviceHfpAgState(RECOVER_TEST_DEVICE_ADDR);
        RemoteDeviceProperties::GetInstance()->remoteDevicesMap_.erase(RECOVER_TEST_DEVICE_ADDR);
        a2dpService_ = nullptr;
        hfpAgService_ = nullptr;
        RecoverTest::TearDown();
    }

protected:
    std::shared_ptr<BluetoothDevice> PrepareRemoteDevice(int wearValue, uint32_t deviceClass, int modelId)
    {
        std::shared_ptr<BluetoothDevice> device =
            RemoteDeviceProperties::GetInstance()->FindRemoteDevice(RawAddress(RECOVER_TEST_DEVICE_ADDR));
        device->SetWearDetectionSupportValue(wearValue);
        device->SetDeviceClass(static_cast<int>(deviceClass));
        device->SetModelId(modelId);
        return device;
    }

    std::shared_ptr<A2dpDeviceInfo> AddA2dpDevice(int preState, int currentState)
    {
        std::shared_ptr<A2dpDeviceInfo> deviceInfo =
            std::make_shared<A2dpDeviceInfo>(RawAddress(RECOVER_TEST_DEVICE_ADDR));
        SetA2dpDeviceState(deviceInfo, preState, currentState);
        a2dpService_->AddDeviceToList(RECOVER_TEST_DEVICE_ADDR, deviceInfo);
        return deviceInfo;
    }

    void SetA2dpDeviceState(const std::shared_ptr<A2dpDeviceInfo> &deviceInfo, int preState, int currentState)
    {
        deviceInfo->SetConnectState(static_cast<int>(BTConnectState::DISCONNECTED));
        deviceInfo->SetConnectState(preState);
        deviceInfo->SetConnectState(currentState);
    }

    void SetHfpDeviceState(int currentState, int preState)
    {
        std::unique_ptr<HfpAgStateMachine> stateMachine =
            std::make_unique<HfpAgStateMachine>(RECOVER_TEST_DEVICE_ADDR);
        stateMachine->preState_ = preState;
        hfpAgService_->stateMachines_[RECOVER_TEST_DEVICE_ADDR] = std::move(stateMachine);
        BluetoothStateManager::GetInstance()->SetRemoteDeviceHfpAgState(RECOVER_TEST_DEVICE_ADDR, currentState);
    }

    void CheckHfpRecoverTimerFilter(int wearValue, uint32_t deviceClass, int hfpState, bool createdExpected)
    {
        PrepareRemoteDevice(wearValue, deviceClass, RECOVER_TEST_ALLOWED_MODEL_ID);
        SetHfpDeviceState(hfpState, HFP_AG_STATE_CONNECTED);
        A2dpHfpRecover::GetInstance().SetTimerForRecoverHfpService(RECOVER_TEST_DEVICE_ADDR);
        bool created = A2dpHfpRecover::GetInstance().timerForRecoverHfpService_ != nullptr;
        EXPECT_EQ(created, createdExpected);
    }

    void SetConnectionStrategy(const std::string &profileName, bool forbidden)
    {
        std::shared_ptr<BluetoothDevice> device =
            RemoteDeviceProperties::GetInstance()->FindRemoteDevice(RawAddress(RECOVER_TEST_DEVICE_ADDR));
        device->SetPairedStatus(PAIR_PAIRED);
        int strategy = forbidden ? static_cast<int>(BTStrategyType::CONNECTION_FORBIDDEN) :
            static_cast<int>(BTStrategyType::CONNECTION_ALLOWED);
        ConnectStrategyManager::GetInstance()->SaveConnectStrategy(RawAddress(RECOVER_TEST_DEVICE_ADDR),
            profileName, strategy);
        if (profileName == PROPERTY_A2DP_CONNECTION_POLICY) {
            a2dpStrategyRestricted_ = forbidden;
        } else if (profileName == PROPERTY_HFP_CONNECTION_POLICY) {
            hfpStrategyRestricted_ = forbidden;
        }
    }

    void StopRecoverTimers()
    {
        A2dpHfpRecover &recover = A2dpHfpRecover::GetInstance();
        if (recover.timerForRecoverA2dpService_ != nullptr) {
            recover.timerForRecoverA2dpService_->Stop();
            recover.timerForRecoverA2dpService_ = nullptr;
        }
        if (recover.timerForRecoverHfpService_ != nullptr) {
            recover.timerForRecoverHfpService_->Stop();
            recover.timerForRecoverHfpService_ = nullptr;
        }
    }

private:
    void ForceConnectionStrategyAllowed(const std::string &profileName)
    {
        std::shared_ptr<BluetoothDevice> device =
            RemoteDeviceProperties::GetInstance()->FindRemoteDevice(RawAddress(RECOVER_TEST_DEVICE_ADDR));
        device->SetPairedStatus(PAIR_PAIRED);
        ConnectStrategyManager::GetInstance()->SaveConnectStrategy(RawAddress(RECOVER_TEST_DEVICE_ADDR),
            profileName, static_cast<int>(BTStrategyType::CONNECTION_ALLOWED));
    }

    void RestoreConnectionStrategy()
    {
        if (a2dpStrategyRestricted_) {
            ForceConnectionStrategyAllowed(PROPERTY_A2DP_CONNECTION_POLICY);
            a2dpStrategyRestricted_ = false;
        }
        if (hfpStrategyRestricted_) {
            ForceConnectionStrategyAllowed(PROPERTY_HFP_CONNECTION_POLICY);
            hfpStrategyRestricted_ = false;
        }
    }

    A2dpService *a2dpService_ = nullptr;
    HfpAgService *hfpAgService_ = nullptr;
    bool a2dpStrategyRestricted_ = false;
    bool hfpStrategyRestricted_ = false;
};

/**
 * @tc.number:recover_UnitTest001
 * @tc.name: SetTimerForRecoverA2dpService
 * @tc.desc:
 */
HWTEST_F(RecoverTest, recover_UnitTest_SetTimerForRecoverA2dpService, TestSize.Level1)
{
    HILOGI("A2dpHfpRecover::SetTimerForRecoverA2dpService starts");
    std::string device = "12:34:56:78:9A:BC";
    A2dpHfpRecover::GetInstance().SetTimerForRecoverA2dpService(device);
    EXPECT_EQ(A2dpHfpRecover::GetInstance().timerForRecoverA2dpService_, nullptr);
    HILOGI("A2dpHfpRecover::SetTimerForRecoverA2dpService ends");
}

/**
 * @tc.number:recover_UnitTest002
 * @tc.name: SetTimerForRecoverHfpService
 * @tc.desc:
 */
HWTEST_F(RecoverTest, recover_UnitTest_SetTimerForRecoverHfpService, TestSize.Level1)
{
    HILOGI("A2dpHfpRecover::SetTimerForRecoverHfpService starts");
    std::string device = "12:34:56:78:9A:BC";
    A2dpHfpRecover::GetInstance().SetTimerForRecoverHfpService(device);
    EXPECT_EQ(A2dpHfpRecover::GetInstance().timerForRecoverHfpService_, nullptr);
    HILOGI("A2dpHfpRecover::SetTimerForRecoverHfpService ends");
}

/**
 * @tc.number:recover_UnitTest003
 * @tc.name: SetTimerForRecoverA2dpandHfpService
 * @tc.desc:
 */
HWTEST_F(RecoverTest, recover_UnitTest_SetTimerForRecoverA2dpandHfpService, TestSize.Level1)
{
    HILOGI("SetTimerForRecoverA2dpandHfpService starts");
    std::string device = "12:34:56:78:9A:BC";
    A2dpHfpRecover::GetInstance().SetTimerForRecoverA2dpService(device);
    EXPECT_EQ(A2dpHfpRecover::GetInstance().timerForRecoverA2dpService_, nullptr);
    A2dpHfpRecover::GetInstance().SetTimerForRecoverHfpService(device);
    EXPECT_EQ(A2dpHfpRecover::GetInstance().timerForRecoverHfpService_, nullptr);
    HILOGI("SetTimerForRecoverA2dpandHfpService ends");
}

/**
 * @tc.number:recover_UnitTest004
 * @tc.name: SetTimerForRecoverHfpandA2dpService
 * @tc.desc:
 */
HWTEST_F(RecoverTest, recover_UnitTest_SetTimerForRecoverHfpandA2dpService, TestSize.Level1)
{
    HILOGI("SetTimerForRecoverHfpandA2dpService starts");
    std::string device = "12:34:56:78:9A:BC";
    A2dpHfpRecover::GetInstance().SetTimerForRecoverHfpService(device);
    EXPECT_EQ(A2dpHfpRecover::GetInstance().timerForRecoverHfpService_, nullptr);
    A2dpHfpRecover::GetInstance().SetTimerForRecoverA2dpService(device);
    EXPECT_EQ(A2dpHfpRecover::GetInstance().timerForRecoverA2dpService_, nullptr);
    HILOGI("SetTimerForRecoverHfpandA2dpService ends");
}

/**
 * @tc.number:recover_UnitTest005
 * @tc.name: A2dpOrHfpTimerCallback
 * @tc.desc:
 */
HWTEST_F(RecoverTest, recover_UnitTest_A2dpOrHfpTimerCallback, TestSize.Level1)
{
    HILOGI("timerForRecoverHfpService_ starts");
    std::string device = "12:34:56:78:9A:BC";
    A2dpHfpRecover::GetInstance().A2dpOrHfpTimerCallback(RecoverType::HfpRecover, device);
    EXPECT_EQ(A2dpHfpRecover::GetInstance().timerForRecoverHfpService_, nullptr);
    A2dpHfpRecover::GetInstance().A2dpOrHfpTimerCallback(RecoverType::A2dpRecover, device);
    EXPECT_EQ(A2dpHfpRecover::GetInstance().timerForRecoverHfpService_, nullptr);
    HILOGI("A2dpOrHfpTimerCallback ends");
}

/**
 * @tc.number:recover_UnitTest006
 * @tc.name: SetTimerForRecoverA2dpService001
 * @tc.desc:
 */
HWTEST_F(RecoverTest, recover_UnitTest_SetTimerForRecoverA2dpService001, TestSize.Level1)
{
    HILOGI("A2dpHfpRecover::SetTimerForRecoverA2dpService starts");
    std::string addr = "12:34:56:78:9A:BC";
    std::shared_ptr<BluetoothDevice> device = std::make_shared<BluetoothDevice>(addr);
    // CLASS_OF_DEVICE_AV_HEADSETS
    device->SetDeviceClass(0x0418);
    RemoteDeviceProperties::GetInstance()->remoteDevicesMap_.insert(std::make_pair(addr, device));
    A2dpHfpRecover::GetInstance().SetTimerForRecoverA2dpService(addr);
    EXPECT_EQ(A2dpHfpRecover::GetInstance().timerForRecoverA2dpService_, nullptr);
    HILOGI("A2dpHfpRecover::SetTimerForRecoverA2dpService ends");
}

/**
 * @tc.number:recover_UnitTest007
 * @tc.name: SetTimerForRecoverA2dpServiceFilters
 * @tc.desc: 佩戴检测、耳机类型和屏蔽型号不满足时不会启动a2dp恢复定时器
 */
HWTEST_F(RecoverSceneTest, recover_UnitTest_SetTimerForRecoverA2dpServiceFilters_0001, TestSize.Level1)
{
    HILOGI("recover_UnitTest_SetTimerForRecoverA2dpServiceFilters_0001 start");
    std::shared_ptr<A2dpDeviceInfo> deviceInfo = AddA2dpDevice(
        static_cast<int>(BTConnectState::CONNECTED), static_cast<int>(BTConnectState::DISCONNECTED));
    SetHfpDeviceState(HFP_AG_STATE_CONNECTED, HFP_AG_STATE_CONNECTED);
    A2dpHfpRecover &recover = A2dpHfpRecover::GetInstance();
    const std::string deviceAddr = RECOVER_TEST_DEVICE_ADDR;

    PrepareRemoteDevice(RECOVER_TEST_WEAR_UNSUPPORTED, CLASS_OF_DEVICE_AV_HEADSETS,
        RECOVER_TEST_ALLOWED_MODEL_ID);
    recover.SetTimerForRecoverA2dpService(deviceAddr);
    EXPECT_EQ(recover.timerForRecoverA2dpService_, nullptr);

    PrepareRemoteDevice(RECOVER_TEST_WEAR_SUPPORTED, CLASS_OF_DEVICE_AV_HANDSFREE,
        RECOVER_TEST_ALLOWED_MODEL_ID);
    recover.SetTimerForRecoverA2dpService(deviceAddr);
    EXPECT_EQ(recover.timerForRecoverA2dpService_, nullptr);

    PrepareRemoteDevice(RECOVER_TEST_WEAR_SUPPORTED, CLASS_OF_DEVICE_AV_HEADPHONES,
        RECOVER_TEST_DENY_MODEL_ID);
    recover.SetTimerForRecoverA2dpService(deviceAddr);
    EXPECT_EQ(recover.timerForRecoverA2dpService_, nullptr);

    PrepareRemoteDevice(RECOVER_TEST_WEAR_SUPPORTED, CLASS_OF_DEVICE_AV_HEADSETS,
        RECOVER_TEST_ALLOWED_MODEL_ID);
    SetA2dpDeviceState(deviceInfo, static_cast<int>(BTConnectState::DISCONNECTED),
        static_cast<int>(BTConnectState::DISCONNECTED));
    recover.SetTimerForRecoverA2dpService(deviceAddr);
    EXPECT_EQ(recover.timerForRecoverA2dpService_, nullptr);
    HILOGI("recover_UnitTest_SetTimerForRecoverA2dpServiceFilters_0001 end");
}

/**
 * @tc.number:recover_UnitTest008
 * @tc.name: SetTimerForRecoverA2dpServiceTimerLifecycle
 * @tc.desc: a2dp恢复定时器支持新建、运行中替换，以及与hfp定时器互斥清理
 */
HWTEST_F(RecoverSceneTest, recover_UnitTest_SetTimerForRecoverA2dpServiceTimerLifecycle_0001, TestSize.Level1)
{
    HILOGI("recover_UnitTest_SetTimerForRecoverA2dpServiceTimerLifecycle_0001 start");
    std::shared_ptr<A2dpDeviceInfo> deviceInfo = AddA2dpDevice(
        static_cast<int>(BTConnectState::CONNECTED), static_cast<int>(BTConnectState::DISCONNECTED));
    PrepareRemoteDevice(RECOVER_TEST_WEAR_SUPPORTED, CLASS_OF_DEVICE_AV_HEADSETS,
        RECOVER_TEST_ALLOWED_MODEL_ID);
    SetHfpDeviceState(HFP_AG_STATE_CONNECTED, HFP_AG_STATE_CONNECTED);
    A2dpHfpRecover &recover = A2dpHfpRecover::GetInstance();
    const std::string deviceAddr = RECOVER_TEST_DEVICE_ADDR;

    recover.SetTimerForRecoverA2dpService(deviceAddr);
    ASSERT_NE(recover.timerForRecoverA2dpService_, nullptr);
    std::shared_ptr<utility::Timer> firstTimer = recover.timerForRecoverA2dpService_;

    recover.SetTimerForRecoverA2dpService(deviceAddr);
    ASSERT_NE(recover.timerForRecoverA2dpService_, nullptr);
    EXPECT_NE(recover.timerForRecoverA2dpService_, firstTimer);

    recover.timerForRecoverA2dpService_->Stop();
    recover.SetTimerForRecoverA2dpService(deviceAddr);
    ASSERT_NE(recover.timerForRecoverA2dpService_, nullptr);

    SetA2dpDeviceState(deviceInfo, static_cast<int>(BTConnectState::CONNECTED),
        static_cast<int>(BTConnectState::CONNECTED));
    SetHfpDeviceState(HFP_AG_STATE_DISCONNECTED, HFP_AG_STATE_CONNECTED);
    recover.SetTimerForRecoverHfpService(deviceAddr);
    ASSERT_NE(recover.timerForRecoverHfpService_, nullptr);

    SetA2dpDeviceState(deviceInfo, static_cast<int>(BTConnectState::CONNECTED),
        static_cast<int>(BTConnectState::DISCONNECTED));
    SetHfpDeviceState(HFP_AG_STATE_CONNECTED, HFP_AG_STATE_CONNECTED);
    recover.SetTimerForRecoverA2dpService(deviceAddr);
    ASSERT_NE(recover.timerForRecoverA2dpService_, nullptr);

    SetA2dpDeviceState(deviceInfo, static_cast<int>(BTConnectState::CONNECTED),
        static_cast<int>(BTConnectState::CONNECTED));
    SetHfpDeviceState(HFP_AG_STATE_DISCONNECTED, HFP_AG_STATE_CONNECTED);
    recover.SetTimerForRecoverHfpService(deviceAddr);
    ASSERT_NE(recover.timerForRecoverHfpService_, nullptr);
    recover.timerForRecoverHfpService_->Stop();
    SetA2dpDeviceState(deviceInfo, static_cast<int>(BTConnectState::CONNECTED),
        static_cast<int>(BTConnectState::DISCONNECTED));
    SetHfpDeviceState(HFP_AG_STATE_CONNECTED, HFP_AG_STATE_CONNECTED);
    recover.SetTimerForRecoverA2dpService(deviceAddr);
    ASSERT_NE(recover.timerForRecoverA2dpService_, nullptr);
    EXPECT_NE(recover.timerForRecoverHfpService_, nullptr);
    HILOGI("recover_UnitTest_SetTimerForRecoverA2dpServiceTimerLifecycle_0001 end");
}

/**
 * @tc.number:recover_UnitTest009
 * @tc.name: SetTimerForRecoverHfpServiceFilters
 * @tc.desc: 佩戴检测与恢复条件不满足时不启动hfp定时器，满足后按定时器状态替换和清理
 */
HWTEST_F(RecoverSceneTest, recover_UnitTest_SetTimerForRecoverHfpServiceFilters_0001, TestSize.Level1)
{
    HILOGI("recover_UnitTest_SetTimerForRecoverHfpServiceFilters_0001 start");
    std::shared_ptr<A2dpDeviceInfo> deviceInfo = AddA2dpDevice(
        static_cast<int>(BTConnectState::DISCONNECTED), static_cast<int>(BTConnectState::CONNECTED));
    A2dpHfpRecover &recover = A2dpHfpRecover::GetInstance();
    const std::string deviceAddr = RECOVER_TEST_DEVICE_ADDR;

    CheckHfpRecoverTimerFilter(RECOVER_TEST_WEAR_UNSUPPORTED, CLASS_OF_DEVICE_AV_HEADSETS,
        HFP_AG_STATE_DISCONNECTED, false);
    CheckHfpRecoverTimerFilter(RECOVER_TEST_WEAR_SUPPORTED, CLASS_OF_DEVICE_AV_HANDSFREE,
        HFP_AG_STATE_DISCONNECTED, false);
    CheckHfpRecoverTimerFilter(RECOVER_TEST_WEAR_SUPPORTED, CLASS_OF_DEVICE_AV_HEADSETS,
        HFP_AG_STATE_CONNECTED, false);
    CheckHfpRecoverTimerFilter(RECOVER_TEST_WEAR_SUPPORTED, CLASS_OF_DEVICE_AV_HEADPHONES,
        HFP_AG_STATE_DISCONNECTED, true);
    ASSERT_NE(recover.timerForRecoverHfpService_, nullptr);
    std::shared_ptr<utility::Timer> firstHfpTimer = recover.timerForRecoverHfpService_;

    recover.SetTimerForRecoverHfpService(deviceAddr);
    ASSERT_NE(recover.timerForRecoverHfpService_, nullptr);
    EXPECT_NE(recover.timerForRecoverHfpService_, firstHfpTimer);

    recover.timerForRecoverHfpService_->Stop();
    recover.SetTimerForRecoverHfpService(deviceAddr);
    ASSERT_NE(recover.timerForRecoverHfpService_, nullptr);

    SetA2dpDeviceState(deviceInfo, static_cast<int>(BTConnectState::CONNECTED),
        static_cast<int>(BTConnectState::DISCONNECTED));
    SetHfpDeviceState(HFP_AG_STATE_CONNECTED, HFP_AG_STATE_CONNECTED);
    recover.SetTimerForRecoverA2dpService(deviceAddr);
    ASSERT_NE(recover.timerForRecoverA2dpService_, nullptr);

    SetA2dpDeviceState(deviceInfo, static_cast<int>(BTConnectState::CONNECTED),
        static_cast<int>(BTConnectState::CONNECTED));
    SetHfpDeviceState(HFP_AG_STATE_DISCONNECTED, HFP_AG_STATE_CONNECTED);
    recover.SetTimerForRecoverHfpService(deviceAddr);
    ASSERT_NE(recover.timerForRecoverHfpService_, nullptr);

    SetA2dpDeviceState(deviceInfo, static_cast<int>(BTConnectState::CONNECTED),
        static_cast<int>(BTConnectState::DISCONNECTED));
    SetHfpDeviceState(HFP_AG_STATE_CONNECTED, HFP_AG_STATE_CONNECTED);
    recover.SetTimerForRecoverA2dpService(deviceAddr);
    ASSERT_NE(recover.timerForRecoverA2dpService_, nullptr);
    recover.timerForRecoverA2dpService_->Stop();
    SetA2dpDeviceState(deviceInfo, static_cast<int>(BTConnectState::CONNECTED),
        static_cast<int>(BTConnectState::CONNECTED));
    SetHfpDeviceState(HFP_AG_STATE_DISCONNECTED, HFP_AG_STATE_CONNECTED);
    recover.SetTimerForRecoverHfpService(deviceAddr);
    ASSERT_NE(recover.timerForRecoverHfpService_, nullptr);
    EXPECT_NE(recover.timerForRecoverA2dpService_, nullptr);
    HILOGI("recover_UnitTest_SetTimerForRecoverHfpServiceFilters_0001 end");
}

/**
 * @tc.number:recover_UnitTest010
 * @tc.name: A2dpOrHfpTimerCallbackA2dpRecoverSkip
 * @tc.desc: a2dp恢复回调在连接策略、a2dp状态或hfp状态不满足时不执行重连
 */
HWTEST_F(RecoverSceneTest, recover_UnitTest_A2dpOrHfpTimerCallbackA2dpRecoverSkip_0001, TestSize.Level1)
{
    HILOGI("recover_UnitTest_A2dpOrHfpTimerCallbackA2dpRecoverSkip_0001 start");
    std::shared_ptr<A2dpDeviceInfo> deviceInfo = AddA2dpDevice(
        static_cast<int>(BTConnectState::DISCONNECTED), static_cast<int>(BTConnectState::DISCONNECTED));
    PrepareRemoteDevice(RECOVER_TEST_WEAR_SUPPORTED, CLASS_OF_DEVICE_AV_HEADSETS,
        RECOVER_TEST_ALLOWED_MODEL_ID);
    A2dpHfpRecover &recover = A2dpHfpRecover::GetInstance();
    const std::string deviceAddr = RECOVER_TEST_DEVICE_ADDR;

    SetConnectionStrategy(PROPERTY_A2DP_CONNECTION_POLICY, true);
    SetHfpDeviceState(HFP_AG_STATE_CONNECTED, HFP_AG_STATE_CONNECTED);
    recover.A2dpOrHfpTimerCallback(RecoverType::A2dpRecover, deviceAddr);

    SetConnectionStrategy(PROPERTY_A2DP_CONNECTION_POLICY, false);
    SetA2dpDeviceState(deviceInfo, static_cast<int>(BTConnectState::CONNECTED),
        static_cast<int>(BTConnectState::CONNECTED));
    SetHfpDeviceState(HFP_AG_STATE_CONNECTED, HFP_AG_STATE_CONNECTED);
    recover.A2dpOrHfpTimerCallback(RecoverType::A2dpRecover, deviceAddr);

    SetA2dpDeviceState(deviceInfo, static_cast<int>(BTConnectState::CONNECTED),
        static_cast<int>(BTConnectState::DISCONNECTED));
    SetHfpDeviceState(HFP_AG_STATE_DISCONNECTED, HFP_AG_STATE_DISCONNECTED);
    recover.A2dpOrHfpTimerCallback(RecoverType::A2dpRecover, deviceAddr);
    HILOGI("recover_UnitTest_A2dpOrHfpTimerCallbackA2dpRecoverSkip_0001 end");
}

/**
 * @tc.number:recover_UnitTest011
 * @tc.name: A2dpOrHfpTimerCallbackA2dpRecover
 * @tc.desc: a2dp恢复回调在连接策略允许、a2dp断连且hfp已连接时执行重连
 */
HWTEST_F(RecoverSceneTest, recover_UnitTest_A2dpOrHfpTimerCallbackA2dpRecoverConnect_0001, TestSize.Level1)
{
    HILOGI("recover_UnitTest_A2dpOrHfpTimerCallbackA2dpRecoverConnect_0001 start");
    AddA2dpDevice(static_cast<int>(BTConnectState::CONNECTED),
        static_cast<int>(BTConnectState::DISCONNECTED));
    PrepareRemoteDevice(RECOVER_TEST_WEAR_SUPPORTED, CLASS_OF_DEVICE_AV_HEADSETS,
        RECOVER_TEST_ALLOWED_MODEL_ID);
    A2dpHfpRecover &recover = A2dpHfpRecover::GetInstance();

    SetHfpDeviceState(HFP_AG_STATE_CONNECTED, HFP_AG_STATE_CONNECTED);
    recover.A2dpOrHfpTimerCallback(RecoverType::A2dpRecover, RECOVER_TEST_DEVICE_ADDR);
    HILOGI("recover_UnitTest_A2dpOrHfpTimerCallbackA2dpRecoverConnect_0001 end");
}

/**
 * @tc.number:recover_UnitTest012
 * @tc.name: A2dpOrHfpTimerCallbackHfpRecover
 * @tc.desc: hfp恢复回调在连接策略、a2dp状态和hfp状态不同组合下决定是否重连
 */
HWTEST_F(RecoverSceneTest, recover_UnitTest_A2dpOrHfpTimerCallbackHfpRecover_0001, TestSize.Level1)
{
    HILOGI("recover_UnitTest_A2dpOrHfpTimerCallbackHfpRecover_0001 start");
    std::shared_ptr<A2dpDeviceInfo> deviceInfo = AddA2dpDevice(
        static_cast<int>(BTConnectState::DISCONNECTED), static_cast<int>(BTConnectState::CONNECTED));
    PrepareRemoteDevice(RECOVER_TEST_WEAR_SUPPORTED, CLASS_OF_DEVICE_AV_HEADSETS,
        RECOVER_TEST_ALLOWED_MODEL_ID);
    A2dpHfpRecover &recover = A2dpHfpRecover::GetInstance();
    const std::string deviceAddr = RECOVER_TEST_DEVICE_ADDR;

    SetConnectionStrategy(PROPERTY_HFP_CONNECTION_POLICY, true);
    SetHfpDeviceState(HFP_AG_STATE_DISCONNECTED, HFP_AG_STATE_CONNECTED);
    recover.A2dpOrHfpTimerCallback(RecoverType::HfpRecover, deviceAddr);

    SetConnectionStrategy(PROPERTY_HFP_CONNECTION_POLICY, false);
    SetA2dpDeviceState(deviceInfo, static_cast<int>(BTConnectState::CONNECTED),
        static_cast<int>(BTConnectState::DISCONNECTED));
    SetHfpDeviceState(HFP_AG_STATE_DISCONNECTED, HFP_AG_STATE_CONNECTED);
    recover.A2dpOrHfpTimerCallback(RecoverType::HfpRecover, deviceAddr);

    SetA2dpDeviceState(deviceInfo, static_cast<int>(BTConnectState::CONNECTED),
        static_cast<int>(BTConnectState::CONNECTED));
    SetHfpDeviceState(HFP_AG_STATE_CONNECTED, HFP_AG_STATE_CONNECTED);
    recover.A2dpOrHfpTimerCallback(RecoverType::HfpRecover, deviceAddr);

    SetA2dpDeviceState(deviceInfo, static_cast<int>(BTConnectState::CONNECTED),
        static_cast<int>(BTConnectState::CONNECTED));
    SetHfpDeviceState(HFP_AG_STATE_DISCONNECTED, HFP_AG_STATE_CONNECTED);
    recover.A2dpOrHfpTimerCallback(RecoverType::HfpRecover, deviceAddr);
    HILOGI("recover_UnitTest_A2dpOrHfpTimerCallbackHfpRecover_0001 end");
}
}  // namespace Bluetooth
}  // namespace OHOS