
/*
 * Copyright (C) 2023 Huawei Device Co., Ltd.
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
#include "power_state_machine.h"
#include "power_device.h"
#include "btcommon/state_machine.h"
#include "bluetooth_host.h"
#include "bluetooth_log.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::Bluetooth;

namespace OHOS {
namespace bluetooth {

static BluetoothHost *host_;
constexpr int TIME = 2;
PowerStateMachine psm;
RawAddress rawAddr;
PowerDevice pd(rawAddr);
PowerActiveState pas(psm, pd);

class PowerStateMachineTest : public testing::Test {
public:
    static void SetUpTestCase()
    {
        HILOGI("SetUpTestCase start");
        host_ = &BluetoothHost::GetDefaultHost();
        sleep(TIME);

        bool isBleEnable = host_->IsBleEnabled();
        bool isBrEnable = host_->IsBrEnabled();
        HILOGI("isBleEnable = %{public}d, isBrEnable = %{public}d", isBleEnable, isBrEnable);

        if (!isBrEnable) {
            host_->EnableBle();
            host_->EnableBt();
            sleep(TIME);
        }

        HILOGI("SetUpTestCase end");
    }
    static void TearDownTestCase()
    {
        sleep(TIME);
        host_ = nullptr;
    }
    void SetUp()
    {
        pPowerActiveState = std::make_unique<PowerActiveState>(psm, pd);
        pPowerActiveActivingState = std::make_unique<PowerActiveActivingState>(psm, pd, pas);
        pPowerActiveSniffingState = std::make_unique<PowerActiveSniffingState>(psm, pd, pas);
        pPowerSniffState = std::make_unique<PowerSniffState>(psm, pd);
        pPowerSniffActivingState = std::make_unique<PowerSniffActivingState>(psm, pd, pas);
        pPowerSniffSniffingState = std::make_unique<PowerSniffSniffingState>(psm, pd, pas);
    }
    void TearDown()
    {
        pPowerActiveState.reset();
        pPowerActiveActivingState.reset();
        pPowerActiveSniffingState.reset();
        pPowerSniffState.reset();
        pPowerSniffActivingState.reset();
        pPowerSniffSniffingState.reset();
    }
public:
    std::unique_ptr<PowerActiveState> pPowerActiveState;
    std::unique_ptr<PowerActiveActivingState> pPowerActiveActivingState;
    std::unique_ptr<PowerActiveSniffingState> pPowerActiveSniffingState;
    std::unique_ptr<PowerSniffState> pPowerSniffState;
    std::unique_ptr<PowerSniffActivingState> pPowerSniffActivingState;
    std::unique_ptr<PowerSniffSniffingState> pPowerSniffSniffingState;
};

/*
 * @tc.number: PWState_MachineTest_Dispatch_00100
 * @tc.name: Dispatch
 * @tc.desc:
 */
HWTEST_F(PowerStateMachineTest, PWState_MachineTest_Dispatch_00100, TestSize.Level1)
{
    HILOGI("PWState_MachineTest_Dispatch_00100 start");

    utility::Message msg_pm_mode_change_sniff(PowerStateMachine::MSG_PM_MODE_CHANGE_SNIFF);
    utility::Message msg_pm_set_sniff(PowerStateMachine::MSG_PM_SET_SNIFF);
    utility::Message msg_pm_set_subrating_complete(PowerStateMachine::MSG_PM_SET_SUBRATING_COMPLETE);

    EXPECT_TRUE(pPowerActiveState->Dispatch(msg_pm_mode_change_sniff));
    EXPECT_TRUE(pPowerActiveState->Dispatch(msg_pm_set_sniff));
    EXPECT_FALSE(pPowerActiveState->Dispatch(msg_pm_set_subrating_complete));

    HILOGI("PWState_MachineTest_Dispatch_00100 end");
}

/*
 * @tc.number: PWState_MachineTest_Dispatch_00200
 * @tc.name: Dispatch
 * @tc.desc:
 */
