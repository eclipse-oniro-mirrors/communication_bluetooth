/*
 * Copyright (C) 2026 Huawei Device Co., Ltd.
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

#include <cerrno>
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

#include "bluetooth_errorcode.h"
#include "bluetooth_hw_interface.h"
#include "bluetooth_log.h"
#include "hci_snoop_manager.h"
#include "hw_bt_hwif.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace bluetooth {

namespace {
constexpr int32_t OWNER_UID = 1001;
constexpr int32_t OWNER_PID = 2001;
constexpr int32_t SAME_APP_OTHER_PID = 2002;
constexpr int32_t OTHER_APP_UID = 1002;
constexpr int32_t OTHER_APP_PID = 2003;

int32_t g_startRet = 0;
int g_stackFd = -1;
int g_startInvocations = 0;
int g_stopInvocations = 0;
bool g_stackActive = false;

int FakeStartSnoopStreamCapture(int streamFd)
{
    ++g_startInvocations;
    g_stackFd = streamFd;
    if (g_startRet == 0) {
        g_stackActive = true;
    }
    return g_startRet;
}

void FakeStopSnoopStreamCapture()
{
    ++g_stopInvocations;
    g_stackActive = false;
    if (g_stackFd >= 0) {
        close(g_stackFd);
        g_stackFd = -1;
    }
}

bool FakeIsSnoopStreamCaptureActive()
{
    return g_stackActive;
}

// Simulates the stack stopping the stream on its own: it closes the descriptor it was
// given and flips its active flag, without going through HciSnoopManager::StopCapture().
void SimulateStackAbnormalStop(void)
{
    g_stackActive = false;
    if (g_stackFd >= 0) {
        close(g_stackFd);
        g_stackFd = -1;
    }
}

void ResetFake(void)
{
    g_startRet = 0;
    g_stackFd = -1;
    g_startInvocations = 0;
    g_stopInvocations = 0;
    g_stackActive = false;
}

bthwif_interface_t g_snoopHwif = {};
bthwif_interface_t g_legacyHwif = {};
}  // namespace

class HciSnoopManagerTest : public testing::Test {
public:
    static void SetUpTestSuite(void)
    {
        g_snoopHwif.size = sizeof(bthwif_interface_t);
        g_snoopHwif.hwStartSnoopStreamCapture = FakeStartSnoopStreamCapture;
        g_snoopHwif.hwStopSnoopStreamCapture = FakeStopSnoopStreamCapture;
        g_snoopHwif.hwIsSnoopStreamCaptureActive = FakeIsSnoopStreamCaptureActive;
    }
    static void TearDownTestSuite(void)
    {
        BluetoothHwInterface::GetInstance()->SetBtHwInterface(nullptr);
    }
    void SetUp(void)
    {
        BluetoothHwInterface::GetInstance()->SetBtHwInterface(&g_snoopHwif);
        // Drop any session left behind by a previous case (g_stackFd is still valid here).
        HciSnoopManager::GetInstance()->OnAdapterDisabled();
        ResetFake();
    }
    void TearDown(void)
    {
        HciSnoopManager::GetInstance()->OnAdapterDisabled();
        BluetoothHwInterface::GetInstance()->SetBtHwInterface(nullptr);
    }
};

/**
 * @tc.name: StartCapture_001
 * @tc.desc: A successful start returns an app fd and hands a different dup to the stack
 * @tc.type: FUNC
 */
