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

// Host interaction paths are not exercised until issue #2051 is fixed: adapter switches and the
// event callbacks they trigger abort the unittest process, which also keeps the coverage data
// from being written. Only the parameter checks that return before the host is touched run here.

#include <gtest/gtest.h>
#include <string>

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

void CAdapterGapTest::SetUpTestCase(void) {}

void CAdapterGapTest::TearDownTestCase(void) {}

void CAdapterGapTest::SetUp() {}

void CAdapterGapTest::TearDown() {}

static constexpr int INVALID_TRANSPORT = 99;

static BdAddr MakeZeroAddr(void)
{
    BdAddr bdAddr = {};
    return bdAddr;
}

/*
 * @tc.name: CAdapterGapTest_001
 * @tc.desc: Test the adapter switch interfaces are not exercised while the host path is blocked
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGapTest, CAdapterGapTest_001, TestSize.Level1)
{
    // The switch interfaces go through the bluetooth host service and change the global adapter
    // state; they are left to the integration tests until issue #2051 is fixed.
    GTEST_SKIP() << "adapter switch path is blocked by issue #2051";
    (void)EnableBle();
    (void)DisableBle();
    (void)EnableBt();
    (void)DisableBt();
    (void)IsBleEnabled();
    (void)GetBtState();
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
 * @tc.desc: Test the scan mode and fast scan interfaces are not exercised while the host path is blocked
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGapTest, CAdapterGapTest_004, TestSize.Level1)
{
    // The interfaces have no local validation and go straight to the bluetooth host service.
    GTEST_SKIP() << "adapter scan mode path is blocked by issue #2051";
    (void)SetBtScanMode(OHOS_GAP_SCAN_MODE_NONE, 0);
    (void)SetFastScan(false);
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
    // A registered callback table would be invoked from the host service later, which aborts the
    // unittest process; only the null parameter check runs here.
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
}  // namespace Bluetooth
}  // namespace OHOS