HWTEST_F(PowerStateMachineTest, PWState_MachineTest_Dispatch_00200, TestSize.Level1)
{
    HILOGI("PWState_MachineTest_Dispatch_00200 start");

    utility::Message msg_pm_mode_change_active(PowerStateMachine::MSG_PM_MODE_CHANGE_ACTIVE);
    utility::Message msg_pm_set_active(PowerStateMachine::MSG_PM_SET_ACTIVE);
    utility::Message msg_pm_set_sniff(PowerStateMachine::MSG_PM_SET_SNIFF);
    utility::Message msg_pm_mode_change_sniff(PowerStateMachine::MSG_PM_MODE_CHANGE_SNIFF);
    utility::Message msg_pm_set_subrating_complete(PowerStateMachine::MSG_PM_SET_SUBRATING_COMPLETE);

    EXPECT_TRUE(pPowerActiveActivingState->Dispatch(msg_pm_mode_change_active));
    EXPECT_TRUE(pPowerActiveActivingState->Dispatch(msg_pm_set_active));
    EXPECT_TRUE(pPowerActiveActivingState->Dispatch(msg_pm_set_sniff));
    EXPECT_FALSE(pPowerActiveActivingState->Dispatch(msg_pm_mode_change_sniff));
    EXPECT_FALSE(pPowerActiveActivingState->Dispatch(msg_pm_set_subrating_complete));

    HILOGI("PWState_MachineTest_Dispatch_00200 end");
}

/*
 * @tc.number: PWState_MachineTest_Dispatch_00300
 * @tc.name: Dispatch
 * @tc.desc:
 */
HWTEST_F(PowerStateMachineTest, PWState_MachineTest_Dispatch_00300, TestSize.Level1)
{
    HILOGI("PWState_MachineTest_Dispatch_00300 start");

    utility::Message msg_pm_mode_change_active(PowerStateMachine::MSG_PM_MODE_CHANGE_ACTIVE);
    utility::Message msg_pm_set_active(PowerStateMachine::MSG_PM_SET_ACTIVE);
    utility::Message msg_pm_set_sniff(PowerStateMachine::MSG_PM_SET_SNIFF);
    utility::Message msg_pm_mode_change_sniff(PowerStateMachine::MSG_PM_MODE_CHANGE_SNIFF);
    utility::Message msg_pm_set_subrating_complete(PowerStateMachine::MSG_PM_SET_SUBRATING_COMPLETE);

    EXPECT_TRUE(pPowerActiveSniffingState->Dispatch(msg_pm_mode_change_active));
    EXPECT_TRUE(pPowerActiveSniffingState->Dispatch(msg_pm_set_active));
    EXPECT_TRUE(pPowerActiveSniffingState->Dispatch(msg_pm_set_sniff));
    EXPECT_FALSE(pPowerActiveSniffingState->Dispatch(msg_pm_mode_change_sniff));
    EXPECT_TRUE(pPowerActiveSniffingState->Dispatch(msg_pm_set_subrating_complete));

HILOGI("PWState_MachineTest_Dispatch_00300 end");
}

/*
 * @tc.number: PWState_MachineTest_Dispatch_00400
 * @tc.name: Dispatch
 * @tc.desc:
 */
HWTEST_F(PowerStateMachineTest, PWState_MachineTest_Dispatch_00400, TestSize.Level1)
{
    HILOGI("PWState_MachineTest_Dispatch_00400 start");

    utility::Message msg_pm_mode_change_active(PowerStateMachine::MSG_PM_MODE_CHANGE_ACTIVE);
    utility::Message msg_pm_set_active(PowerStateMachine::MSG_PM_SET_ACTIVE);
    utility::Message msg_pm_set_sniff(PowerStateMachine::MSG_PM_SET_SNIFF);
    utility::Message msg_pm_mode_change_sniff(PowerStateMachine::MSG_PM_MODE_CHANGE_SNIFF);
    utility::Message msg_pm_set_subrating_complete(PowerStateMachine::MSG_PM_SET_SUBRATING_COMPLETE);

    EXPECT_TRUE(pPowerSniffState->Dispatch(msg_pm_mode_change_active));
    EXPECT_TRUE(pPowerSniffState->Dispatch(msg_pm_set_active));
    EXPECT_TRUE(pPowerSniffState->Dispatch(msg_pm_set_sniff));
    EXPECT_FALSE(pPowerSniffState->Dispatch(msg_pm_mode_change_sniff));
    EXPECT_FALSE(pPowerSniffState->Dispatch(msg_pm_set_subrating_complete));

    HILOGI("PWState_MachineTest_Dispatch_00400 end");
}