HWTEST_F(HciSnoopManagerTest, StartCapture_001, TestSize.Level1)
{
    HILOGI("StartCapture_001 enter");
    int appFd = -1;
    EXPECT_EQ(HciSnoopManager::GetInstance()->StartCapture(appFd, OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);
    EXPECT_GE(appFd, 0);
    EXPECT_GE(g_stackFd, 0);
    EXPECT_NE(appFd, g_stackFd);
    EXPECT_EQ(g_startInvocations, 1);
    EXPECT_EQ(g_stopInvocations, 0);
    EXPECT_TRUE(HciSnoopManager::GetInstance()->IsActive());

    EXPECT_EQ(HciSnoopManager::GetInstance()->StopCapture(OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);
    EXPECT_FALSE(HciSnoopManager::GetInstance()->IsActive());
    close(appFd);
}

/**
 * @tc.name: StartCapture_002
 * @tc.desc: A second start while a session is active is rejected with 2900020
 * @tc.type: FUNC
 */
HWTEST_F(HciSnoopManagerTest, StartCapture_002, TestSize.Level1)
{
    HILOGI("StartCapture_002 enter");
    int firstFd = -1;
    int secondFd = -1;
    EXPECT_EQ(HciSnoopManager::GetInstance()->StartCapture(firstFd, OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);
    EXPECT_EQ(HciSnoopManager::GetInstance()->StartCapture(secondFd, OTHER_APP_UID, OTHER_APP_PID),
        Bluetooth::BT_ERR_SNOOP_SESSION_IN_PROGRESS);
    EXPECT_EQ(secondFd, -1);
    EXPECT_EQ(g_startInvocations, 1);
    EXPECT_TRUE(HciSnoopManager::GetInstance()->IsActive());

    EXPECT_EQ(HciSnoopManager::GetInstance()->StopCapture(OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);
    close(firstFd);
}

/**
 * @tc.name: StartCapture_003
 * @tc.desc: A stack refusal leaves no session and closes the descriptor handed to the stack
 * @tc.type: FUNC
 */
HWTEST_F(HciSnoopManagerTest, StartCapture_003, TestSize.Level1)
{
    HILOGI("StartCapture_003 enter");
    g_startRet = Bluetooth::BT_ERR_INTERNAL_ERROR;
    int appFd = -1;
    EXPECT_EQ(HciSnoopManager::GetInstance()->StartCapture(appFd, OWNER_UID, OWNER_PID),
        Bluetooth::BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(appFd, -1);
    EXPECT_FALSE(HciSnoopManager::GetInstance()->IsActive());
    EXPECT_EQ(g_startInvocations, 1);
    EXPECT_EQ(g_stopInvocations, 0);
    EXPECT_GE(g_stackFd, 0);
    EXPECT_EQ(fcntl(g_stackFd, F_GETFD), -1);
    EXPECT_EQ(errno, EBADF);
}

/**
 * @tc.name: StartCapture_004
 * @tc.desc: A vendor library without the snoop hooks degrades to 2900099 instead of crashing
 * @tc.type: FUNC
 */
HWTEST_F(HciSnoopManagerTest, StartCapture_004, TestSize.Level1)
{
    HILOGI("StartCapture_004 enter");
    BluetoothHwInterface::GetInstance()->SetBtHwInterface(&g_legacyHwif);
    EXPECT_EQ(BluetoothHwInterface::GetInstance()->HwStartSnoopStreamCapture(0),
        Bluetooth::BT_ERR_INTERNAL_ERROR);
    BluetoothHwInterface::GetInstance()->HwStopSnoopStreamCapture();
    EXPECT_FALSE(BluetoothHwInterface::GetInstance()->HwIsSnoopStreamCaptureActive());

    int appFd = -1;
    EXPECT_EQ(HciSnoopManager::GetInstance()->StartCapture(appFd, OWNER_UID, OWNER_PID),
        Bluetooth::BT_ERR_INTERNAL_ERROR);
    EXPECT_EQ(appFd, -1);
    EXPECT_FALSE(HciSnoopManager::GetInstance()->IsActive());
}

/**
 * @tc.name: StopCapture_001
 * @tc.desc: Stop without a session is an idempotent success without touching the stack
 * @tc.type: FUNC
 */
HWTEST_F(HciSnoopManagerTest, StopCapture_001, TestSize.Level1)
{
    HILOGI("StopCapture_001 enter");
    EXPECT_EQ(HciSnoopManager::GetInstance()->StopCapture(OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);
    EXPECT_EQ(g_stopInvocations, 0);
}

/**
 * @tc.name: StopCapture_002
 * @tc.desc: Another application cannot stop the session (2900021) and the owner still can
 * @tc.type: FUNC
 */
HWTEST_F(HciSnoopManagerTest, StopCapture_002, TestSize.Level1)
{
    HILOGI("StopCapture_002 enter");
    int appFd = -1;
    EXPECT_EQ(HciSnoopManager::GetInstance()->StartCapture(appFd, OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);
    EXPECT_EQ(HciSnoopManager::GetInstance()->StopCapture(OTHER_APP_UID, OTHER_APP_PID),
        Bluetooth::BT_ERR_SNOOP_INITIATED_BY_ANOTHER);
    EXPECT_TRUE(HciSnoopManager::GetInstance()->IsActive());
    EXPECT_EQ(g_stopInvocations, 0);

    EXPECT_EQ(HciSnoopManager::GetInstance()->StopCapture(OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);
    EXPECT_FALSE(HciSnoopManager::GetInstance()->IsActive());
    close(appFd);
}

/**
 * @tc.name: StopCapture_003
 * @tc.desc: A different pid of the same uid is not the owner (2900021); the exact owner can stop
 * @tc.type: FUNC
 */
HWTEST_F(HciSnoopManagerTest, StopCapture_003, TestSize.Level1)
{
    HILOGI("StopCapture_003 enter");
    int appFd = -1;
    EXPECT_EQ(HciSnoopManager::GetInstance()->StartCapture(appFd, OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);
    EXPECT_EQ(HciSnoopManager::GetInstance()->StopCapture(OWNER_UID, SAME_APP_OTHER_PID),
        Bluetooth::BT_ERR_SNOOP_INITIATED_BY_ANOTHER);
    EXPECT_TRUE(HciSnoopManager::GetInstance()->IsActive());
    EXPECT_EQ(HciSnoopManager::GetInstance()->StopCapture(OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);
    EXPECT_FALSE(HciSnoopManager::GetInstance()->IsActive());
    close(appFd);
}

/**
 * @tc.name: StopCapture_004
 * @tc.desc: Repeated stop after a successful stop stays an idempotent success
 * @tc.type: FUNC
 */
HWTEST_F(HciSnoopManagerTest, StopCapture_004, TestSize.Level1)
{
    HILOGI("StopCapture_004 enter");
    int appFd = -1;
    EXPECT_EQ(HciSnoopManager::GetInstance()->StartCapture(appFd, OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);
    EXPECT_EQ(HciSnoopManager::GetInstance()->StopCapture(OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);
    EXPECT_EQ(HciSnoopManager::GetInstance()->StopCapture(OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);
    EXPECT_EQ(g_stopInvocations, 1);
    EXPECT_FALSE(HciSnoopManager::GetInstance()->IsActive());
    close(appFd);
}

/**
 * @tc.name: OnAdapterDisabled_001
 * @tc.desc: Turning the adapter off releases the session and the app end observes EOF
 * @tc.type: FUNC
 */
HWTEST_F(HciSnoopManagerTest, OnAdapterDisabled_001, TestSize.Level1)
{
    HILOGI("OnAdapterDisabled_001 enter");
    int appFd = -1;
    EXPECT_EQ(HciSnoopManager::GetInstance()->StartCapture(appFd, OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);
    EXPECT_TRUE(HciSnoopManager::GetInstance()->IsActive());

    HciSnoopManager::GetInstance()->OnAdapterDisabled();
    EXPECT_FALSE(HciSnoopManager::GetInstance()->IsActive());
    EXPECT_EQ(g_stopInvocations, 1);

    char byte = 0;
    EXPECT_EQ(read(appFd, &byte, 1), 0);
    close(appFd);
}

/**
 * @tc.name: HwInterface_001
 * @tc.desc: The service wrapper forwards start/stop/active to the vendor hooks
 * @tc.type: FUNC
 */
HWTEST_F(HciSnoopManagerTest, HwInterface_001, TestSize.Level1)
{
    HILOGI("HwInterface_001 enter");
    int fds[2] = {-1, -1};
    ASSERT_EQ(socketpair(AF_UNIX, SOCK_STREAM, 0, fds), 0);
    EXPECT_EQ(BluetoothHwInterface::GetInstance()->HwStartSnoopStreamCapture(fds[1]),
        Bluetooth::BT_NO_ERROR);
    EXPECT_EQ(g_startInvocations, 1);
    EXPECT_EQ(g_stackFd, fds[1]);
    EXPECT_TRUE(BluetoothHwInterface::GetInstance()->HwIsSnoopStreamCaptureActive());

    BluetoothHwInterface::GetInstance()->HwStopSnoopStreamCapture();
    EXPECT_EQ(g_stopInvocations, 1);
    EXPECT_FALSE(BluetoothHwInterface::GetInstance()->HwIsSnoopStreamCaptureActive());
    close(fds[0]);
}

/**
 * @tc.name: HwInterface_002
 * @tc.desc: Reject old vendor layout and a session without the query hook.
 * @tc.type: FUNC
 */
HWTEST_F(HciSnoopManagerTest, HwInterface_002, TestSize.Level1)
{
    HILOGI("HwInterface_002 enter");
    g_legacyHwif.size = sizeof(bthwif_interface_t) - 1;
    BluetoothHwInterface::GetInstance()->SetBtHwInterface(&g_legacyHwif);
    EXPECT_EQ(BluetoothHwInterface::GetInstance()->HwStartSnoopStreamCapture(0),
        Bluetooth::BT_ERR_INTERNAL_ERROR);
    EXPECT_FALSE(BluetoothHwInterface::GetInstance()->HwIsSnoopStreamCaptureActive());

    g_snoopHwif.hwIsSnoopStreamCaptureActive = nullptr;
    BluetoothHwInterface::GetInstance()->SetBtHwInterface(&g_snoopHwif);
    EXPECT_EQ(BluetoothHwInterface::GetInstance()->HwStartSnoopStreamCapture(0),
        Bluetooth::BT_ERR_INTERNAL_ERROR);
    g_snoopHwif.hwIsSnoopStreamCaptureActive = FakeIsSnoopStreamCaptureActive;
}

/**
 * @tc.name: StartCapture_005
 * @tc.desc: A stack-side abnormal stop drops the stale session (EOF + next start is allowed)
 * @tc.type: FUNC
 */
HWTEST_F(HciSnoopManagerTest, StartCapture_005, TestSize.Level1)
{
    HILOGI("StartCapture_005 enter");
    int appFd = -1;
    ASSERT_EQ(HciSnoopManager::GetInstance()->StartCapture(appFd, OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);

    SimulateStackAbnormalStop();
    // IsActive reconciles with HwIsSnoopStreamCaptureActive() and closes the retained end.
    EXPECT_FALSE(HciSnoopManager::GetInstance()->IsActive());
    char byte = 0;
    EXPECT_EQ(read(appFd, &byte, 1), 0);

    int newFd = -1;
    EXPECT_EQ(HciSnoopManager::GetInstance()->StartCapture(newFd, OTHER_APP_UID, OTHER_APP_PID),
        Bluetooth::BT_NO_ERROR);
    EXPECT_TRUE(HciSnoopManager::GetInstance()->IsActive());
    EXPECT_EQ(HciSnoopManager::GetInstance()->StopCapture(OTHER_APP_UID, OTHER_APP_PID),
        Bluetooth::BT_NO_ERROR);
    close(appFd);
    close(newFd);
}

/**
 * @tc.name: StartCapture_006
 * @tc.desc: StartCapture itself reconciles a stack-side abnormal stop before creating a new session
 * @tc.type: FUNC
 */
HWTEST_F(HciSnoopManagerTest, StartCapture_006, TestSize.Level1)
{
    HILOGI("StartCapture_006 enter");
    int appFd = -1;
    ASSERT_EQ(HciSnoopManager::GetInstance()->StartCapture(appFd, OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);

    SimulateStackAbnormalStop();
    int newFd = -1;
    EXPECT_EQ(HciSnoopManager::GetInstance()->StartCapture(newFd, OTHER_APP_UID, OTHER_APP_PID),
        Bluetooth::BT_NO_ERROR);
    char byte = 0;
    EXPECT_EQ(read(appFd, &byte, 1), 0);
    EXPECT_TRUE(HciSnoopManager::GetInstance()->IsActive());
    EXPECT_EQ(HciSnoopManager::GetInstance()->StopCapture(OTHER_APP_UID, OTHER_APP_PID),
        Bluetooth::BT_NO_ERROR);
    close(appFd);
    close(newFd);
}

/**
 * @tc.name: StopCapture_005
 * @tc.desc: After a stack-side abnormal stop there is no live session, so any caller gets success
 * @tc.type: FUNC
 */
HWTEST_F(HciSnoopManagerTest, StopCapture_005, TestSize.Level1)
{
    HILOGI("StopCapture_005 enter");
    int appFd = -1;
    ASSERT_EQ(HciSnoopManager::GetInstance()->StartCapture(appFd, OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);

    SimulateStackAbnormalStop();
    EXPECT_EQ(HciSnoopManager::GetInstance()->StopCapture(OTHER_APP_UID, OTHER_APP_PID),
        Bluetooth::BT_NO_ERROR);
    EXPECT_FALSE(HciSnoopManager::GetInstance()->IsActive());
    close(appFd);
}

/**
 * @tc.name: StopCapture_006
 * @tc.desc: A different uid with the same pid is not the owner (2900021)
 * @tc.type: FUNC
 */
HWTEST_F(HciSnoopManagerTest, StopCapture_006, TestSize.Level1)
{
    HILOGI("StopCapture_006 enter");
    int appFd = -1;
    EXPECT_EQ(HciSnoopManager::GetInstance()->StartCapture(appFd, OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);
    EXPECT_EQ(HciSnoopManager::GetInstance()->StopCapture(OTHER_APP_UID, OWNER_PID),
        Bluetooth::BT_ERR_SNOOP_INITIATED_BY_ANOTHER);
    EXPECT_TRUE(HciSnoopManager::GetInstance()->IsActive());
    EXPECT_EQ(HciSnoopManager::GetInstance()->StopCapture(OWNER_UID, OWNER_PID),
        Bluetooth::BT_NO_ERROR);
    EXPECT_FALSE(HciSnoopManager::GetInstance()->IsActive());
    close(appFd);
}

}  // namespace bluetooth
}  // namespace OHOS
