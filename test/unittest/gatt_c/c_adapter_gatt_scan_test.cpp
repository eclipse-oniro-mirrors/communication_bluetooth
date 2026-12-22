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

// The advertising and scanning interfaces are exercised against the bluetooth service. Callback
// tables registered here carry no function pointers, so event dispatch is left to integration
// tests while the table, parameter and advertiser-instance paths are covered.

#include <gtest/gtest.h>

#include <cstring>

#include <chrono>
#include <thread>

#include "bluetooth_access_token_mock.h"
#include "bluetooth_errorcode.h"
#include "bluetooth_host.h"
#include "ohos_bt_gap.h"
#include "ohos_bt_gatt.h"
#include "ohos_bt_socket.h"
#include "ohos_bt_spp.h"

using namespace testing::ext;

namespace OHOS {
namespace Bluetooth {
class CAdapterGattScanTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
};

void CAdapterGattScanTest::SetUpTestCase(void)
{
    BluetoothAccessTokenMock::SetHapTokenInfo();
}

void CAdapterGattScanTest::TearDownTestCase(void) {}

void CAdapterGattScanTest::SetUp() {}

void CAdapterGattScanTest::TearDown() {}

static constexpr int MAX_ADV_NUM = 7;
static constexpr int MAX_SCAN_OBJECT = 5;
static constexpr int MAX_SCAN_FILTER = 10;
static constexpr int MAX_ACTIVE_DEVICE = 10;
static constexpr int INVALID_SCANNER_ID = 999;
static constexpr int INVALID_SOCKET_ID = 999;
static constexpr int INVALID_ADV_ID = 99;
static constexpr int MAX_UINT16 = 65535;
static constexpr int MAX_WINDOW = 16777215;
static constexpr int ACTIVE_DEVICE_TIMEOUT_SEC = 2;
static constexpr int LP_DEVICE_DURATION_MS = 100;
static constexpr int WAIT_RETRY_COUNT = 100;
static constexpr int WAIT_INTERVAL_MS = 100;
static constexpr uint16_t ADV_MIN_INTERVAL = 0x20;

static const char *VALID_UUID = "0000180A-0000-1000-8000-00805F9B34FB";
static const char *SCAN_UUID = "FFFFFFF0-FFFF-FFFF-FFFF-FFFFFFFFFFFF";
static const char *INVALID_UUID = "invalid-uuid";

// The callback sets carry no function pointer on purpose: the product invokes every event
// callback through an indirect call from another library, and a callback implemented in this
// binary aborts the process when it is reached that way. Only the table and parameter logic
// is exercised here.
static BtGattCallbacks g_advCallbacks = {};
static BleScanCallbacks g_scanCallbacks = {};
static BtSocketConnectionCallback g_socketConnectionCallback = {};

static BtUuid MakeUuid(const char *value)
{
    BtUuid uuid;
    uuid.uuid = const_cast<char *>(value);
    uuid.uuidLen = static_cast<unsigned char>(std::strlen(value));
    return uuid;
}


static void RefillAdvTable(void)
{
    ClearGlobalResource();
    for (int i = 0; i < MAX_ADV_NUM; i++) {
        EXPECT_EQ(AllocateAdvHandle(), i);
    }
}

/*
 * @tc.name: CAdapterGattScanTest_001
 * @tc.desc: Test the advertising interfaces with invalid adv id and with an adv that is not started
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGattScanTest, CAdapterGattScanTest_001, TestSize.Level1)
{
    // The advertising table is empty, so every operation on an adv id is refused.
    ClearGlobalResource();
    CheckAdvIdInUse();

    uint8_t advData[2] = {0x02, 0x01};
    StartAdvRawData rawData = {};
    rawData.advData = advData;
    rawData.advDataLen = sizeof(advData);
    BleAdvParams advParam = {};
    advParam.minInterval = ADV_MIN_INTERVAL;
    advParam.advType = OHOS_BLE_ADV_IND;

    EXPECT_EQ(BleSetAdvData(-1, rawData), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleSetAdvData(MAX_ADV_NUM, rawData), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleSetAdvData(INVALID_ADV_ID, rawData), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleSetAdvData(0, rawData), OHOS_BT_STATUS_FAIL);

    EXPECT_EQ(BleStopAdv(-1), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(BleStopAdv(MAX_ADV_NUM), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(BleStopAdv(0), OHOS_BT_STATUS_FAIL);

    EXPECT_EQ(BleEnableAdvEx(-1), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(BleEnableAdvEx(MAX_ADV_NUM), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(BleEnableAdvEx(0), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(BleDisableAdvEx(-1), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(BleDisableAdvEx(MAX_ADV_NUM), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(BleDisableAdvEx(0), OHOS_BT_STATUS_FAIL);

    int advHandle = -1;
    EXPECT_EQ(GetAdvHandle(0, nullptr), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(GetAdvHandle(-1, &advHandle), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(GetAdvHandle(MAX_ADV_NUM, &advHandle), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(GetAdvHandle(0, &advHandle), OHOS_BT_STATUS_FAIL);

    EXPECT_EQ(BleChangeAdvParams(-1, advParam), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleChangeAdvParams(MAX_ADV_NUM, advParam), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleChangeAdvParams(0, advParam), OHOS_BT_STATUS_FAIL);
}

/*
 * @tc.name: CAdapterGattScanTest_002
 * @tc.desc: Test BleStartAdvWithAddr parameter validation for own address and transport data
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGattScanTest, CAdapterGattScanTest_002, TestSize.Level1)
{
    EXPECT_EQ(BleGattRegisterCallbacks(nullptr), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleGattRegisterCallbacks(&g_advCallbacks), OHOS_BT_STATUS_SUCCESS);

    StartAdvRawData rawData = {};
    BleAdvParams advParam = {};
    advParam.minInterval = ADV_MIN_INTERVAL;
    advParam.advType = OHOS_BLE_ADV_IND;
    AdvOwnAddrParams rpaAddr = {};
    rpaAddr.addr[0] = 0x40;
    rpaAddr.addrType = BLE_ADDR_RANDOM;
    AdvOwnAddrParams publicAddr = rpaAddr;
    publicAddr.addrType = static_cast<BleAddrType>(0);

    int advId = -1;
    EXPECT_EQ(BleStartAdvWithAddr(nullptr, &rawData, &advParam, &rpaAddr), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleStartAdvWithAddr(&advId, nullptr, &advParam, &rpaAddr), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleStartAdvWithAddr(&advId, &rawData, nullptr, &rpaAddr), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleStartAdvWithAddr(&advId, &rawData, &advParam, nullptr), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleStartAdvWithAddr(&advId, &rawData, &advParam, &publicAddr), OHOS_BT_STATUS_PARM_INVALID);

    // A valid random address request allocates an adv id and starts the advertising flow.
    EXPECT_EQ(BleStartAdvWithAddr(&advId, &rawData, &advParam, &rpaAddr), OHOS_BT_STATUS_SUCCESS);
    EXPECT_GE(advId, 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(WAIT_INTERVAL_MS));
    EXPECT_EQ(BleStopAdv(advId), OHOS_BT_STATUS_SUCCESS);
    std::this_thread::sleep_for(std::chrono::milliseconds(WAIT_INTERVAL_MS));
}

/*
 * @tc.name: CAdapterGattScanTest_003
 * @tc.desc: Test the adv id table allocation, release and the full table handling
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGattScanTest, CAdapterGattScanTest_003, TestSize.Level1)
{
    EXPECT_EQ(BleGattRegisterCallbacks(nullptr), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleGattRegisterCallbacks(&g_advCallbacks), OHOS_BT_STATUS_SUCCESS);

    // No adv is started here, so the table only changes through the allocation interfaces.
    RefillAdvTable();
    EXPECT_EQ(AllocateAdvHandle(), MAX_ADV_NUM);
    // Without a reach max callback the check returns before the table is inspected.
    CheckAdvIdInUse();
    EXPECT_EQ(AllocateAdvHandle(), MAX_ADV_NUM);
    // The full table is kept as is for the same reason.
    EXPECT_EQ(CheckAndAllocateAdvHandle(), MAX_ADV_NUM);

    ClearGlobalResource();
    EXPECT_EQ(AllocateAdvHandle(), 0);
    EXPECT_EQ(CheckAndAllocateAdvHandle(), 1);
    ClearGlobalResource();
}

/*
 * @tc.name: CAdapterGattScanTest_004
 * @tc.desc: Test SetLpDeviceAdvParam range validation
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGattScanTest, CAdapterGattScanTest_004, TestSize.Level1)
{
    EXPECT_EQ(SetLpDeviceAdvParam(-1, 0, 0, 0, 0), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(SetLpDeviceAdvParam(MAX_UINT16 + 1, 0, 0, 0, 0), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(SetLpDeviceAdvParam(0, -1, 0, 0, 0), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(SetLpDeviceAdvParam(0, 256, 0, 0, 0), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(SetLpDeviceAdvParam(0, 0, -1, 0, 0), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(SetLpDeviceAdvParam(0, 0, MAX_WINDOW + 1, 0, 0), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(SetLpDeviceAdvParam(0, 0, 0, -1, 0), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(SetLpDeviceAdvParam(0, 0, 0, MAX_WINDOW + 1, 0), OHOS_BT_STATUS_PARM_INVALID);
    // The interval must not be smaller than the window.
    EXPECT_EQ(SetLpDeviceAdvParam(0, 0, 10, 5, 0), OHOS_BT_STATUS_PARM_INVALID);

    // Values inside the ranges pass the local checks; only the parameter rejection is deterministic.
    EXPECT_NE(SetLpDeviceAdvParam(0, 0, 0, 0, 0), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_NE(SetLpDeviceAdvParam(10, 10, 10, 10, 1), OHOS_BT_STATUS_PARM_INVALID);
}

/*
 * @tc.name: CAdapterGattScanTest_005
 * @tc.desc: Test SetLpDeviceParam parameter validation for the uuid, the filter and the active device list
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGattScanTest, CAdapterGattScanTest_005, TestSize.Level1)
{
    EXPECT_EQ(SetLpDeviceParam(nullptr), OHOS_BT_STATUS_PARM_INVALID);
    BtLpDeviceParam param = {};
    EXPECT_EQ(SetLpDeviceParam(&param), OHOS_BT_STATUS_PARM_INVALID);
    param.uuid = MakeUuid(VALID_UUID);
    param.uuid.uuidLen = 0;
    EXPECT_EQ(SetLpDeviceParam(&param), OHOS_BT_STATUS_PARM_INVALID);
    param.uuid = MakeUuid(INVALID_UUID);
    EXPECT_EQ(SetLpDeviceParam(&param), OHOS_BT_STATUS_PARM_INVALID);

    param.uuid = MakeUuid(VALID_UUID);
    BleScanNativeFilter filters[MAX_SCAN_FILTER + 1] = {};
    param.filter = filters;
    param.filterSize = MAX_SCAN_FILTER + 1;
    EXPECT_EQ(SetLpDeviceParam(&param), OHOS_BT_STATUS_PARM_INVALID);

    param.filter = nullptr;
    param.filterSize = 0;
    BtActiveDeviceInfo devices[MAX_ACTIVE_DEVICE + 1] = {};
    param.activeDeviceInfo = devices;
    param.activeDeviceSize = MAX_ACTIVE_DEVICE + 1;
    EXPECT_EQ(SetLpDeviceParam(&param), OHOS_BT_STATUS_PARM_INVALID);

    param.activeDeviceInfo = nullptr;
    param.activeDeviceSize = 0;
    param.filter = filters;
    param.filterSize = 1;
    filters[0].serviceUuidLength = 1;
    filters[0].serviceUuid = reinterpret_cast<unsigned char *>(const_cast<char *>("x"));
    EXPECT_EQ(SetLpDeviceParam(&param), OHOS_BT_STATUS_PARM_INVALID);
}

static void CheckFullLpDeviceParam(void)
{
    char address[] = "00:11:22:33:44:55";
    char deviceName[] = "ohos_test";
    unsigned char serviceData[2] = {0x01, 0x02};
    unsigned char serviceDataMask[2] = {0xFF, 0xFF};
    unsigned char manufactureData[2] = {0x03, 0x04};
    unsigned char manufactureDataMask[2] = {0xFF, 0x00};
    unsigned char advData[2] = {0x02, 0x01};
    unsigned char rspData[2] = {0x02, 0x0A};

    BleScanConfigs scanConfig = {};
    scanConfig.scanMode = OHOS_BLE_SCAN_MODE_LOW_POWER;
    BleScanNativeFilter filters[2] = {};
    filters[0].address = address;
    filters[0].deviceName = deviceName;
    filters[0].serviceUuidLength = static_cast<unsigned int>(std::strlen(SCAN_UUID));
    filters[0].serviceUuid = reinterpret_cast<unsigned char *>(const_cast<char *>(SCAN_UUID));
    filters[0].serviceUuidMask = reinterpret_cast<unsigned char *>(const_cast<char *>(SCAN_UUID));
    filters[0].serviceDataLength = sizeof(serviceData);
    filters[0].serviceData = serviceData;
    filters[0].serviceDataMask = serviceDataMask;
    filters[0].manufactureDataLength = sizeof(manufactureData);
    filters[0].manufactureData = manufactureData;
    filters[0].manufactureDataMask = manufactureDataMask;
    filters[0].manufactureId = 0x1234;
    filters[0].advIndReport = true;
    filters[0].filterIndex = 1;

    BtActiveDeviceInfo activeDevice = {};
    activeDevice.status = 1;
    activeDevice.timeOut = ACTIVE_DEVICE_TIMEOUT_SEC;
    activeDevice.deviceId[0] = 0x01;

    BtLpDeviceParam param = {};
    param.uuid = MakeUuid(VALID_UUID);
    param.scanConfig = &scanConfig;
    param.filter = filters;
    param.filterSize = sizeof(filters) / sizeof(filters[0]);
    param.rawData.advData = advData;
    param.rawData.advDataLen = sizeof(advData);
    param.rawData.rspData = rspData;
    param.rawData.rspDataLen = sizeof(rspData);
    param.advParam.minInterval = 0x20;
    param.advParam.advType = OHOS_BLE_ADV_SCAN_IND;
    param.activeDeviceInfo = &activeDevice;
    param.activeDeviceSize = 1;
    param.advHandle = 1;
    param.duration = LP_DEVICE_DURATION_MS;
    param.deliveryMode = 1;

    // Every field is accepted by the local conversion, so a parameter error would be a defect.
    EXPECT_NE(SetLpDeviceParam(&param), OHOS_BT_STATUS_PARM_INVALID);
}

/*
 * @tc.name: CAdapterGattScanTest_006
 * @tc.desc: Test SetLpDeviceParam converts every optional field of the parameter set
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGattScanTest, CAdapterGattScanTest_006, TestSize.Level1)
{
    CheckFullLpDeviceParam();

    // An empty optional section is accepted as well.
    BtLpDeviceParam emptyParam = {};
    emptyParam.uuid = MakeUuid(VALID_UUID);
    emptyParam.advParam.advType = OHOS_BLE_ADV_IND;
    EXPECT_NE(SetLpDeviceParam(&emptyParam), OHOS_BT_STATUS_PARM_INVALID);

    // A raw payload above the accepted length is dropped instead of being rejected.
    unsigned char bigData[1001] = {0};
    BtLpDeviceParam bigParam = {};
    bigParam.uuid = MakeUuid(VALID_UUID);
    bigParam.rawData.advData = bigData;
    bigParam.rawData.advDataLen = sizeof(bigData);
    EXPECT_NE(SetLpDeviceParam(&bigParam), OHOS_BT_STATUS_PARM_INVALID);
}

/*
 * @tc.name: CAdapterGattScanTest_007
 * @tc.desc: Test the low power device parameter removal and the parameter transfer
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGattScanTest, CAdapterGattScanTest_007, TestSize.Level1)
{
    EXPECT_EQ(RemoveLpDeviceParam(MakeUuid(INVALID_UUID)), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(RemoveLpDeviceParam(MakeUuid("")), OHOS_BT_STATUS_PARM_INVALID);
    // The uuid passes the local conversion, so a parameter error would be a defect.
    EXPECT_NE(RemoveLpDeviceParam(MakeUuid(VALID_UUID)), OHOS_BT_STATUS_PARM_INVALID);

    uint8_t paramsData[2] = {0x01, 0x02};
    EXPECT_EQ(SendParamsToLpDevice(nullptr, sizeof(paramsData), 0), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(SendParamsToLpDevice(paramsData, 0, 0), OHOS_BT_STATUS_PARM_INVALID);
    // The data and its length pass the local checks, so a parameter error would be a defect.
    EXPECT_NE(SendParamsToLpDevice(paramsData, sizeof(paramsData), 0), OHOS_BT_STATUS_PARM_INVALID);
}

/*
 * @tc.name: CAdapterGattScanTest_008
 * @tc.desc: Test the scan callback registration and deregistration table
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGattScanTest, CAdapterGattScanTest_008, TestSize.Level1)
{
    int32_t scannerId = 0;
    EXPECT_EQ(BleRegisterScanCallbacks(nullptr, &scannerId), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleRegisterScanCallbacks(&g_scanCallbacks, nullptr), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleRegisterScanCallbacks(nullptr, nullptr), OHOS_BT_STATUS_PARM_INVALID);

    // The table is empty before the registrations of this case.
    for (int i = 1; i <= MAX_SCAN_OBJECT; i++) {
        EXPECT_EQ(BleDeregisterScanCallbacks(i), OHOS_BT_STATUS_FAIL);
    }
    int32_t scannerIds[MAX_SCAN_OBJECT] = {0};
    for (int i = 0; i < MAX_SCAN_OBJECT; i++) {
        EXPECT_EQ(BleRegisterScanCallbacks(&g_scanCallbacks, &scannerIds[i]), OHOS_BT_STATUS_SUCCESS);
        EXPECT_EQ(scannerIds[i], i + 1);
    }
    int32_t overflowId = 0;
    EXPECT_EQ(BleRegisterScanCallbacks(&g_scanCallbacks, &overflowId), OHOS_BT_STATUS_FAIL);

    for (int i = 0; i < MAX_SCAN_OBJECT; i++) {
        EXPECT_EQ(BleDeregisterScanCallbacks(scannerIds[i]), OHOS_BT_STATUS_SUCCESS);
    }
    EXPECT_EQ(BleDeregisterScanCallbacks(INVALID_SCANNER_ID), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(BleStopScan(INVALID_SCANNER_ID), OHOS_BT_STATUS_FAIL);
}

/*
 * @tc.name: CAdapterGattScanTest_009
 * @tc.desc: Test the scan interfaces with a registered scanner and invalid scan filters
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGattScanTest, CAdapterGattScanTest_009, TestSize.Level1)
{
    int32_t scannerId = 0;
    EXPECT_EQ(BleRegisterScanCallbacks(&g_scanCallbacks, &scannerId), OHOS_BT_STATUS_SUCCESS);

    // The scan state below is driven by the adapter state; only the local validations are asserted.
    BleScanConfigs configs = {};
    configs.scanMode = OHOS_BLE_SCAN_MODE_LOW_POWER;
    configs.legacy = true;
    configs.phy = 1;
    BleScanNativeFilter filter = {};
    EXPECT_EQ(BleStartScanEx(scannerId, nullptr, nullptr, 0), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(BleStartScanEx(INVALID_SCANNER_ID, &configs, nullptr, 0), OHOS_BT_STATUS_FAIL);

    unsigned char badUuid[2] = {'x', 0};
    filter.serviceUuidLength = 1;
    filter.serviceUuid = badUuid;
    EXPECT_EQ(BleStartScanEx(scannerId, &configs, &filter, 1), OHOS_BT_STATUS_PARM_INVALID);

    unsigned char scanUuid[] = "FFFFFFF0-FFFF-FFFF-FFFF-FFFFFFFFFFFF";
    filter.serviceUuidLength = static_cast<unsigned int>(sizeof(scanUuid) - 1);
    filter.serviceUuid = scanUuid;
    filter.serviceUuidMask = nullptr;
    // A valid filter cannot be rejected as an invalid parameter.
    EXPECT_NE(BleStartScanEx(scannerId, &configs, &filter, 1), OHOS_BT_STATUS_PARM_INVALID);
    filter.serviceUuidMask = badUuid;
    EXPECT_EQ(BleStartScanEx(scannerId, &configs, &filter, 1), OHOS_BT_STATUS_PARM_INVALID);

    filter.serviceUuidLength = 0;
    filter.serviceUuid = nullptr;
    filter.serviceUuidMask = nullptr;
    EXPECT_NE(BleStartScanEx(scannerId, &configs, &filter, 1), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_NE(BleStartScanEx(scannerId, &configs, nullptr, 1), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleStopScan(scannerId), OHOS_BT_STATUS_SUCCESS);

    EXPECT_EQ(BleChangeScanParams(scannerId, nullptr, nullptr, 0, 0), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleChangeScanParams(INVALID_SCANNER_ID, &configs, nullptr, 0, 0), OHOS_BT_STATUS_PARM_INVALID);
    filter.serviceUuidLength = 1;
    filter.serviceUuid = badUuid;
    EXPECT_EQ(BleChangeScanParams(scannerId, &configs, &filter, 1, 0), OHOS_BT_STATUS_FAIL);
    filter.serviceUuidLength = 0;
    filter.serviceUuid = nullptr;
    EXPECT_NE(BleChangeScanParams(scannerId, &configs, &filter, 1, 0), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_NE(BleChangeScanParams(scannerId, &configs, &filter, 0, 0), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleDeregisterScanCallbacks(scannerId), OHOS_BT_STATUS_SUCCESS);
}

/*
 * @tc.name: CAdapterGattScanTest_010
 * @tc.desc: Test the scan interfaces with a callback set without function pointers
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGattScanTest, CAdapterGattScanTest_010, TestSize.Level1)
{
    int32_t scannerId = 0;
    EXPECT_EQ(BleRegisterScanCallbacks(&g_scanCallbacks, &scannerId), OHOS_BT_STATUS_SUCCESS);
    BleScanConfigs configs = {};
    configs.scanMode = OHOS_BLE_SCAN_MODE_LOW_POWER;
    // A valid configuration cannot be rejected as an invalid parameter.
    EXPECT_NE(BleStartScanEx(scannerId, &configs, nullptr, 0), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(BleStopScan(scannerId), OHOS_BT_STATUS_SUCCESS);
    EXPECT_EQ(SetScanReportChannelToLpDevice(INVALID_SCANNER_ID, true), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(BleDeregisterScanCallbacks(scannerId), OHOS_BT_STATUS_SUCCESS);
}

/*
 * @tc.name: CAdapterGattScanTest_011
 * @tc.desc: Test the advertising and stack interfaces that are implemented as unsupported
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGattScanTest, CAdapterGattScanTest_011, TestSize.Level1)
{
    BleAdvParams advParam = {};
    EXPECT_EQ(InitBtStack(), OHOS_BT_STATUS_SUCCESS);
    EXPECT_EQ(EnableBtStack(), OHOS_BT_STATUS_SUCCESS);
    EXPECT_EQ(DisableBtStack(), OHOS_BT_STATUS_SUCCESS);
    EXPECT_EQ(SetDeviceName("ohos_test", 9), OHOS_BT_STATUS_UNSUPPORTED);
    EXPECT_EQ(BleStartAdv(0, &advParam), OHOS_BT_STATUS_UNSUPPORTED);
    EXPECT_EQ(BleStartAdv(0, nullptr), OHOS_BT_STATUS_UNSUPPORTED);
    EXPECT_EQ(BleUpdateAdv(0, &advParam), OHOS_BT_STATUS_UNSUPPORTED);
    EXPECT_EQ(BleUpdateAdv(INVALID_ADV_ID, nullptr), OHOS_BT_STATUS_UNSUPPORTED);
    EXPECT_EQ(BleSetSecurityIoCap(OHOS_BLE_IO_CAP_OUT), OHOS_BT_STATUS_UNSUPPORTED);
    EXPECT_EQ(BleSetSecurityAuthReq(OHOS_BLE_AUTH_NO_BOND), OHOS_BT_STATUS_UNSUPPORTED);
    BdAddr bdAddr = {};
    EXPECT_EQ(BleGattSecurityRsp(bdAddr, true), OHOS_BT_STATUS_UNSUPPORTED);
    unsigned char mac[6] = {0};
    EXPECT_EQ(ReadBtMacAddr(mac, sizeof(mac)), OHOS_BT_STATUS_UNSUPPORTED);
    BleScanParams scanParams = {};
    EXPECT_EQ(BleSetScanParameters(0, &scanParams), OHOS_BT_STATUS_SUCCESS);
    EXPECT_EQ(BleStartScan(), OHOS_BT_STATUS_UNSUPPORTED);
}

/*
 * @tc.name: CAdapterGattScanTest_012
 * @tc.desc: Test the socket interfaces with an unknown handle and with invalid parameters
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGattScanTest, CAdapterGattScanTest_012, TestSize.Level1)
{
    BluetoothCreateSocketPara socketPara = {};
    BluetoothCreateSocketPara badTypePara = socketPara;
    badTypePara.socketType = static_cast<BluetoothSocketType>(9);
    BdAddr bdAddr = {};
    uint8_t buffer[4] = {0};

    EXPECT_EQ(SocketServerCreate(nullptr, "ohos_test"), BT_SOCKET_INVALID_ID);
    EXPECT_EQ(SocketServerCreate(&socketPara, nullptr), BT_SOCKET_INVALID_ID);
    // An unsupported socket type is reported as an invalid id once the adapter check has passed.
    EXPECT_EQ(SocketServerCreate(&badTypePara, "ohos_test"), BT_SOCKET_INVALID_ID);
    EXPECT_EQ(SocketServerAccept(INVALID_SOCKET_ID), BT_SOCKET_INVALID_ID);
    EXPECT_EQ(SocketServerClose(INVALID_SOCKET_ID), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(SocketGetPsm(INVALID_SOCKET_ID), BT_SOCKET_INVALID_PSM);
    EXPECT_EQ(SocketGetScn(INVALID_SOCKET_ID), BT_SOCKET_INVALID_SCN);

    EXPECT_EQ(SocketDisconnect(INVALID_SOCKET_ID), OHOS_BT_STATUS_FAIL);
    EXPECT_FALSE(IsSocketConnected(INVALID_SOCKET_ID));
    EXPECT_EQ(SocketGetRemoteAddr(INVALID_SOCKET_ID, nullptr), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(SocketGetRemoteAddr(INVALID_SOCKET_ID, &bdAddr), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(SocketRead(INVALID_SOCKET_ID, nullptr, sizeof(buffer)), BT_SOCKET_READ_FAILED);
    EXPECT_EQ(SocketRead(INVALID_SOCKET_ID, buffer, 0), BT_SOCKET_READ_FAILED);
    EXPECT_EQ(SocketRead(INVALID_SOCKET_ID, buffer, sizeof(buffer)), BT_SOCKET_READ_FAILED);
    EXPECT_EQ(SocketWrite(INVALID_SOCKET_ID, nullptr, sizeof(buffer)), BT_SOCKET_WRITE_FAILED);
    EXPECT_EQ(SocketWrite(INVALID_SOCKET_ID, buffer, 0), BT_SOCKET_WRITE_FAILED);
    EXPECT_EQ(SocketWrite(INVALID_SOCKET_ID, buffer, sizeof(buffer)), BT_SOCKET_WRITE_FAILED);
    EXPECT_EQ(SetSocketBufferSize(INVALID_SOCKET_ID, 4096), OHOS_BT_STATUS_FAIL);

    EXPECT_EQ(SocketConnect(nullptr, &bdAddr, 0), BT_SOCKET_INVALID_ID);
    EXPECT_EQ(SocketConnect(&socketPara, nullptr, 0), BT_SOCKET_INVALID_ID);
    // The socket type is validated after the null checks, so the unsupported type is rejected here.
    EXPECT_EQ(SocketConnect(&badTypePara, &bdAddr, 0), BT_SOCKET_INVALID_ID);
    EXPECT_EQ(SocketConnectEx(nullptr, &bdAddr, 0, &g_socketConnectionCallback), BT_SOCKET_INVALID_ID);
    EXPECT_EQ(SocketConnectEx(&socketPara, &bdAddr, 0, nullptr), BT_SOCKET_INVALID_ID);
    EXPECT_EQ(SocketConnectEx(&badTypePara, &bdAddr, 0, &g_socketConnectionCallback), BT_SOCKET_INVALID_ID);

    EXPECT_EQ(SocketUpdateCocConnectionParams(nullptr, &bdAddr), OHOS_BT_STATUS_FAIL);
    BluetoothCocUpdateSocketParam cocParam = {};
    EXPECT_EQ(SocketUpdateCocConnectionParams(&cocParam, nullptr), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(SetConnectionPriority(nullptr, OHOS_SOCKET_PRIORITY_DEFAULT), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(GetRandomAddress(nullptr, &bdAddr, 0), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(GetRandomAddress(&bdAddr, nullptr, 0), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(SocketSetFastConnection(nullptr), OHOS_BT_STATUS_PARM_INVALID);
}

/*
 * @tc.name: CAdapterGattScanTest_013
 * @tc.desc: Test the SPP interfaces with an unknown handle and with invalid parameters
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGattScanTest, CAdapterGattScanTest_013, TestSize.Level1)
{
    BtCreateSocketPara socketPara = {};
    BdAddr bdAddr = {};
    BdAddr remoteAddr = {};
    char buffer[4] = {0};

    EXPECT_EQ(SppServerCreate(nullptr, "ohos_test", 9), BT_SPP_INVALID_ID);
    EXPECT_EQ(SppServerCreate(&socketPara, nullptr, 0), BT_SPP_INVALID_ID);
    EXPECT_EQ(SppServerAccept(INVALID_SOCKET_ID), BT_SPP_INVALID_ID);
    EXPECT_EQ(SppServerClose(INVALID_SOCKET_ID), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(SppConnect(nullptr, &bdAddr), BT_SPP_INVALID_ID);
    EXPECT_EQ(SppConnect(&socketPara, nullptr), BT_SPP_INVALID_ID);
    EXPECT_EQ(SppDisconnect(INVALID_SOCKET_ID), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(SppGetRemoteAddr(INVALID_SOCKET_ID, nullptr), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(SppGetRemoteAddr(INVALID_SOCKET_ID, &remoteAddr), OHOS_BT_STATUS_FAIL);
    EXPECT_FALSE(IsSppConnected(INVALID_SOCKET_ID));

    EXPECT_EQ(SppRead(INVALID_SOCKET_ID, nullptr, sizeof(buffer)), BT_SPP_READ_FAILED);
    EXPECT_EQ(SppRead(INVALID_SOCKET_ID, buffer, 0), BT_SPP_READ_FAILED);
    EXPECT_EQ(SppRead(INVALID_SOCKET_ID, buffer, sizeof(buffer)), BT_SPP_READ_FAILED);
    EXPECT_EQ(SppWrite(INVALID_SOCKET_ID, nullptr, sizeof(buffer)), BT_SPP_WRITE_FAILED);
    EXPECT_EQ(SppWrite(INVALID_SOCKET_ID, buffer, 0), BT_SPP_WRITE_FAILED);
    EXPECT_EQ(SppWrite(INVALID_SOCKET_ID, buffer, sizeof(buffer)), BT_SPP_WRITE_FAILED);
    EXPECT_EQ(SppSetSocketBufferSize(INVALID_SOCKET_ID, -1), OHOS_BT_STATUS_PARM_INVALID);
    EXPECT_EQ(SppSetSocketBufferSize(INVALID_SOCKET_ID, 0), OHOS_BT_STATUS_FAIL);
    EXPECT_EQ(SppSetSocketBufferSize(INVALID_SOCKET_ID, 4096), OHOS_BT_STATUS_FAIL);
}

/*
 * @tc.name: CAdapterGattScanTest_015
 * @tc.desc: Test BleStartAdvEx with a local name in the advertising and scan response data
 * @tc.type: FUNC
 */
HWTEST_F(CAdapterGattScanTest, CAdapterGattScanTest_015, TestSize.Level1)
{
    BluetoothHost *host = &BluetoothHost::GetDefaultHost();
    std::string originalName = host->GetLocalName();
    BleGattRegisterCallbacks(&g_advCallbacks);

    // A local name longer than the remaining legacy payload exercises the name-dropped path.
    unsigned char longName[] = "012345678901234567890123456789";
    EXPECT_TRUE(SetLocalName(longName, sizeof(longName) - 1));
    unsigned char advPayload[] = {0x02, 0x01, 0x06};
    StartAdvRawData rawData = {};
    rawData.advData = advPayload;
    rawData.advDataLen = sizeof(advPayload);
    rawData.advIncludeDeviceName = true;
    BleAdvParams advParam = {};
    advParam.minInterval = ADV_MIN_INTERVAL;
    advParam.advType = OHOS_BLE_ADV_SCAN_IND;
    int advId = -1;
    EXPECT_EQ(BleStartAdvEx(&advId, rawData, advParam), OHOS_BT_STATUS_SUCCESS);
    EXPECT_GE(advId, 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(WAIT_INTERVAL_MS));
    EXPECT_EQ(BleStopAdv(advId), OHOS_BT_STATUS_SUCCESS);
    std::this_thread::sleep_for(std::chrono::milliseconds(WAIT_INTERVAL_MS));

    // A short local name exercises the name-appended path for the adv and scan response data.
    unsigned char shortName[] = "r35";
    EXPECT_TRUE(SetLocalName(shortName, sizeof(shortName) - 1));
    rawData.advIncludeDeviceName = true;
    rawData.rspData = advPayload;
    rawData.rspDataLen = sizeof(advPayload);
    rawData.rspIncludeDeviceName = true;
    advParam.advType = OHOS_BLE_ADV_NONCONN_IND;
    advId = -1;
    EXPECT_EQ(BleStartAdvEx(&advId, rawData, advParam), OHOS_BT_STATUS_SUCCESS);
    EXPECT_GE(advId, 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(WAIT_INTERVAL_MS));
    EXPECT_EQ(BleStopAdv(advId), OHOS_BT_STATUS_SUCCESS);
    std::this_thread::sleep_for(std::chrono::milliseconds(WAIT_INTERVAL_MS));
    ClearGlobalResource();
    EXPECT_EQ(host->SetLocalName(originalName), static_cast<int>(BT_NO_ERROR));
}
}  // namespace Bluetooth
}  // namespace OHOS