/*
 * @tc.number: PWState_MachineTest_Dispatch_00500
 * @tc.name: Dispatch
 * @tc.desc:
 */
HWTEST_F(PowerStateMachineTest, PWState_MachineTest_Dispatch_00500, TestSize.Level1)
{
    HILOGI("PWState_MachineTest_Dispatch_00500 start");

    utility::Message msg_pm_mode_change_active(PowerStateMachine::MSG_PM_MODE_CHANGE_ACTIVE);
    utility::Message msg_pm_set_active(PowerStateMachine::MSG_PM_SET_ACTIVE);
    utility::Message msg_pm_set_sniff(PowerStateMachine::MSG_PM_SET_SNIFF);
    utility::Message msg_pm_mode_change_sniff(PowerStateMachine::MSG_PM_MODE_CHANGE_SNIFF);
    utility::Message msg_pm_set_subrating_complete(PowerStateMachine::MSG_PM_SET_SUBRATING_COMPLETE);

    EXPECT_FALSE(pPowerSniffActivingState->Dispatch(msg_pm_mode_change_active));
    EXPECT_TRUE(pPowerSniffActivingState->Dispatch(msg_pm_set_active));
    EXPECT_TRUE(pPowerSniffActivingState->Dispatch(msg_pm_set_sniff));
    EXPECT_TRUE(pPowerSniffActivingState->Dispatch(msg_pm_mode_change_sniff));
    EXPECT_FALSE(pPowerSniffActivingState->Dispatch(msg_pm_set_subrating_complete));

    HILOGI("PWState_MachineTest_Dispatch_00500 end");
}

/*
 * @tc.number: PWState_MachineTest_Dispatch_00600
 * @tc.name: Dispatch
 * @tc.desc:
 */
HWTEST_F(PowerStateMachineTest, PWState_MachineTest_Dispatch_00600, TestSize.Level1)
{
    HILOGI("PWState_MachineTest_Dispatch_00600 start");

    utility::Message msg_pm_mode_change_active(PowerStateMachine::MSG_PM_MODE_CHANGE_ACTIVE);
    utility::Message msg_pm_set_active(PowerStateMachine::MSG_PM_SET_ACTIVE);
    utility::Message msg_pm_set_sniff(PowerStateMachine::MSG_PM_SET_SNIFF);
    utility::Message msg_pm_mode_change_sniff(PowerStateMachine::MSG_PM_MODE_CHANGE_SNIFF);
    utility::Message msg_pm_set_subrating_complete(PowerStateMachine::MSG_PM_SET_SUBRATING_COMPLETE);

    EXPECT_FALSE(pPowerSniffSniffingState->Dispatch(msg_pm_mode_change_active));
    EXPECT_TRUE(pPowerSniffSniffingState->Dispatch(msg_pm_set_active));
    EXPECT_TRUE(pPowerSniffSniffingState->Dispatch(msg_pm_set_sniff));
    EXPECT_TRUE(pPowerSniffSniffingState->Dispatch(msg_pm_mode_change_sniff));
    EXPECT_TRUE(pPowerSniffSniffingState->Dispatch(msg_pm_set_subrating_complete));

    HILOGI("PWState_MachineTest_Dispatch_00600 end");
}

/*
 * @tc.number: PWState_MachineTest_Transition_00200
 * @tc.name: Active transits to A_Sniffing when no power level is requested
 * @tc.desc: verify the else branch of PowerActiveSniffingState::Entry
 */
HWTEST_F(PowerStateMachineTest, PWState_MachineTest_Transition_00200, TestSize.Level1)
{
    HILOGI("PWState_MachineTest_Transition_00200 start");
    PowerStateMachine machine;
    RawAddress addr;
    PowerDevice device(addr);
    machine.Init(device);

    EXPECT_TRUE(machine.ProcessMessage(utility::Message(PowerStateMachine::MSG_PM_SET_SNIFF)));
    ASSERT_NE(machine.GetState(), nullptr);
    EXPECT_EQ(machine.GetState()->Name(), ACTIV_SNIFFING_STATE);
    HILOGI("PWState_MachineTest_Transition_00200 end");
}

