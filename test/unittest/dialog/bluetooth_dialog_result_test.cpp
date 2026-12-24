/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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
#include <cstdint>
#include <thread>

#include "bluetooth_log.h"
#include "bluetooth_errorcode.h"
#include "bluetooth_def.h"
#include "dialog_result.h"

constexpr auto WAIT_300MS = std::chrono::milliseconds(300);
constexpr int64_t MAX_IMMEDIATE_RETURN_MS = 1000;

using namespace testing;
using namespace testing::ext;
using namespace OHOS::Bluetooth;

namespace OHOS {
namespace bluetooth {

std::shared_ptr<DialogResult> g_dialogResult = nullptr;

class DialogResultTest : public testing::Test {
public:
    static void SetUpTestCase()
    {}
    static void TearDownTestCase()
    {}

    void SetUp()
    {
        g_dialogResult = std::make_shared<DialogResult>();
    }
    void TearDown()
    {
        g_dialogResult = nullptr;
    }
};

/**
 * @tc.name: dialog_result_001
 * @tc.desc: Handle bluetooth switch dialog result.
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_001, TestSize.Level1)
{
    HILOGI("dialog_result_001 enter");
    bool isAsync = false;
    EXPECT_TRUE(g_dialogResult != nullptr);
    EXPECT_EQ(g_dialogResult->HandleBluetoothSwitchDialogResult(isAsync), BT_ERR_DIALOG_FOR_USER_CONFIRM);
    HILOGI("dialog_result_001 end");
}

/**
 * @tc.name: dialog_result_002
 * @tc.desc: Handle bluetooth switch dialog result.
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_002, TestSize.Level1)
{
    HILOGI("dialog_result_002 enter");
    bool isAsync = true;
    EXPECT_TRUE(g_dialogResult != nullptr);
    EXPECT_EQ(g_dialogResult->HandleBluetoothSwitchDialogResult(isAsync), BT_ERR_DIALOG_FOR_USER_NOT_RESPOND);
    HILOGI("dialog_result_002 end");
}

/**
 * @tc.name: dialog_result_003
 * @tc.desc: Wait for bluetooth switch dialog result.
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_003, TestSize.Level1)
{
    HILOGI("dialog_result_003 enter");
    EXPECT_TRUE(g_dialogResult != nullptr);
    g_dialogResult->IsDialogResultReceived(true);
    g_dialogResult->WaitAdapterManagerDialogResultComplete();
    EXPECT_EQ(g_dialogResult->GetIsDialogResultReceived(), true);
    HILOGI("dialog_result_003 end");
}

/**
 * @tc.name: dialog_result_004
 * @tc.desc: Wait for bluetooth switch dialog result.
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_004, TestSize.Level1)
{
    HILOGI("dialog_result_004 enter");
    EXPECT_TRUE(g_dialogResult != nullptr);
    g_dialogResult->IsDialogResultReceived(false);
    g_dialogResult->WaitAdapterManagerDialogResultComplete();
    EXPECT_EQ(g_dialogResult->GetIsDialogResultReceived(), false);
    HILOGI("dialog_result_004 end");
}

/**
 * @tc.name: dialog_result_005
 * @tc.desc: Get and set dialog result.
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_005, TestSize.Level1)
{
    HILOGI("dialog_result_005 enter");
    EXPECT_TRUE(g_dialogResult != nullptr);
    g_dialogResult->SetDialogResult(false);
    EXPECT_EQ(g_dialogResult->GetDialogResult(), false);
    HILOGI("dialog_result_005 end");
}

/**
 * @tc.name: dialog_result_006
 * @tc.desc: verify NotifyBluetoothSwitchDialogResult type-based routing
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_006, TestSize.Level1)
{
    HILOGI("dialog_result_006 enter");
    EXPECT_TRUE(g_dialogResult != nullptr);
    g_dialogResult->IsDialogResultReceived(false);
    g_dialogResult->SetDialogResult(false);
    // BLUETOOTH_UNPAIR notify should not affect switch state
    g_dialogResult->NotifyBluetoothSwitchDialogResult(
        static_cast<uint32_t>(DialogBoxType::BLUETOOTH_UNPAIR), true);
    EXPECT_FALSE(g_dialogResult->GetIsDialogResultReceived());
    // BLUETOOTH_SWITCH notify should flip switch state
    g_dialogResult->NotifyBluetoothSwitchDialogResult(
        static_cast<uint32_t>(DialogBoxType::BLUETOOTH_SWITCH), true);
    EXPECT_TRUE(g_dialogResult->GetIsDialogResultReceived());
    EXPECT_TRUE(g_dialogResult->GetDialogResult());
    HILOGI("dialog_result_006 end");
}
 
/**
 * @tc.name: dialog_result_007
 * @tc.desc: verify NotifyCancelPairDialogResult type filtering and session result
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_007, TestSize.Level1)
{
    HILOGI("dialog_result_007 enter");
    EXPECT_TRUE(g_dialogResult != nullptr);
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog());
    // non-BLUETOOTH_UNPAIR type should be ignored
    g_dialogResult->NotifyCancelPairDialogResult(
        static_cast<uint32_t>(DialogBoxType::BLUETOOTH_SWITCH), true);
    // BLUETOOTH_UNPAIR type should update the session result
    g_dialogResult->NotifyCancelPairDialogResult(
        static_cast<uint32_t>(DialogBoxType::BLUETOOTH_UNPAIR), false);
    EXPECT_EQ(g_dialogResult->HandleCancelPairDialogResult(), BT_ERR_DIALOG_FOR_USER_REFUSE);
    g_dialogResult->EndCancelPairDialog();
    HILOGI("dialog_result_007 end");
}

/**
 * @tc.name: dialog_result_008
 * @tc.desc: Async switch dialog returns confirm or refuse depending on the user choice received while waiting.
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_008, TestSize.Level1)
{
    HILOGI("dialog_result_008 enter");
    std::shared_ptr<DialogResult> result = g_dialogResult;
    std::thread accept([result]() {
        std::this_thread::sleep_for(WAIT_300MS);
        result->NotifyBluetoothSwitchDialogResult(static_cast<uint32_t>(DialogBoxType::BLUETOOTH_SWITCH), true);
    });
    EXPECT_EQ(result->HandleBluetoothSwitchDialogResult(true), BT_ERR_DIALOG_FOR_USER_CONFIRM);
    accept.join();
    EXPECT_TRUE(result->GetIsDialogResultReceived());
    EXPECT_TRUE(result->GetDialogResult());
    std::thread refuse([result]() {
        std::this_thread::sleep_for(WAIT_300MS);
        result->NotifyBluetoothSwitchDialogResult(static_cast<uint32_t>(DialogBoxType::BLUETOOTH_SWITCH), false);
    });
    EXPECT_EQ(result->HandleBluetoothSwitchDialogResult(true), BT_ERR_DIALOG_FOR_USER_REFUSE);
    refuse.join();
    EXPECT_TRUE(result->GetIsDialogResultReceived());
    EXPECT_FALSE(result->GetDialogResult());
    HILOGI("dialog_result_008 end");
}

/**
 * @tc.name: dialog_result_009
 * @tc.desc: Cancel pair dialog returns confirm or refuse depending on the user choice received while waiting.
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_009, TestSize.Level1)
{
    HILOGI("dialog_result_009 enter");
    std::shared_ptr<DialogResult> result = g_dialogResult;
    EXPECT_TRUE(result->BeginCancelPairDialog());
    std::thread accept([result]() {
        std::this_thread::sleep_for(WAIT_300MS);
        result->NotifyCancelPairDialogResult(static_cast<uint32_t>(DialogBoxType::BLUETOOTH_UNPAIR), true);
    });
    EXPECT_EQ(result->HandleCancelPairDialogResult(), BT_ERR_DIALOG_FOR_USER_CONFIRM);
    accept.join();
    result->EndCancelPairDialog();

    EXPECT_TRUE(result->BeginCancelPairDialog());
    std::thread refuse([result]() {
        std::this_thread::sleep_for(WAIT_300MS);
        result->NotifyCancelPairDialogResult(static_cast<uint32_t>(DialogBoxType::BLUETOOTH_UNPAIR), false);
    });
    EXPECT_EQ(result->HandleCancelPairDialogResult(), BT_ERR_DIALOG_FOR_USER_REFUSE);
    refuse.join();
    result->EndCancelPairDialog();
    HILOGI("dialog_result_009 end");
}

/**
 * @tc.name: dialog_result_010
 * @tc.desc: A cancel pair result received before waiting returns immediately instead of waiting for the timeout.
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_010, TestSize.Level1)
{
    HILOGI("dialog_result_010 enter");
    std::shared_ptr<DialogResult> result = g_dialogResult;
    result->IsDialogResultReceived(false);
    result->SetDialogResult(false);
    EXPECT_TRUE(result->BeginCancelPairDialog());
    result->NotifyCancelPairDialogResult(static_cast<uint32_t>(DialogBoxType::BLUETOOTH_UNPAIR), true);
    auto start = std::chrono::steady_clock::now();
    result->WaitCancelPairDialogResultComplete();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start).count();
    EXPECT_LT(elapsed, MAX_IMMEDIATE_RETURN_MS);
    EXPECT_FALSE(result->GetIsDialogResultReceived());
    EXPECT_FALSE(result->GetDialogResult());
    result->EndCancelPairDialog();
    HILOGI("dialog_result_010 end");
}

/**
 * @tc.name: dialog_result_011
 * @tc.desc: verify cancel pair dialog session serialization
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_011, TestSize.Level1)
{
    HILOGI("dialog_result_011 enter");
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog());
    EXPECT_FALSE(g_dialogResult->BeginCancelPairDialog());
    g_dialogResult->EndCancelPairDialog();
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog());
    g_dialogResult->EndCancelPairDialog();
    HILOGI("dialog_result_011 end");
}

/**
 * @tc.name: dialog_result_012
 * @tc.desc: verify End releases the cancel pair dialog session
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_012, TestSize.Level1)
{
    HILOGI("dialog_result_012 enter");
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog());
    g_dialogResult->EndCancelPairDialog();
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog());
    g_dialogResult->EndCancelPairDialog();
    HILOGI("dialog_result_012 end");
}

/**
 * @tc.name: dialog_result_013
 * @tc.desc: verify no-session notification is ignored before a new session
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_013, TestSize.Level1)
{
    HILOGI("dialog_result_013 enter");
    g_dialogResult->NotifyCancelPairDialogResult(
        static_cast<uint32_t>(DialogBoxType::BLUETOOTH_UNPAIR), true);
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog());
    g_dialogResult->NotifyCancelPairDialogResult(
        static_cast<uint32_t>(DialogBoxType::BLUETOOTH_UNPAIR), true);
    EXPECT_EQ(g_dialogResult->HandleCancelPairDialogResult(), BT_ERR_DIALOG_FOR_USER_CONFIRM);
    g_dialogResult->EndCancelPairDialog();
    HILOGI("dialog_result_013 end");
}

/**
 * @tc.name: dialog_result_014
 * @tc.desc: verify a new session can start after End and ignores earlier state
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_014, TestSize.Level1)
{
    HILOGI("dialog_result_014 enter");
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog());
    g_dialogResult->NotifyCancelPairDialogResult(
        static_cast<uint32_t>(DialogBoxType::BLUETOOTH_UNPAIR), false);
    g_dialogResult->EndCancelPairDialog();
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog());
    g_dialogResult->NotifyCancelPairDialogResult(
        static_cast<uint32_t>(DialogBoxType::BLUETOOTH_UNPAIR), true);
    EXPECT_EQ(g_dialogResult->HandleCancelPairDialogResult(), BT_ERR_DIALOG_FOR_USER_CONFIRM);
    g_dialogResult->EndCancelPairDialog();
    HILOGI("dialog_result_014 end");
}
/**
 * @tc.name: dialog_result_015
 * @tc.desc: verify the confirmed session is retained until End
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_015, TestSize.Level1)
{
    HILOGI("dialog_result_015 enter");
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog());
    g_dialogResult->NotifyCancelPairDialogResult(
        static_cast<uint32_t>(DialogBoxType::BLUETOOTH_UNPAIR), true);
    EXPECT_EQ(g_dialogResult->HandleCancelPairDialogResult(), BT_ERR_DIALOG_FOR_USER_CONFIRM);
    EXPECT_FALSE(g_dialogResult->BeginCancelPairDialog());
    g_dialogResult->EndCancelPairDialog();
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog());
    g_dialogResult->EndCancelPairDialog();
    HILOGI("dialog_result_015 end");
}
}  // namespace bluetooth
}  // namespace OHOS