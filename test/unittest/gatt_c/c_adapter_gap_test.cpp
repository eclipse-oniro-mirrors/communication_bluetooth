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

// Adapter switch and scan-mode interfaces are exercised against the bluetooth host service.
// The classic adapter cannot be switched back on from the test process, so only the
// already-enabled paths are checked here.

#include <gtest/gtest.h>
#include <chrono>
#include <string>
#include <thread>

#include "bluetooth_access_token_mock.h"
#include "bluetooth_def.h"
#include "bluetooth_errorcode.h"
#include "bluetooth_host.h"
#include "ohos_bt_gap.h"
#include "ohos_bt_gatt_utils.h"

using namespace testing::ext;

namespace OHOS {
namespace Bluetooth {
class CAdapterGapTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
};

void CAdapterGapTest::SetUpTestCase(void)
{
    BluetoothAccessTokenMock::SetHapTokenInfo();
}

void CAdapterGapTest::TearDownTestCase(void) {}

void CAdapterGapTest::SetUp() {}

void CAdapterGapTest::TearDown() {}

static constexpr int INVALID_TRANSPORT = 99;
static constexpr int WAIT_RETRY_COUNT = 100;
static constexpr int WAIT_INTERVAL_MS = 100;

static BdAddr MakeZeroAddr(void)
{
    BdAddr bdAddr = {};
    return bdAddr;
}

/*
 * @tc.name: CAdapterGapTest_001
 * @tc.desc: Test the adapter switch interfaces on the enabled path
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGapTest, CAdapterGapTest_001, TestSize.Level1)
{
    // Enabling an already enabled BLE adapter returns through the early check; when BLE is off the
    // enable request is sent to the host service.
    bool bleWasEnabled = IsBleEnabled();
    EXPECT_TRUE(EnableBle());
    if (!bleWasEnabled) {
        for (int i = 0; i < WAIT_RETRY_COUNT && !IsBleEnabled(); i++) {
            std::this_thread::sleep_for(std::chrono::milliseconds(WAIT_INTERVAL_MS));
        }
    }
    EXPECT_TRUE(IsBleEnabled());
    EXPECT_TRUE(EnableBle());

    // Enabling an already enabled classic adapter returns through the early state check.
    ASSERT_EQ(GetBtState(), BTStateID::STATE_TURN_ON);
    EXPECT_TRUE(EnableBt());
}

/*
 * @tc.name: CAdapterGapTest_002
 * @tc.desc: Test GetLocalAddr returns false when the buffer or the buffer length is invalid
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGapTest, CAdapterGapTest_002, TestSize.Level1)
{
    unsigned char mac[OHOS_BD_ADDR_LEN] = {0};
    EXPECT_FALSE(GetLocalAddr(nullptr, OHOS_BD_ADDR_LEN));
    EXPECT_FALSE(GetLocalAddr(nullptr, 0));
    EXPECT_FALSE(GetLocalAddr(mac, 0));
    EXPECT_FALSE(GetLocalAddr(mac, OHOS_BD_ADDR_LEN - 1));
}

/*
 * @tc.name: CAdapterGapTest_003
 * @tc.desc: Test SetLocalName rejects a null name before the host is touched
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGapTest, CAdapterGapTest_003, TestSize.Level1)
{
    EXPECT_FALSE(SetLocalName(nullptr, 0));
    EXPECT_FALSE(SetLocalName(nullptr, OHOS_BD_NAME_LEN));
}

/*
 * @tc.name: CAdapterGapTest_004
 * @tc.desc: Test the scan mode and fast scan interfaces against the host service
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGapTest, CAdapterGapTest_004, TestSize.Level1)
{
    // The scan mode and fast scan interfaces go through the bluetooth host service.
    EXPECT_TRUE(SetBtScanMode(OHOS_GAP_SCAN_MODE_CONNECTABLE, 0));
    EXPECT_TRUE(SetFastScan(false));
    EXPECT_TRUE(SetFastScan(true));
    EXPECT_TRUE(SetBtScanMode(OHOS_GAP_SCAN_MODE_NONE, 0));
    EXPECT_EQ(GetBtState(), BTStateID::STATE_TURN_ON);
    EXPECT_TRUE(SetFastScan(false));
}

/*
 * @tc.name: CAdapterGapTest_005
 * @tc.desc: Test PairRequestReply with an invalid transport is rejected
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGapTest, CAdapterGapTest_005, TestSize.Level1)
{
    BdAddr bdAddr = MakeZeroAddr();
    EXPECT_FALSE(PairRequestReply(&bdAddr, INVALID_TRANSPORT, true));
}

/*
 * @tc.name: CAdapterGapTest_006
 * @tc.desc: Test SetDevicePairingConfirmation with an invalid transport is rejected
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGapTest, CAdapterGapTest_006, TestSize.Level1)
{
    BdAddr bdAddr = MakeZeroAddr();
    EXPECT_FALSE(SetDevicePairingConfirmation(&bdAddr, INVALID_TRANSPORT, false));
}

/*
 * @tc.name: CAdapterGapTest_007
 * @tc.desc: Test GapRegisterCallbacks rejects a null callback table
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGapTest, CAdapterGapTest_007, TestSize.Level1)
{
    // The callback function pointers stay empty in this suite because a test callback invoked from
    // the host library aborts the process; only the null parameter check runs here.
    EXPECT_EQ(GapRegisterCallbacks(nullptr), OHOS_BT_STATUS_PARM_INVALID);
}

/*
 * @tc.name: CAdapterGapTest_008
 * @tc.desc: Test IsBtVlinkDeviceConnectOptimScene with an invalid transport is rejected
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGapTest, CAdapterGapTest_008, TestSize.Level1)
{
    EXPECT_FALSE(IsBtVlinkDeviceConnectOptimScene(OHOS_BT_TRANSPORT_INVALID));
    EXPECT_FALSE(IsBtVlinkDeviceConnectOptimScene(INVALID_TRANSPORT));
}

/*
 * @tc.name: CAdapterGapTest_009
 * @tc.desc: Test the adv address cache with fresh, repeated and overflowing addresses
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGapTest, CAdapterGapTest_009, TestSize.Level1)
{
    RemoveTimeoutAdvAddr();
    RemoveTimeoutAdvAddr();
    // A fresh address is always allowed; the same address is still allowed within the 15 minutes window.
    EXPECT_TRUE(CanStartAdv("00:11:22:33:44:55"));
    EXPECT_TRUE(CanStartAdv("00:11:22:33:44:55"));
    EXPECT_TRUE(CanStartAdv("AA:BB:CC:DD:EE:FF"));

    // The cache holds at most 128 addresses; entries beyond that limit replace the oldest one.
    for (int i = 0; i < 200; i++) {
        std::string address = std::to_string(i) + ":00:00:00:00:00";
        EXPECT_TRUE(CanStartAdv(address));
    }
    RemoveTimeoutAdvAddr();
}

/*
 * @tc.name: CAdapterGapTest_010
 * @tc.desc: Test local address, local name and the vlink scene query against the host service
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGapTest, CAdapterGapTest_010, TestSize.Level1)
{
    BluetoothHost *host = &BluetoothHost::GetDefaultHost();
    std::string originalName = host->GetLocalName();
    unsigned char mac[OHOS_BD_ADDR_LEN] = {0};
    EXPECT_TRUE(GetLocalAddr(mac, OHOS_BD_ADDR_LEN));

    unsigned char localName[] = "c_adapter_gap";
    EXPECT_TRUE(SetLocalName(localName, sizeof(localName) - 1));
    EXPECT_EQ(host->SetLocalName(originalName), static_cast<int>(BT_NO_ERROR));

    // No paired vlink device is present on the test device, so a valid transport is not in a
    // connection-optimization scene.
    EXPECT_FALSE(IsBtVlinkDeviceConnectOptimScene(OHOS_BT_TRANSPORT_BR_EDR));
    EXPECT_FALSE(IsBtVlinkDeviceConnectOptimScene(OHOS_BT_TRANSPORT_LE));
}

}  // namespace Bluetooth
}  // namespace OHOS