/*
 * @tc.number: PWState_MachineTest_SniffActiving_00100
 * @tc.name: Sniff transits to S_Activing and then to S_Sniffing
 * @tc.desc: verify the dispatch matrix of PowerSniffActivingState
 */
HWTEST_F(PowerStateMachineTest, PWState_MachineTest_SniffActiving_00100, TestSize.Level1)
{
    HILOGI("PWState_MachineTest_SniffActiving_00100 start");
    PowerStateMachine machine;
    RawAddress addr;
    PowerDevice device(addr);
    machine.Init(device);

    EXPECT_TRUE(machine.ProcessMessage(utility::Message(PowerStateMachine::MSG_PM_MODE_CHANGE_SNIFF)));
    ASSERT_NE(machine.GetState(), nullptr);
    EXPECT_EQ(machine.GetState()->Name(), SNIFF_STATE);

    EXPECT_TRUE(machine.ProcessMessage(utility::Message(PowerStateMachine::MSG_PM_SET_ACTIVE)));
    EXPECT_EQ(machine.GetState()->Name(), SNIFF_ACTIVING_STATE);

    EXPECT_TRUE(machine.ProcessMessage(utility::Message(PowerStateMachine::MSG_PM_SET_SNIFF)));
    EXPECT_EQ(machine.GetState()->Name(), SNIFF_SNIFFING_STATE);
    HILOGI("PWState_MachineTest_SniffActiving_00100 end");
}

static void SetSniffLevels(PowerDevice &device, PowerSsrLevel requestSsr, PowerModeLevel requestMode,
    PowerSsrLevel controlSsr, PowerModeLevel controlMode)
{
    device.SetRequestPowerLevel(requestSsr, requestMode);
    device.UpdateControlSniffSubrating(controlSsr);
    device.UpdatecontrolPowerLevel(controlMode);
}

static void EnterSniffSniffingState(PowerStateMachine &machine)
{
    EXPECT_TRUE(machine.ProcessMessage(utility::Message(PowerStateMachine::MSG_PM_MODE_CHANGE_SNIFF)));
    EXPECT_TRUE(machine.ProcessMessage(utility::Message(PowerStateMachine::MSG_PM_SET_ACTIVE)));
    EXPECT_TRUE(machine.ProcessMessage(utility::Message(PowerStateMachine::MSG_PM_SET_SNIFF)));
}


struct SniffLevelCase {
    PowerSsrLevel requestSsr;
    PowerModeLevel requestMode;
    PowerSsrLevel controlSsr;
    PowerModeLevel controlMode;
};

static std::string CheckSniffEntry(PowerSsrLevel requestSsr, PowerModeLevel requestMode, bool activeSniffing)
{
    PowerStateMachine machine;
    RawAddress addr;
    PowerDevice device(addr);
    SetSniffLevels(device, requestSsr, requestMode, PowerSsrLevel::NO_ACTION, PowerModeLevel::NO_ACTION);
    machine.Init(device);
    if (activeSniffing) {
        EXPECT_TRUE(machine.ProcessMessage(utility::Message(PowerStateMachine::MSG_PM_SET_SNIFF)));
    } else {
        EnterSniffSniffingState(machine);
    }
    const auto *state = machine.GetState();
    EXPECT_NE(state, nullptr);
    return state == nullptr ? "" : state->Name();
}

/*
 * @tc.number: PWState_MachineTest_EntryLevels_00100
 * @tc.name: Enter A_Sniffing and S_Sniffing with requested sniff levels
 * @tc.desc: verify both level branches of the PowerActiveSniffingState and PowerSniffSniffingState entries
 */
