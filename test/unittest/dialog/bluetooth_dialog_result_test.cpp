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

#include "bluetooth_log.h"
#include "bluetooth_errorcode.h"
#include "bluetooth_def.h"
#include "dialog_result.h"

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
    const std::string address = "00:11:22:33:44:55";
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog(address));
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
 * @tc.desc: verify cancel pair dialog session serialization
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_008, TestSize.Level1)
{
    HILOGI("dialog_result_008 enter");
    const std::string address = "00:11:22:33:44:55";
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog(address));
    EXPECT_FALSE(g_dialogResult->BeginCancelPairDialog(address));
    g_dialogResult->EndCancelPairDialog();
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog(address));
    g_dialogResult->EndCancelPairDialog();
    HILOGI("dialog_result_008 end");
}

/**
 * @tc.name: dialog_result_009
 * @tc.desc: verify abort of cancel pair dialog session
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_009, TestSize.Level1)
{
    HILOGI("dialog_result_009 enter");
    const std::string address = "00:11:22:33:44:55";
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog(address));
    g_dialogResult->AbortCancelPairDialog(address, BT_ERR_UNPAIRED_DEVICE);
    EXPECT_EQ(g_dialogResult->HandleCancelPairDialogResult(), BT_ERR_UNPAIRED_DEVICE);
    g_dialogResult->EndCancelPairDialog();
    HILOGI("dialog_result_009 end");
}

/**
 * @tc.name: dialog_result_010
 * @tc.desc: verify abort only matches the active session address
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_010, TestSize.Level1)
{
    HILOGI("dialog_result_010 enter");
    const std::string address = "00:11:22:33:44:55";
    const std::string otherAddress = "00:11:22:33:44:66";
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog(address));
    g_dialogResult->AbortCancelPairDialog(otherAddress, BT_ERR_UNPAIRED_DEVICE);
    g_dialogResult->NotifyCancelPairDialogResult(
        static_cast<uint32_t>(DialogBoxType::BLUETOOTH_UNPAIR), true);
    EXPECT_EQ(g_dialogResult->HandleCancelPairDialogResult(), BT_ERR_DIALOG_FOR_USER_CONFIRM);
    g_dialogResult->EndCancelPairDialog();
    HILOGI("dialog_result_010 end");
}

/**
 * @tc.name: dialog_result_011
 * @tc.desc: verify a new session can start after End and ignores earlier state
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_011, TestSize.Level1)
{
    HILOGI("dialog_result_011 enter");
    const std::string address = "00:11:22:33:44:55";
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog(address));
    g_dialogResult->NotifyCancelPairDialogResult(
        static_cast<uint32_t>(DialogBoxType::BLUETOOTH_UNPAIR), false);
    g_dialogResult->EndCancelPairDialog();
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog(address));
    g_dialogResult->NotifyCancelPairDialogResult(
        static_cast<uint32_t>(DialogBoxType::BLUETOOTH_UNPAIR), true);
    EXPECT_EQ(g_dialogResult->HandleCancelPairDialogResult(), BT_ERR_DIALOG_FOR_USER_CONFIRM);
    g_dialogResult->EndCancelPairDialog();
    HILOGI("dialog_result_011 end");
}
/**
 * @tc.name: dialog_result_012
 * @tc.desc: verify the confirmed session is retained until End
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_012, TestSize.Level1)
{
    HILOGI("dialog_result_012 enter");
    const std::string address = "00:11:22:33:44:55";
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog(address));
    g_dialogResult->NotifyCancelPairDialogResult(
        static_cast<uint32_t>(DialogBoxType::BLUETOOTH_UNPAIR), true);
    EXPECT_EQ(g_dialogResult->HandleCancelPairDialogResult(), BT_ERR_DIALOG_FOR_USER_CONFIRM);
    EXPECT_FALSE(g_dialogResult->BeginCancelPairDialog(address));
    g_dialogResult->EndCancelPairDialog();
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog(address));
    g_dialogResult->EndCancelPairDialog();
    HILOGI("dialog_result_012 end");
}

/**
 * @tc.name: dialog_result_013
 * @tc.desc: verify abort/no-session edge cases do not block a new session
 * @tc.type: FUNC
 */
HWTEST_F(DialogResultTest, dialog_result_013, TestSize.Level1)
{
    HILOGI("dialog_result_013 enter");
    const std::string address = "00:11:22:33:44:55";
    g_dialogResult->AbortCancelPairDialog(address, BT_ERR_UNPAIRED_DEVICE);
    g_dialogResult->NotifyCancelPairDialogResult(
        static_cast<uint32_t>(DialogBoxType::BLUETOOTH_UNPAIR), true);
    EXPECT_TRUE(g_dialogResult->BeginCancelPairDialog(address));
    g_dialogResult->AbortCancelPairDialog(address, BT_ERR_UNPAIRED_DEVICE);
    EXPECT_EQ(g_dialogResult->HandleCancelPairDialogResult(), BT_ERR_UNPAIRED_DEVICE);
    g_dialogResult->EndCancelPairDialog();
    HILOGI("dialog_result_013 end");
}
}  // namespace bluetooth
}  // namespace OHOS