HWTEST_F(PowerStateMachineTest, PWState_MachineTest_EntryLevels_00100, TestSize.Level1)
{
    HILOGI("PWState_MachineTest_EntryLevels_00100 start");
    EXPECT_EQ(CheckSniffEntry(PowerSsrLevel::SSR1, PowerModeLevel::NO_ACTION, true), ACTIV_SNIFFING_STATE);
    EXPECT_EQ(CheckSniffEntry(PowerSsrLevel::NO_ACTION, PowerModeLevel::LEVEL_LOW, true), ACTIV_SNIFFING_STATE);
    EXPECT_EQ(CheckSniffEntry(PowerSsrLevel::SSR1, PowerModeLevel::NO_ACTION, false), SNIFF_SNIFFING_STATE);
    EXPECT_EQ(CheckSniffEntry(PowerSsrLevel::NO_ACTION, PowerModeLevel::LEVEL_LOW, false), SNIFF_SNIFFING_STATE);
    HILOGI("PWState_MachineTest_EntryLevels_00100 end");
}

/*
 * @tc.number: PWState_MachineTest_ActiveSniffingSetSniff_00100
 * @tc.name: SetSniff on A_Sniffing with different request and control levels
 * @tc.desc: verify every power level comparison branch of PowerActiveSniffingState::Dispatch
 */
HWTEST_F(PowerStateMachineTest, PWState_MachineTest_ActiveSniffingSetSniff_00100, TestSize.Level1)
{
    HILOGI("PWState_MachineTest_ActiveSniffingSetSniff_00100 start");
    PowerStateMachine machine;
    RawAddress addr;
    PowerDevice device(addr);
    machine.Init(device);
    PowerActiveState activeState(machine, device);
    PowerActiveSniffingState sniffingState(machine, device, activeState);
    utility::Message setSniff(PowerStateMachine::MSG_PM_SET_SNIFF);
    const SniffLevelCase cases[] = {
        {PowerSsrLevel::SSR1, PowerModeLevel::NO_ACTION, PowerSsrLevel::NO_ACTION, PowerModeLevel::NO_ACTION},
        {PowerSsrLevel::SSR1, PowerModeLevel::LEVEL_LOW, PowerSsrLevel::SSR1, PowerModeLevel::NO_ACTION},
        {PowerSsrLevel::NO_ACTION, PowerModeLevel::LEVEL_LOW, PowerSsrLevel::NO_ACTION, PowerModeLevel::NO_ACTION},
        {PowerSsrLevel::SSR2, PowerModeLevel::LEVEL_LOW, PowerSsrLevel::SSR1, PowerModeLevel::LEVEL_LOW},
        {PowerSsrLevel::SSR1, PowerModeLevel::LEVEL_LOW, PowerSsrLevel::SSR1, PowerModeLevel::LEVEL_LOW},
        {PowerSsrLevel::NO_ACTION, PowerModeLevel::NO_ACTION, PowerSsrLevel::NO_ACTION, PowerModeLevel::LEVEL_LOW},
    };
    for (const auto &item : cases) {
        SetSniffLevels(device, item.requestSsr, item.requestMode, item.controlSsr, item.controlMode);
        EXPECT_TRUE(sniffingState.Dispatch(setSniff));
        const auto *state = machine.GetState();
        ASSERT_NE(state, nullptr);
        EXPECT_EQ(state->Name(), ACTIVE_STATE);
    }
    EXPECT_FALSE(sniffingState.Dispatch(utility::Message(100)));
    EXPECT_EQ(machine.GetState()->Name(), ACTIVE_STATE);
    HILOGI("PWState_MachineTest_ActiveSniffingSetSniff_00100 end");
}

static std::string CheckActiveSniffingSubrating(PowerSsrLevel requestSsr, PowerModeLevel requestMode,
    PowerSsrLevel controlSsr, PowerModeLevel controlMode)
{
    PowerStateMachine machine;
    RawAddress addr;
    PowerDevice device(addr);
    machine.Init(device);
    PowerActiveState activeState(machine, device);
    PowerActiveSniffingState sniffingState(machine, device, activeState);
    SetSniffLevels(device, requestSsr, requestMode, controlSsr, controlMode);
    EXPECT_TRUE(sniffingState.Dispatch(utility::Message(PowerStateMachine::MSG_PM_SET_SUBRATING_COMPLETE)));
    const auto *state = machine.GetState();
    EXPECT_NE(state, nullptr);
    return state == nullptr ? "" : state->Name();
}

/*
 * @tc.number: PWState_MachineTest_ActiveSniffingSubrating_00100
 * @tc.name: Subrating complete on A_Sniffing with active and finished request levels
 * @tc.desc: verify both branches of the subrating complete handler
 */
HWTEST_F(PowerStateMachineTest, PWState_MachineTest_ActiveSniffingSubrating_00100, TestSize.Level1)
{
    HILOGI("PWState_MachineTest_ActiveSniffingSubrating_00100 start");
    EXPECT_EQ(CheckActiveSniffingSubrating(PowerSsrLevel::NO_ACTION, PowerModeLevel::LEVEL_LOW,
        PowerSsrLevel::NO_ACTION, PowerModeLevel::NO_ACTION), ACTIVE_STATE);
    EXPECT_EQ(CheckActiveSniffingSubrating(PowerSsrLevel::NO_ACTION, PowerModeLevel::LEVEL_LOW,
        PowerSsrLevel::NO_ACTION, PowerModeLevel::LEVEL_LOW), SNIFF_STATE);
    EXPECT_EQ(CheckActiveSniffingSubrating(PowerSsrLevel::NO_ACTION, PowerModeLevel::NO_ACTION,
        PowerSsrLevel::NO_ACTION, PowerModeLevel::LEVEL_LOW), SNIFF_STATE);
    HILOGI("PWState_MachineTest_ActiveSniffingSubrating_00100 end");
}

/*
 * @tc.number: PWState_MachineTest_SniffSniffingSetSniff_00100
 * @tc.name: SetSniff on S_Sniffing with different request and control levels
 * @tc.desc: verify every power level comparison branch of PowerSniffSniffingState::Dispatch
 */
HWTEST_F(PowerStateMachineTest, PWState_MachineTest_SniffSniffingSetSniff_00100, TestSize.Level1)
{
    HILOGI("PWState_MachineTest_SniffSniffingSetSniff_00100 start");
    PowerStateMachine machine;
    RawAddress addr;
    PowerDevice device(addr);
    machine.Init(device);
    EnterSniffSniffingState(machine);
    const auto *startState = machine.GetState();
    ASSERT_NE(startState, nullptr);
    EXPECT_EQ(startState->Name(), SNIFF_SNIFFING_STATE);
    PowerSniffState sniffState(machine, device);
    PowerSniffSniffingState sniffingState(machine, device, sniffState);
    utility::Message setSniff(PowerStateMachine::MSG_PM_SET_SNIFF);
    const SniffLevelCase cases[] = {
        {PowerSsrLevel::SSR1, PowerModeLevel::NO_ACTION, PowerSsrLevel::NO_ACTION, PowerModeLevel::NO_ACTION},
        {PowerSsrLevel::SSR1, PowerModeLevel::LEVEL_LOW, PowerSsrLevel::SSR1, PowerModeLevel::NO_ACTION},
        {PowerSsrLevel::NO_ACTION, PowerModeLevel::LEVEL_LOW, PowerSsrLevel::NO_ACTION, PowerModeLevel::NO_ACTION},
        {PowerSsrLevel::SSR1, PowerModeLevel::NO_ACTION, PowerSsrLevel::SSR1, PowerModeLevel::NO_ACTION},
        {PowerSsrLevel::NO_ACTION, PowerModeLevel::NO_ACTION, PowerSsrLevel::NO_ACTION, PowerModeLevel::LEVEL_LOW},
    };
    for (const auto &item : cases) {
        SetSniffLevels(device, item.requestSsr, item.requestMode, item.controlSsr, item.controlMode);
        EXPECT_TRUE(sniffingState.Dispatch(setSniff));
        EXPECT_EQ(machine.GetState()->Name(), SNIFF_SNIFFING_STATE);
    }
    EXPECT_FALSE(sniffingState.Dispatch(utility::Message(100)));
    EXPECT_EQ(machine.GetState()->Name(), SNIFF_SNIFFING_STATE);
    HILOGI("PWState_MachineTest_SniffSniffingSetSniff_00100 end");
}

static std::string CheckSniffSniffingSubrating(PowerSsrLevel requestSsr, PowerModeLevel requestMode,
    PowerSsrLevel controlSsr, PowerModeLevel controlMode)
{
    PowerStateMachine machine;
    RawAddress addr;
    PowerDevice device(addr);
    machine.Init(device);
    EnterSniffSniffingState(machine);
    PowerSniffState sniffState(machine, device);
    PowerSniffSniffingState sniffingState(machine, device, sniffState);
    SetSniffLevels(device, requestSsr, requestMode, controlSsr, controlMode);
    EXPECT_TRUE(sniffingState.Dispatch(utility::Message(PowerStateMachine::MSG_PM_SET_SUBRATING_COMPLETE)));
    const auto *state = machine.GetState();
    EXPECT_NE(state, nullptr);
    return state == nullptr ? "" : state->Name();
}

/*
 * @tc.number: PWState_MachineTest_SniffSniffingSubrating_00100
 * @tc.name: Subrating complete on S_Sniffing with active and finished request levels
 * @tc.desc: verify both branches of the subrating complete handler on the sniffing state
 */
HWTEST_F(PowerStateMachineTest, PWState_MachineTest_SniffSniffingSubrating_00100, TestSize.Level1)
{
    HILOGI("PWState_MachineTest_SniffSniffingSubrating_00100 start");
    EXPECT_EQ(CheckSniffSniffingSubrating(PowerSsrLevel::NO_ACTION, PowerModeLevel::LEVEL_LOW,
        PowerSsrLevel::NO_ACTION, PowerModeLevel::NO_ACTION), SNIFF_SNIFFING_STATE);
    EXPECT_EQ(CheckSniffSniffingSubrating(PowerSsrLevel::NO_ACTION, PowerModeLevel::LEVEL_LOW,
        PowerSsrLevel::NO_ACTION, PowerModeLevel::LEVEL_LOW), SNIFF_STATE);
    EXPECT_EQ(CheckSniffSniffingSubrating(PowerSsrLevel::NO_ACTION, PowerModeLevel::NO_ACTION,
        PowerSsrLevel::NO_ACTION, PowerModeLevel::LEVEL_LOW), SNIFF_STATE);
    HILOGI("PWState_MachineTest_SniffSniffingSubrating_00100 end");
}

static std::string CheckSniffSetSniff(PowerSsrLevel requestSsr, PowerModeLevel requestMode,
    PowerSsrLevel controlSsr, PowerModeLevel controlMode)
{
    PowerStateMachine machine;
    RawAddress addr;
    PowerDevice device(addr);
    machine.Init(device);
    EXPECT_TRUE(machine.ProcessMessage(utility::Message(PowerStateMachine::MSG_PM_MODE_CHANGE_SNIFF)));
    const auto *state = machine.GetState();
    EXPECT_NE(state, nullptr);
    if (state == nullptr || state->Name() != SNIFF_STATE) {
        return "";
    }
    PowerSniffState sniffState(machine, device);
    SetSniffLevels(device, requestSsr, requestMode, controlSsr, controlMode);
    EXPECT_TRUE(sniffState.Dispatch(utility::Message(PowerStateMachine::MSG_PM_SET_SNIFF)));
    const auto *newState = machine.GetState();
    EXPECT_NE(newState, nullptr);
    return newState == nullptr ? "" : newState->Name();
}

/*
 * @tc.number: PWState_MachineTest_SniffSetSniff_00100
 * @tc.name: SetSniff on Sniff with a pending request level
 * @tc.desc: verify both branches of the PowerSniffState set sniff handler
 */
HWTEST_F(PowerStateMachineTest, PWState_MachineTest_SniffSetSniff_00100, TestSize.Level1)
{
    HILOGI("PWState_MachineTest_SniffSetSniff_00100 start");
    EXPECT_EQ(CheckSniffSetSniff(PowerSsrLevel::NO_ACTION, PowerModeLevel::LEVEL_LOW,
        PowerSsrLevel::NO_ACTION, PowerModeLevel::NO_ACTION), SNIFF_SNIFFING_STATE);
    EXPECT_EQ(CheckSniffSetSniff(PowerSsrLevel::NO_ACTION, PowerModeLevel::NO_ACTION,
        PowerSsrLevel::NO_ACTION, PowerModeLevel::NO_ACTION), SNIFF_STATE);
    HILOGI("PWState_MachineTest_SniffSetSniff_00100 end");
}
}  // namespace bluetooth
}  // namespace OHOS
