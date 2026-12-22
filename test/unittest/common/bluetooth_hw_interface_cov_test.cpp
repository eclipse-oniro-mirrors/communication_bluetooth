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
#include <algorithm>
#include <cstring>
#include <string>
#include <vector>
#include "a2dp_src/a2dp_src_service.h"
#include "adapter_manager.h"
#include "avrcp_tg/refuse_play_helper.h"
#include "avsync/av_sync_manager.h"
#include "bluetooth_audio_manager.h"
#include "bluetooth_hw_interface.h"
#include "bluetooth_log.h"
#include "class_creator.h"
#include "fake_bt_interface.h"
#include "gavdp/a2dp_def.h"
#include "gavdp/a2dp_service.h"
#include "gavdp/a2dp_service_device.h"
#include "hfp_ag/hfp_ag_defines.h"
#include "hfp_ag/hfp_ag_service.h"
#include "hw_bt_hwif.h"
#include "mock/fake_hwif_interface.h"
#include "profile_service_manager.h"
#include "vendor_interface.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace bluetooth {
namespace {
constexpr uint32_t K_ACCOUNT_HASH_LEN = 32;
constexpr uint16_t K_HIECHO_ARGS_LEN = 8;
constexpr uint16_t K_HIECHO_HEADER_LEN = 3;
constexpr uint8_t K_HIECHO_REQ = 0x01;
constexpr uint8_t K_HIECHO_RSP = 0x02;
constexpr uint8_t K_MSG_DTS_CAP = 0x05;
constexpr uint8_t K_MSG_AUDIO_CAP_QUERY = 0x2D;
constexpr uint8_t K_MSG_WEAR_STATUS = 0x06;
constexpr uint8_t K_MSG_DTS_REPORT = 0x07;
constexpr uint8_t K_MSG_QUERY_BUSINESS = 0x10;
constexpr uint8_t K_MSG_AUTO_CONN_SWITCH = 0x2E;
constexpr uint8_t K_MSG_DEVICE_DESCRIP = 0x23;
constexpr uint8_t K_MSG_DEVICE_CONN = 0x24;
constexpr uint8_t K_MSG_DEVICE_STATE = 0x26;
constexpr uint8_t K_MSG_NOTIFY_OUTPUT_PATH = 0x22;
constexpr uint8_t K_MSG_UNKNOWN = 0x99;
constexpr uint8_t K_DEVICE_DESCRIPTION_LEN = 21;
constexpr uint8_t K_DEFAULT_ECHO_TYPE = 0x01;
constexpr size_t K_HIECHO_INFO_LEN_INDEX = 2;
constexpr size_t K_HIECHO_INFO_LEN_SHIFT = 8;
constexpr uint8_t K_HIECHO_REP_TYPE = 0x01;
constexpr uint8_t K_DEVICE_CTRL_MSG = 0x25;
constexpr uint8_t K_DEVICE_CTRL_OBJECT_OFFSET = 0x01;
constexpr uint8_t K_DEVICE_CTRL_OBJECT = 2;
constexpr size_t K_DEVICE_CTRL_REQ_LEN = 6;
constexpr uint8_t K_ECHO_INVALID_VAL = 0xFF;
constexpr size_t K_DTS_REPORT_HEADER_LEN = 3;

int g_sendHiechoCalls = 0;
int g_startSnoopCalls = 0;
int g_stopSnoopCalls = 0;
int g_hdapStartSessionCalls = 0;
bool g_snoopActive = false;
uint8_t g_localEchoType = K_DEFAULT_ECHO_TYPE;
uint8_t g_lastHiechoType = 0;
std::vector<uint8_t> g_lastHiechoData;

bt_status_t FakeInitMock(BthwifCallbacks *callbacks)
{
    return BT_STATUS_SUCCESS;
}

void FakeResetSensorhubMock(bool enableSensorhub)
{
}

void FakeSetBurstParamMock(int duration, int maxExtAdvEvents, int burstWindow, int burstInterval, int advId)
{
}

void FakeSetScanReportChannelSensorHubMock(uint8_t filterIdx, uint8_t isToAp)
{
}

void FakeSendParamsToSensorhubMock(const char *params, char type, int length)
{
}

bool FakeGetSensorhubCapMock()
{
    return true;
}

uint8_t FakeGetSensorhubAdvHandleMock()
{
    return 1;
}

void FakeDeleteSensorhubFilterMock(char filterID)
{
}

void FakeSendHiechoDataMock(uint8_t type, uint8_t *source, uint16_t len, uint8_t *args)
{
    g_sendHiechoCalls++;
    g_lastHiechoType = type;
    g_lastHiechoData.clear();
    if (source != nullptr && len > 0) {
        g_lastHiechoData.assign(source, source + len);
    }
}

void FakeHwConnAttrSetMock(uint8_t transport, const ::RawAddress &addr, const HwConnAttr *attr)
{
}

bool FakeGetA2dpOffloadCodecConfigMock(const ::RawAddress &addr, A2dpOffloadConfigCallback &config)
{
    return false;
}

uint8_t FakeHwGetLocalDeviceEchoTypeMock()
{
    return g_localEchoType;
}

bool FakeCheckRemoteDeviceBondedMock(const STACK::RawAddress &remoteAddr)
{
    return true;
}

bt_status_t FakeInitFailMock(BthwifCallbacks *callbacks)
{
    return static_cast<bt_status_t>(-1);
}

int FakeStartSnoopMock(int streamFd)
{
    g_startSnoopCalls++;
    return BT_STATUS_SUCCESS;
}

void FakeStopSnoopMock()
{
    g_stopSnoopCalls++;
}

bool FakeIsSnoopActiveMock()
{
    return g_snoopActive;
}

bool FakeA2dpOffloadIsRunningMock(const STACK::RawAddress &addr)
{
    return false;
}

void FakeHdapStartSessionMock(uint8_t sampleRate, uint8_t sampleLen, uint8_t channel)
{
    g_hdapStartSessionCalls++;
}

void FakeHwBtifHfpQueueRemoveMock(STACK::RawAddress &bdAddr)
{
}

void FakeHwBtifA2dpQueueRemoveMock(STACK::RawAddress &bdAddr)
{
}

void FakeHwBtsndHcicDisconnectMock(const STACK::RawAddress &bdAddr)
{
}

void FakeHwSetConnReasonFlagMock(const STACK::RawAddress &addr, int connType, const uint8_t *reason, int len)
{
}

void *A2dpSrcServiceCreateForHwCov()
{
    return new A2dpSrcService();
}

void *HfpAgServiceCreateForHwCov()
{
    return new HfpAgService();
}

STACK::RawAddress MakeStackAddress(const std::string &address)
{
    STACK::RawAddress raw {};
    STACK::RawAddress::FromString(address, raw);
    return raw;
}

std::vector<uint8_t> MakeHiechoArgs()
{
    return std::vector<uint8_t> {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x00, 0x00};
}

std::vector<uint8_t> BuildHiechoFrame(uint8_t msgType, const std::vector<uint8_t> &data)
{
    std::vector<uint8_t> frame(K_HIECHO_HEADER_LEN + data.size(), 0);
    frame[0] = msgType;
    frame[1] = static_cast<uint8_t>(data.size() & 0xFF);
    frame[K_HIECHO_INFO_LEN_INDEX] = static_cast<uint8_t>((data.size() >> K_HIECHO_INFO_LEN_SHIFT) & 0xFF);
    std::copy(data.begin(), data.end(), frame.begin() + K_HIECHO_HEADER_LEN);
    return frame;
}
}  // namespace

void HwHiechoCombRspData(uint8_t msgType, uint8_t *data, uint16_t dataLen, uint8_t *args);

class BluetoothHwInterfaceCovTest : public testing::Test {
public:
    static void SetUpTestCase()
    {
        fakeInterface_.size = sizeof(bthwif_interface_t);
        fakeInterface_.Init = FakeInitMock;
        fakeInterface_.resetSensorhub = FakeResetSensorhubMock;
        fakeInterface_.setBurstParam = FakeSetBurstParamMock;
        fakeInterface_.setScanReportChannelSensorHub = FakeSetScanReportChannelSensorHubMock;
        fakeInterface_.sendParamsToSensorhub = FakeSendParamsToSensorhubMock;
        fakeInterface_.getSensorhubCap = FakeGetSensorhubCapMock;
        fakeInterface_.getSensorhubAdvHandle = FakeGetSensorhubAdvHandleMock;
        fakeInterface_.deleteSensorhubFilter = FakeDeleteSensorhubFilterMock;
        fakeInterface_.sendHiechoData = FakeSendHiechoDataMock;
        fakeInterface_.hwConnAttrSet = FakeHwConnAttrSetMock;
        fakeInterface_.getA2dpOffloadCodecConfig = FakeGetA2dpOffloadCodecConfigMock;
        fakeInterface_.hwGetLocalDeviceEchoType = FakeHwGetLocalDeviceEchoTypeMock;
        fakeInterface_.checkRemoteDeviceBonded = FakeCheckRemoteDeviceBondedMock;
        fakeInterface_.hwStartSnoopStreamCapture = FakeStartSnoopMock;
        fakeInterface_.hwStopSnoopStreamCapture = FakeStopSnoopMock;
        fakeInterface_.hwIsSnoopStreamCaptureActive = FakeIsSnoopActiveMock;
        fakeInterface_.a2dpOffloadIsRunning = FakeA2dpOffloadIsRunningMock;
        fakeInterface_.hdapStartSession = FakeHdapStartSessionMock;
        fakeInterface_.hwBtifHfpQueueRemove = FakeHwBtifHfpQueueRemoveMock;
        fakeInterface_.hwBtifA2dpQueueRemove = FakeHwBtifA2dpQueueRemoveMock;
        fakeInterface_.hwBtsndHcicDisconnect = FakeHwBtsndHcicDisconnectMock;
        fakeInterface_.hwSetConnReasonFlag = FakeHwSetConnReasonFlagMock;

        ClassFactory::RegisterClass(PROFILE_NAME_A2DP_SRC, A2dpSrcServiceCreateForHwCov);
        ClassFactory::RegisterClass(PROFILE_NAME_HFP_AG, HfpAgServiceCreateForHwCov);
        ProfileServiceManager *manager = ProfileServiceManager::GetInstance();
        manager->SetProfileService(BTTransport::ADAPTER_BREDR, PROFILE_NAME_A2DP_SRC);
        manager->SetProfileService(BTTransport::ADAPTER_BREDR, PROFILE_NAME_HFP_AG);
    }
    void SetUp()
    {
        BluetoothHwInterface::GetInstance()->SetBtHwInterface(nullptr);
        g_sendHiechoCalls = 0;
        g_startSnoopCalls = 0;
        g_stopSnoopCalls = 0;
        g_hdapStartSessionCalls = 0;
        g_snoopActive = false;
        g_localEchoType = K_DEFAULT_ECHO_TYPE;
        g_lastHiechoType = 0;
        g_lastHiechoData.clear();
        fakeBt_.Reset();
        fakeBt_.SetProfileInterface(BT_VENDOR_INTERFACE_ID, &fakeInterface_);
        fakeBt_.Install();
    }
    void TearDown()
    {
        fakeBt_.Uninstall();
        fakeBt_.ClearProfileInterfaces();
        BluetoothHwInterface::GetInstance()->SetBtHwInterface(nullptr);
    }
    static bthwif_interface_t fakeInterface_;
    ::OHOS::Bluetooth::Test::FakeBtInterface fakeBt_;
};

bthwif_interface_t BluetoothHwInterfaceCovTest::fakeInterface_ = {};

/*
 * @tc.number: BluetoothHwInterfaceCovTest_Init_001
 * @tc.name: reject a null table and accept a valid one
 * @tc.desc: verify the InitBtHwInterface guard and the stored table pointer
 */
HWTEST_F(BluetoothHwInterfaceCovTest, BluetoothHwInterfaceCovTest_Init_001, TestSize.Level1)
{
    HILOGI("BluetoothHwInterfaceCovTest_Init_001 start");
    BluetoothHwInterface *hwInterface = BluetoothHwInterface::GetInstance();
    EXPECT_FALSE(hwInterface->InitBtHwInterface(nullptr));
    EXPECT_TRUE(hwInterface->InitBtHwInterface(&fakeInterface_));
    EXPECT_EQ(hwInterface->GetBtHwInterface(), &fakeInterface_);
    HILOGI("BluetoothHwInterfaceCovTest_Init_001 end");
}

/*
 * @tc.number: BluetoothHwInterfaceCovTest_AccountHash_001
 * @tc.name: reject a hash buffer whose length is not supported
 * @tc.desc: verify the length guard and the account lookup path of GetSha256EncryptHwHashAccount
 */
HWTEST_F(BluetoothHwInterfaceCovTest, BluetoothHwInterfaceCovTest_AccountHash_001, TestSize.Level1)
{
    HILOGI("BluetoothHwInterfaceCovTest_AccountHash_001 start");
    uint8_t hash[K_ACCOUNT_HASH_LEN] = {0};
    BluetoothHwInterface *hwInterface = BluetoothHwInterface::GetInstance();
    EXPECT_FALSE(hwInterface->GetSha256EncryptHwHashAccount(hash, 0));
    EXPECT_FALSE(hwInterface->GetSha256EncryptHwHashAccount(hash, K_ACCOUNT_HASH_LEN - 1));
    EXPECT_FALSE(hwInterface->GetSha256EncryptHwHashAccount(hash, K_ACCOUNT_HASH_LEN));
    HILOGI("BluetoothHwInterfaceCovTest_AccountHash_001 end");
}

/*
 * @tc.number: BluetoothHwInterfaceCovTest_InitFailure_001
 * @tc.name: reject a table whose Init callback fails
 * @tc.desc: verify the status guard of InitBtHwInterface and the stored pointer
 */
HWTEST_F(BluetoothHwInterfaceCovTest, BluetoothHwInterfaceCovTest_InitFailure_001, TestSize.Level1)
{
    HILOGI("BluetoothHwInterfaceCovTest_InitFailure_001 start");
    ::OHOS::Bluetooth::Test::FakeHwInterface fake;
    fake.Get()->Init = FakeInitFailMock;
    BluetoothHwInterface *hwInterface = BluetoothHwInterface::GetInstance();
    EXPECT_FALSE(hwInterface->InitBtHwInterface(fake.Get()));
    EXPECT_EQ(hwInterface->GetBtHwInterface(), nullptr);

    fake.Reset();
    EXPECT_TRUE(hwInterface->InitBtHwInterface(fake.Get()));
    EXPECT_EQ(hwInterface->GetBtHwInterface(), fake.Get());
    EXPECT_EQ(fake.InitCalls(), 1);
    HILOGI("BluetoothHwInterfaceCovTest_InitFailure_001 end");
}

/*
 * @tc.number: BluetoothHwInterfaceCovTest_HiechoCtrl_001
 * @tc.name: device control requests use the hiecho data channel
 * @tc.desc: verify the control type switch and the object offset with a fake table
 */
HWTEST_F(BluetoothHwInterfaceCovTest, BluetoothHwInterfaceCovTest_HiechoCtrl_001, TestSize.Level1)
{
    HILOGI("BluetoothHwInterfaceCovTest_HiechoCtrl_001 start");
    BluetoothHwInterface *hwInterface = BluetoothHwInterface::GetInstance();
    EXPECT_TRUE(hwInterface->InitBtHwInterface(&fakeInterface_));
    uint8_t remoteAddr[6] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x06};

    g_sendHiechoCalls = 0;
    for (uint32_t type = 0; type <= 5; type++) {
        hwInterface->HwHiechoDeviceCtrl(remoteAddr, type, 1, 0);
        hwInterface->HwHiechoDeviceCtrl(remoteAddr, type, 0, K_DEVICE_CTRL_OBJECT);
    }
    EXPECT_EQ(g_sendHiechoCalls, 12);
    EXPECT_EQ(g_lastHiechoType, K_HIECHO_REP_TYPE);
    const std::vector<uint8_t> expectedCtrl = { K_DEVICE_CTRL_MSG,
        static_cast<uint8_t>(K_DEVICE_CTRL_REQ_LEN), 0,
        static_cast<uint8_t>(K_DEVICE_CTRL_OBJECT + K_DEVICE_CTRL_OBJECT_OFFSET),
        K_ECHO_INVALID_VAL, K_ECHO_INVALID_VAL, K_ECHO_INVALID_VAL, K_ECHO_INVALID_VAL,
        K_ECHO_INVALID_VAL };
    EXPECT_EQ(g_lastHiechoData, expectedCtrl);
    HILOGI("BluetoothHwInterfaceCovTest_HiechoCtrl_001 end");
}

/*
 * @tc.number: BluetoothHwInterfaceCovTest_SnoopCapture_001
 * @tc.name: snoop stream capture checks the vendor table size and callbacks
 * @tc.desc: verify the table guards, callback guards and active state of the snoop capture APIs
 */
HWTEST_F(BluetoothHwInterfaceCovTest, BluetoothHwInterfaceCovTest_SnoopCapture_001, TestSize.Level1)
{
    HILOGI("BluetoothHwInterfaceCovTest_SnoopCapture_001 start");
    BluetoothHwInterface *hwInterface = BluetoothHwInterface::GetInstance();

    EXPECT_FALSE(hwInterface->HwIsSnoopStreamCaptureActive());
    EXPECT_EQ(hwInterface->HwStartSnoopStreamCapture(1), Bluetooth::BT_ERR_INTERNAL_ERROR);
    hwInterface->HwStopSnoopStreamCapture();

    bthwif_interface_t smallTable = {};
    smallTable.size = 0;
    hwInterface->SetBtHwInterface(&smallTable);
    EXPECT_FALSE(hwInterface->HwIsSnoopStreamCaptureActive());
    EXPECT_EQ(hwInterface->HwStartSnoopStreamCapture(1), Bluetooth::BT_ERR_INTERNAL_ERROR);
    hwInterface->HwStopSnoopStreamCapture();

    ::OHOS::Bluetooth::Test::FakeHwInterface fake;
    hwInterface->SetBtHwInterface(fake.Get());
    EXPECT_FALSE(hwInterface->HwIsSnoopStreamCaptureActive());
    EXPECT_EQ(hwInterface->HwStartSnoopStreamCapture(1), Bluetooth::BT_ERR_INTERNAL_ERROR);
    hwInterface->HwStopSnoopStreamCapture();

    fake.Get()->hwStartSnoopStreamCapture = FakeStartSnoopMock;
    EXPECT_EQ(hwInterface->HwStartSnoopStreamCapture(1), Bluetooth::BT_ERR_INTERNAL_ERROR);
    fake.Get()->hwStopSnoopStreamCapture = FakeStopSnoopMock;
    EXPECT_EQ(hwInterface->HwStartSnoopStreamCapture(1), Bluetooth::BT_ERR_INTERNAL_ERROR);
    fake.Get()->hwIsSnoopStreamCaptureActive = FakeIsSnoopActiveMock;
    g_snoopActive = false;
    EXPECT_FALSE(hwInterface->HwIsSnoopStreamCaptureActive());
    g_snoopActive = true;
    EXPECT_TRUE(hwInterface->HwIsSnoopStreamCaptureActive());

    g_startSnoopCalls = 0;
    g_stopSnoopCalls = 0;
    EXPECT_EQ(hwInterface->HwStartSnoopStreamCapture(7), BT_STATUS_SUCCESS);
    hwInterface->HwStopSnoopStreamCapture();
    EXPECT_EQ(g_startSnoopCalls, 1);
    EXPECT_EQ(g_stopSnoopCalls, 1);
    HILOGI("BluetoothHwInterfaceCovTest_SnoopCapture_001 end");
}

/*
 * @tc.number: BluetoothHwInterfaceCovTest_MlinkAccount_001
 * @tc.name: account hash reporting depends on the local echo product type
 * @tc.desc: verify the mlink product switch and the vendor hiecho send path
 */
HWTEST_F(BluetoothHwInterfaceCovTest, BluetoothHwInterfaceCovTest_MlinkAccount_001, TestSize.Level1)
{
    HILOGI("BluetoothHwInterfaceCovTest_MlinkAccount_001 start");
    BluetoothHwInterface *hwInterface = BluetoothHwInterface::GetInstance();
    hwInterface->SetBtHwInterface(&fakeInterface_);
    const uint8_t dummyAddr[6] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66};
    STACK::RawAddress raw(dummyAddr);

    g_localEchoType = 0x01;
    EXPECT_TRUE(HwIsSupportMlinkDevice());
    g_localEchoType = 0x07;
    EXPECT_TRUE(HwIsSupportMlinkDevice());
    g_localEchoType = 0x29;
    EXPECT_TRUE(HwIsSupportMlinkDevice());
    g_localEchoType = 0x69;
    EXPECT_FALSE(HwIsSupportMlinkDevice());

    g_localEchoType = 0x01;
    g_sendHiechoCalls = 0;
    HwHiechoSendHwAccountHashToTwsCb(raw);
    EXPECT_EQ(g_sendHiechoCalls, 1);
    g_localEchoType = 0x69;
    HwHiechoSendHwAccountHashToTwsCb(raw);
    EXPECT_EQ(g_sendHiechoCalls, 2);
    g_localEchoType = 0x01;
    HwHiechoSendPerServiceCapReqData(1, raw);
    EXPECT_EQ(g_sendHiechoCalls, 3);
    HwHiechoDeviceAclEncryptionChangedCb(raw);
    EXPECT_EQ(g_sendHiechoCalls, 5);

    hwInterface->SetBtHwInterface(nullptr);
    HwHiechoSendHwAccountHashToTwsCb(raw);
    EXPECT_EQ(g_sendHiechoCalls, 5);
    EXPECT_FALSE(HwIsSupportMlinkDevice());
    HILOGI("BluetoothHwInterfaceCovTest_MlinkAccount_001 end");
}

/*
 * @tc.number: BluetoothHwInterfaceCovTest_HiechoComb_001
 * @tc.name: combined hiecho responses and reports guard the payload and table
 * @tc.desc: verify the response length guards and the vendor table guards
 */
HWTEST_F(BluetoothHwInterfaceCovTest, BluetoothHwInterfaceCovTest_HiechoComb_001, TestSize.Level1)
{
    HILOGI("BluetoothHwInterfaceCovTest_HiechoComb_001 start");
    BluetoothHwInterface *hwInterface = BluetoothHwInterface::GetInstance();
    hwInterface->SetBtHwInterface(&fakeInterface_);
    std::vector<uint8_t> args = MakeHiechoArgs();
    uint8_t data[4] = {0x01, 0x02, 0x03, 0x04};
    g_sendHiechoCalls = 0;

    HwHiechoCombRspData(K_MSG_DTS_CAP, nullptr, 1, args.data());
    EXPECT_EQ(g_sendHiechoCalls, 0);
    HwHiechoCombRspData(K_MSG_DTS_CAP, data, 1001, args.data());
    EXPECT_EQ(g_sendHiechoCalls, 0);
    HwHiechoCombRspData(K_MSG_DTS_CAP, data, static_cast<uint16_t>(sizeof(data)), args.data());
    EXPECT_EQ(g_sendHiechoCalls, 1);
    EXPECT_EQ(g_lastHiechoType, K_HIECHO_RSP);
    const std::vector<uint8_t> expectedRsp = { K_MSG_DTS_CAP, static_cast<uint8_t>(sizeof(data)), 0,
        0x01, 0x02, 0x03, 0x04 };
    EXPECT_EQ(g_lastHiechoData, expectedRsp);
    hwInterface->HwHiechoCombRepData(K_MSG_DEVICE_CONN, data, static_cast<uint16_t>(sizeof(data)), args.data());
    EXPECT_EQ(g_sendHiechoCalls, 2);
    EXPECT_EQ(g_lastHiechoType, K_HIECHO_REP_TYPE);
    ASSERT_EQ(g_lastHiechoData.size(), sizeof(data) + K_HIECHO_HEADER_LEN);
    EXPECT_EQ(g_lastHiechoData[0], K_MSG_DEVICE_CONN);
    EXPECT_EQ(g_lastHiechoData[K_HIECHO_HEADER_LEN], 0x01);

    hwInterface->SetBtHwInterface(nullptr);
    hwInterface->HwHiechoCombRepData(K_MSG_DEVICE_CONN, data, static_cast<uint16_t>(sizeof(data)), args.data());
    EXPECT_EQ(g_sendHiechoCalls, 2);

    AdapterManager::GetInstance()->setBluetoothInterface(nullptr);
    HwHiechoCombRspData(K_MSG_DTS_CAP, data, static_cast<uint16_t>(sizeof(data)), args.data());
    EXPECT_EQ(g_sendHiechoCalls, 2);
    AdapterManager::GetInstance()->setBluetoothInterface(fakeBt_.Get());
    fakeBt_.SetProfileInterface(BT_VENDOR_INTERFACE_ID, nullptr);
    HwHiechoCombRspData(K_MSG_DTS_CAP, data, static_cast<uint16_t>(sizeof(data)), args.data());
    EXPECT_EQ(g_sendHiechoCalls, 2);
    fakeBt_.SetProfileInterface(BT_VENDOR_INTERFACE_ID, &fakeInterface_);
    HILOGI("BluetoothHwInterfaceCovTest_HiechoComb_001 end");
}

/*
 * @tc.number: BluetoothHwInterfaceCovTest_HiechoGuards_001
 * @tc.name: hiecho indication guards reject null pointers and bad lengths
 * @tc.desc: verify the null pointer, args length and data length guards before any response is sent
 */
HWTEST_F(BluetoothHwInterfaceCovTest, BluetoothHwInterfaceCovTest_HiechoGuards_001, TestSize.Level1)
{
    HILOGI("BluetoothHwInterfaceCovTest_HiechoGuards_001 start");
    std::vector<uint8_t> args = MakeHiechoArgs();
    std::vector<uint8_t> capFrame = BuildHiechoFrame(K_MSG_DTS_CAP, {});
    g_sendHiechoCalls = 0;

    HwHiechoIndCallCb(K_HIECHO_REQ, nullptr, 3, args.data(), K_HIECHO_ARGS_LEN);
    EXPECT_EQ(g_sendHiechoCalls, 0);
    HwHiechoIndCallCb(K_HIECHO_REQ, capFrame.data(), 3, nullptr, K_HIECHO_ARGS_LEN);
    EXPECT_EQ(g_sendHiechoCalls, 0);
    HwHiechoIndCallCb(K_HIECHO_REQ, nullptr, 3, nullptr, K_HIECHO_ARGS_LEN);
    EXPECT_EQ(g_sendHiechoCalls, 0);
    HwHiechoIndCallCb(K_HIECHO_REQ, capFrame.data(), 3, args.data(), K_HIECHO_ARGS_LEN - 1);
    EXPECT_EQ(g_sendHiechoCalls, 0);
    HwHiechoIndCallCb(K_HIECHO_REQ, capFrame.data(), 3, args.data(), K_HIECHO_ARGS_LEN);
    EXPECT_EQ(g_sendHiechoCalls, 0);

    std::vector<uint8_t> overlongFrame = {K_MSG_DTS_CAP, 6, 0, 1, 2, 3, 4, 5};
    HwHiechoIndCallBack(K_HIECHO_REQ, overlongFrame.data(), static_cast<uint16_t>(overlongFrame.size()),
        args.data(), K_HIECHO_ARGS_LEN);
    EXPECT_EQ(g_sendHiechoCalls, 0);

    HwHiechoDtsCap(K_HIECHO_REQ, nullptr);
    HwHiechoDtsCap(K_HIECHO_RSP, args.data());
    EXPECT_EQ(g_sendHiechoCalls, 0);

    std::vector<uint8_t> audioCapShort(12, 0);
    std::vector<uint8_t> audioCapValid(13, 0);
    audioCapValid[5] = 0x34;
    audioCapValid[6] = 0x12;
    HwHiechoAudioCapReq(audioCapShort, 13, args.data());
    HwHiechoAudioCapReq(audioCapValid, 12, args.data());
    EXPECT_EQ(g_sendHiechoCalls, 0);
    HwHiechoAudioCapReq(audioCapValid, 13, args.data());
    int32_t avLatency = 0;
    EXPECT_TRUE(BluetoothAudioManager::GetInstance().avSyncManager_.hiechoAvLatencyMap_.Find(
        "01:02:03:04:05:06", avLatency));
    EXPECT_EQ(avLatency, 0x1234);

    const RawAddress wearAddr("06:05:04:03:02:01");
    std::vector<uint8_t> wearPayload2(2, 0);
    std::vector<uint8_t> wearPayload3(3, 0);
    HwHiechoWearState(wearAddr, wearPayload2, 3, args.data());
    HwHiechoWearState(wearAddr, wearPayload3, 2, args.data());
    EXPECT_EQ(g_sendHiechoCalls, 0);
    HILOGI("BluetoothHwInterfaceCovTest_HiechoGuards_001 end");
}

/*
 * @tc.number: BluetoothHwInterfaceCovTest_HiechoDispatch_001
 * @tc.name: dispatch every hiecho message type through the indication callback
 * @tc.desc: verify the indicator switch and the response expectations of each handler
 */
HWTEST_F(BluetoothHwInterfaceCovTest, BluetoothHwInterfaceCovTest_HiechoDispatch_001, TestSize.Level1)
{
    HILOGI("BluetoothHwInterfaceCovTest_HiechoDispatch_001 start");
    std::vector<uint8_t> args = MakeHiechoArgs();
    g_sendHiechoCalls = 0;
    auto sendFrame = [&args](uint8_t echoType, uint8_t msgType, const std::vector<uint8_t> &data) {
        std::vector<uint8_t> frame = BuildHiechoFrame(msgType, data);
        HwHiechoIndCallBack(echoType, frame.data(), static_cast<uint16_t>(frame.size()),
            args.data(), K_HIECHO_ARGS_LEN);
    };

    sendFrame(K_HIECHO_REQ, K_MSG_DTS_CAP, {0x00});
    EXPECT_EQ(g_sendHiechoCalls, 1);

    sendFrame(K_HIECHO_REQ, K_MSG_AUDIO_CAP_QUERY, std::vector<uint8_t>(12, 0));
    EXPECT_EQ(g_sendHiechoCalls, 1);

    sendFrame(K_HIECHO_REQ, K_MSG_WEAR_STATUS, std::vector<uint8_t>(2, 0));
    EXPECT_EQ(g_sendHiechoCalls, 1);

    sendFrame(K_HIECHO_REQ, K_MSG_DTS_REPORT, std::vector<uint8_t>(2, 0));
    EXPECT_EQ(g_sendHiechoCalls, 1);

    sendFrame(K_HIECHO_REQ, K_MSG_QUERY_BUSINESS, {0x01, 0x02});
    EXPECT_EQ(g_sendHiechoCalls, 1);

    sendFrame(K_HIECHO_REQ, K_MSG_AUTO_CONN_SWITCH, {0x01});
    EXPECT_EQ(g_sendHiechoCalls, 2);

    sendFrame(K_HIECHO_RSP, K_MSG_DEVICE_DESCRIP, std::vector<uint8_t>(K_DEVICE_DESCRIPTION_LEN, 0x01));
    EXPECT_EQ(g_sendHiechoCalls, 2);

    sendFrame(K_HIECHO_REQ, K_MSG_DEVICE_CONN, {0x01, 0x00});
    EXPECT_EQ(g_sendHiechoCalls, 3);

    sendFrame(K_HIECHO_REQ, K_MSG_DEVICE_STATE, {0x01, 0x01});
    EXPECT_EQ(g_sendHiechoCalls, 4);

    sendFrame(K_HIECHO_RSP, K_MSG_NOTIFY_OUTPUT_PATH, std::vector<uint8_t>(4, 0));
    EXPECT_EQ(g_sendHiechoCalls, 4);

    sendFrame(K_HIECHO_REQ, K_MSG_UNKNOWN, {0x00});
    EXPECT_EQ(g_sendHiechoCalls, 4);
    HILOGI("BluetoothHwInterfaceCovTest_HiechoDispatch_001 end");
}

/*
 * @tc.number: BluetoothHwInterfaceCovTest_HiechoReport_001
 * @tc.name: dts report parses commands and forwards vendor battery and feature commands
 * @tc.desc: verify the report guards and the command routing branches
 */
HWTEST_F(BluetoothHwInterfaceCovTest, BluetoothHwInterfaceCovTest_HiechoReport_001, TestSize.Level1)
{
    HILOGI("BluetoothHwInterfaceCovTest_HiechoReport_001 start");
    std::vector<uint8_t> args = MakeHiechoArgs();
    g_sendHiechoCalls = 0;
    auto report = [&args](uint8_t echoType, const std::string &line, uint16_t argsLen) {
        std::vector<uint8_t> data = {0, 0, 0};
        data.insert(data.end(), line.begin(), line.end());
        HwHiechoDtsReport(echoType, data.data(), static_cast<uint16_t>(data.size()), args.data(), argsLen);
    };

    report(K_HIECHO_RSP, "AT+AB=1\r\n", K_HIECHO_ARGS_LEN);
    EXPECT_EQ(g_sendHiechoCalls, 0);
    report(K_HIECHO_REQ, "", K_HIECHO_ARGS_LEN);
    EXPECT_EQ(g_sendHiechoCalls, 0);
    report(K_HIECHO_REQ, "AT+AB=1\r\n", K_HIECHO_ARGS_LEN - 3);
    EXPECT_EQ(g_sendHiechoCalls, 1);
    EXPECT_EQ(g_lastHiechoType, K_HIECHO_RSP);
    ASSERT_GT(g_lastHiechoData.size(), K_HIECHO_HEADER_LEN + K_DTS_REPORT_HEADER_LEN);
    EXPECT_EQ(g_lastHiechoData[0], K_MSG_DTS_REPORT);
    EXPECT_EQ(g_lastHiechoData[K_HIECHO_HEADER_LEN + K_DTS_REPORT_HEADER_LEN], 'A');

    report(K_HIECHO_REQ, "AT+AB=1\r\n", K_HIECHO_ARGS_LEN);
    EXPECT_EQ(g_sendHiechoCalls, 2);
    report(K_HIECHO_REQ, "AT+AB=1", K_HIECHO_ARGS_LEN);
    EXPECT_EQ(g_sendHiechoCalls, 3);

    std::string batteryCmd = VendorInterface::GetVendorCommandType(VendorCommandType::VENDOR_BATTERY) + "=1\r\n";
    report(K_HIECHO_REQ, batteryCmd, K_HIECHO_ARGS_LEN);
    EXPECT_EQ(g_sendHiechoCalls, 4);

    std::string vendorCmd = VendorInterface::GetVendorCommandType(VendorCommandType::XS_VENDOR_F) + "=1\r\n";
    report(K_HIECHO_REQ, vendorCmd, K_HIECHO_ARGS_LEN);
    EXPECT_EQ(g_sendHiechoCalls, 5);
    HILOGI("BluetoothHwInterfaceCovTest_HiechoReport_001 end");
}

/*
 * @tc.number: BluetoothHwInterfaceCovTest_HdapCallback_001
 * @tc.name: hdap connect callback creates the device info and filters redundant states
 * @tc.desc: verify the hdap connect guards and the codec configuration path without loading the HDF
 */
HWTEST_F(BluetoothHwInterfaceCovTest, BluetoothHwInterfaceCovTest_HdapCallback_001, TestSize.Level1)
{
    HILOGI("BluetoothHwInterfaceCovTest_HdapCallback_001 start");
    BluetoothHwInterface *hwInterface = BluetoothHwInterface::GetInstance();
    hwInterface->SetBtHwInterface(&fakeInterface_);
    auto *a2dpService = static_cast<A2dpService *>(
        ProfileServiceManager::GetInstance()->GetProfileService(PROFILE_NAME_A2DP_SRC));
    ASSERT_NE(a2dpService, nullptr);
    a2dpService->SetHdapDeviceInfo(nullptr);

    STACK::RawAddress zeroAddr = MakeStackAddress("00:00:00:00:00:00");
    STACK::RawAddress remoteAddr = MakeStackAddress("AA:BB:CC:DD:EE:21");
    HdapConfigCallback twoChannel = {0x01, 0x01, 2, 2};
    HdapConfigCallback oneChannel = {0x01, 0x01, 1, 1};

    HwHdapConnectCallback(&zeroAddr, false, 0, twoChannel);
    ASSERT_NE(a2dpService->GetHdapDeviceInfo(), nullptr);
    EXPECT_FALSE(a2dpService->GetHdapDeviceInfo()->IsHdapConnected());

    a2dpService->GetHdapDeviceInfo()->SetIsHdapConnected(true);
    HwHdapConnectCallback(&zeroAddr, true, 0, twoChannel);
    EXPECT_TRUE(a2dpService->GetHdapDeviceInfo()->IsHdapConnected());
    EXPECT_EQ(g_hdapStartSessionCalls, 0);

    HwHdapConnectCallback(&zeroAddr, false, 0, twoChannel);
    EXPECT_FALSE(a2dpService->GetHdapDeviceInfo()->IsHdapConnected());
    HwHdapConnectCallback(&remoteAddr, false, 0, oneChannel);
    EXPECT_FALSE(a2dpService->GetHdapDeviceInfo()->IsHdapConnected());

    a2dpService->GetHdapDeviceInfo()->SetIsHdapConnected(true);
    a2dpService->activeDevice_ = RawAddress("AA:BB:CC:DD:EE:21");
    HwHdapConnectCallback(&remoteAddr, false, 0, oneChannel);
    EXPECT_FALSE(a2dpService->GetHdapDeviceInfo()->IsHdapConnected());
    a2dpService->activeDevice_ = RawAddress();
    HILOGI("BluetoothHwInterfaceCovTest_HdapCallback_001 end");
}

static void VerifyHdapConnectCallback()
{
    BluetoothHwInterface *hwInterface = BluetoothHwInterface::GetInstance();
    hwInterface->SetBtHwInterface(&BluetoothHwInterfaceCovTest::fakeInterface_);
    auto *a2dpService = static_cast<A2dpService *>(
        ProfileServiceManager::GetInstance()->GetProfileService(PROFILE_NAME_A2DP_SRC));
    auto *hfpAgService = static_cast<HfpAgService *>(
        ProfileServiceManager::GetInstance()->GetProfileService(PROFILE_NAME_HFP_AG));
    ASSERT_NE(a2dpService, nullptr);
    ASSERT_NE(hfpAgService, nullptr);

    a2dpService->SetHdapDeviceInfo(nullptr);
    STACK::RawAddress zeroAddr = MakeStackAddress("00:00:00:00:00:00");
    HdapConfigCallback config = {0x01, 0x01, 2, 2};
    HwHdapConnectCallback(&zeroAddr, false, 0, config);
    ASSERT_NE(a2dpService->GetHdapDeviceInfo(), nullptr);
}

static void VerifyProfileStateTransitions()
{
    const std::string address = "AA:BB:CC:DD:EE:22";
    STACK::RawAddress addr = MakeStackAddress(address);
    std::string target = "phone";
    uint8_t a2dpState = 0;
    uint8_t hfpState = 0;
    auto &audioManager = BluetoothAudioManager::GetInstance();
    HwProfileStateCallback(&addr, static_cast<uint8_t>(A2DP_STATUS_DISABLE_NO_SEIZE),
        static_cast<uint8_t>(HFP_STATUS_DISABLE), target, 0);
    EXPECT_TRUE(audioManager.GetProfileStatus(address, a2dpState, hfpState));
    EXPECT_EQ(a2dpState, static_cast<uint8_t>(A2DP_STATUS_DISABLE_NO_SEIZE));
    EXPECT_EQ(hfpState, static_cast<uint8_t>(HFP_STATUS_DISABLE));

    HwProfileStateCallback(&addr, static_cast<uint8_t>(A2DP_STATUS_DISABLE_NO_SEIZE),
        static_cast<uint8_t>(HFP_STATUS_DISABLE), target, 0);
    EXPECT_TRUE(audioManager.GetProfileStatus(address, a2dpState, hfpState));
    EXPECT_EQ(a2dpState, static_cast<uint8_t>(A2DP_STATUS_DISABLE_NO_SEIZE));

    HwProfileStateCallback(&addr, static_cast<uint8_t>(A2DP_STATUS_ENABLE),
        static_cast<uint8_t>(HFP_STATUS_ENABLE), "", 0);
    EXPECT_TRUE(audioManager.GetProfileStatus(address, a2dpState, hfpState));
    EXPECT_EQ(a2dpState, static_cast<uint8_t>(A2DP_STATUS_ENABLE));
    EXPECT_EQ(hfpState, static_cast<uint8_t>(HFP_STATUS_ENABLE));

    HwProfileStateCallback(&addr, static_cast<uint8_t>(A2DP_DISABLE_SEIZE),
        static_cast<uint8_t>(HFP_STATUS_DISABLE), target, 0);
    EXPECT_TRUE(audioManager.GetProfileStatus(address, a2dpState, hfpState));
    EXPECT_EQ(a2dpState, static_cast<uint8_t>(A2DP_DISABLE_SEIZE));
    EXPECT_EQ(hfpState, static_cast<uint8_t>(HFP_STATUS_DISABLE));
}

static void VerifyProfileStateGuards()
{
    const std::string address = "AA:BB:CC:DD:EE:22";
    STACK::RawAddress addr = MakeStackAddress(address);
    std::string target = "phone";
    uint8_t a2dpState = 0;
    uint8_t hfpState = 0;
    auto &audioManager = BluetoothAudioManager::GetInstance();
    HwProfileStateCallback(&addr, static_cast<uint8_t>(A2DP_STATUS_DISABLE_NO_SEIZE),
        static_cast<uint8_t>(HFP_STATUS_ENABLE), target, static_cast<uint8_t>(A2DP_SERVICE_EMPTY_STREAM));
    EXPECT_TRUE(audioManager.GetProfileStatus(address, a2dpState, hfpState));
    EXPECT_EQ(a2dpState, static_cast<uint8_t>(A2DP_STATUS_DISABLE_NO_SEIZE));
    EXPECT_EQ(hfpState, static_cast<uint8_t>(HFP_STATUS_ENABLE));

    HwProfileStateCallback(&addr, static_cast<uint8_t>(A2DP_STATUS_INVALID),
        static_cast<uint8_t>(HFP_STATUS_INVALID), target, 0);
    EXPECT_TRUE(audioManager.GetProfileStatus(address, a2dpState, hfpState));
    EXPECT_EQ(a2dpState, static_cast<uint8_t>(A2DP_STATUS_DISABLE_NO_SEIZE));
    EXPECT_EQ(hfpState, static_cast<uint8_t>(HFP_STATUS_ENABLE));

    ProcessHfpProfileState(RawAddress(address), static_cast<uint8_t>(HFP_STATUS_INVALID));
    ProcessHfpProfileState(RawAddress(address), static_cast<uint8_t>(HFP_STATUS_ENABLE));
    ProcessHfpProfileState(RawAddress(address), static_cast<uint8_t>(HFP_STATUS_DISABLE));
    ProcessA2dpProfileState(RawAddress(address), static_cast<uint8_t>(A2DP_STATUS_INVALID));
    ProcessA2dpProfileState(RawAddress(), static_cast<uint8_t>(A2DP_STATUS_ENABLE));
    ProcessA2dpProfileState(RawAddress(), static_cast<uint8_t>(A2DP_STATUS_DISABLE_NO_SEIZE));
}

/*
 * @tc.number: BluetoothHwInterfaceCovTest_ProfileState_001
 * @tc.name: profile state callback updates the stored state and dispatches to the services
 * @tc.desc: verify the state storage branches and the profile dispatch helpers
 */
HWTEST_F(BluetoothHwInterfaceCovTest, BluetoothHwInterfaceCovTest_ProfileState_001, TestSize.Level1)
{
    HILOGI("BluetoothHwInterfaceCovTest_ProfileState_001 start");
    VerifyHdapConnectCallback();
    VerifyProfileStateTransitions();
    VerifyProfileStateGuards();
    uint8_t a2dpState = 0;
    uint8_t hfpState = 0;
    EXPECT_TRUE(BluetoothAudioManager::GetInstance().GetProfileStatus("AA:BB:CC:DD:EE:22", a2dpState, hfpState));
    EXPECT_EQ(a2dpState, static_cast<uint8_t>(A2DP_STATUS_DISABLE_NO_SEIZE));
    EXPECT_EQ(hfpState, static_cast<uint8_t>(HFP_STATUS_ENABLE));
    EXPECT_EQ(g_hdapStartSessionCalls, 0);
    HILOGI("BluetoothHwInterfaceCovTest_ProfileState_001 end");
}

static void VerifyCapsulePredicates()
{
    CapsuleParam param {};
    param.isAudioOutputToA2dp = true;
    param.isMusicActive = true;
    param.isA2dpActiveDeviceEqual = false;
    EXPECT_TRUE(IsOtherA2dpDeviceInPlayingMusic(param));
    param.isMusicActive = false;
    EXPECT_FALSE(IsOtherA2dpDeviceInPlayingMusic(param));
    param.isMusicActive = true;
    param.isA2dpActiveDeviceEqual = true;
    EXPECT_FALSE(IsOtherA2dpDeviceInPlayingMusic(param));
    param.isA2dpActiveDeviceEqual = false;
    param.isAudioOutputToA2dp = false;
    EXPECT_FALSE(IsOtherA2dpDeviceInPlayingMusic(param));

    param = CapsuleParam {};
    param.isAudioOutputToSco = true;
    param.isInActualcall = true;
    param.isHfpActiveDeviceEqual = false;
    EXPECT_TRUE(IsOtherScoDeviceInCalling(param));
    param.isInActualcall = false;
    EXPECT_FALSE(IsOtherScoDeviceInCalling(param));
    param.isInActualcall = true;
    param.isHfpActiveDeviceEqual = true;
    EXPECT_FALSE(IsOtherScoDeviceInCalling(param));
    param.isHfpActiveDeviceEqual = false;
    param.isAudioOutputToSco = false;
    EXPECT_FALSE(IsOtherScoDeviceInCalling(param));
}

static void VerifyEnableCapsuleNotifications()
{
    const std::string address = "AA:BB:CC:DD:EE:31";
    CapsuleParam param {};
    param.device = RawAddress(address);
    param.isInActualcall = true;
    param.isHfpActiveDeviceEqual = true;
    param.isAudioOutputToSco = true;
    NotifyAudioManagerShowEnableCapsule(param);
    param.isInActualcall = false;
    param.isHfpActiveDeviceEqual = true;
    param.isAudioOutputToSco = true;
    param.isA2dpActiveDeviceEqual = true;
    param.isMusicActive = true;
    param.isA2dpPlaying = true;
    NotifyAudioManagerShowEnableCapsule(param);
    param.isInActualcall = true;
    param.isHfpActiveDeviceEqual = false;
    NotifyAudioManagerShowEnableCapsule(param);
    param.isInActualcall = true;
    param.isHfpActiveDeviceEqual = true;
    param.isAudioOutputToSco = false;
    param.isA2dpActiveDeviceEqual = false;
    NotifyAudioManagerShowEnableCapsule(param);
    param.isInActualcall = false;
    param.isA2dpActiveDeviceEqual = true;
    param.isMusicActive = true;
    param.isA2dpPlaying = false;
    NotifyAudioManagerShowEnableCapsule(param);
}

static void VerifyDisableCapsuleNotifications()
{
    const std::string address = "AA:BB:CC:DD:EE:31";
    CapsuleParam param {};
    param.device = RawAddress(address);
    param.targetBtDevice = "";
    param.isA2dpPlaying = true;
    param.isMusicActive = true;
    param.isAudioOutputToA2dp = true;
    param.isAudioConnected = false;
    NotifyAudioManagerShowDisableCapsule(param);
    param.targetBtDevice = "phone";
    param.isA2dpPlaying = false;
    param.isMusicActive = false;
    param.isAudioOutputToA2dp = false;
    param.isAudioConnected = true;
    NotifyAudioManagerShowDisableCapsule(param);
    param.isAudioConnected = false;
    RefusePlayHelper::GetInstance()->SetLastHangUpTime(address);
    EXPECT_TRUE(RefusePlayHelper::GetInstance()->IsShowCapsuleAfterHangUp(address));
    EXPECT_FALSE(RefusePlayHelper::GetInstance()->IsShowCapsuleAfterHangUp("AA:BB:CC:DD:EE:99"));
    NotifyAudioManagerShowDisableCapsule(param);
    param.isA2dpPlaying = true;
    param.isMusicActive = true;
    param.isAudioOutputToA2dp = false;
    NotifyAudioManagerShowDisableCapsule(param);
    param.isA2dpPlaying = false;
    param.isMusicActive = true;
    param.isAudioOutputToA2dp = true;
    NotifyAudioManagerShowDisableCapsule(param);
    param.isA2dpPlaying = true;
    param.isMusicActive = false;
    param.isAudioOutputToA2dp = true;
    NotifyAudioManagerShowDisableCapsule(param);
}

static void VerifyShowCapsuleHelper()
{
    const std::string address = "AA:BB:CC:DD:EE:31";
    std::string target = "phone";
    const std::string capsuleAddr = "AA:BB:CC:DD:EE:32";
    NotifyAudioManagerShowCapsule(RawAddress(capsuleAddr), static_cast<uint8_t>(A2DP_STATUS_ENABLE),
        static_cast<uint8_t>(HFP_STATUS_ENABLE), target, true);
    NotifyAudioManagerShowCapsule(RawAddress(capsuleAddr), static_cast<uint8_t>(A2DP_STATUS_ENABLE),
        static_cast<uint8_t>(HFP_STATUS_ENABLE), target, false);
    NotifyAudioManagerShowCapsule(RawAddress(capsuleAddr), static_cast<uint8_t>(A2DP_STATUS_DISABLE_NO_SEIZE),
        static_cast<uint8_t>(HFP_STATUS_DISABLE), target, false);
    NotifyAudioManagerShowCapsule(RawAddress(capsuleAddr), static_cast<uint8_t>(A2DP_DISABLE_SEIZE),
        static_cast<uint8_t>(HFP_STATUS_DISABLE), target, false);
    EXPECT_TRUE(RefusePlayHelper::GetInstance()->IsShowCapsuleAfterHangUp(address));
}

/*
 * @tc.number: BluetoothHwInterfaceCovTest_CapsuleHelpers_001
 * @tc.name: capsule helpers evaluate the audio, call and playing combinations
 * @tc.desc: verify the capsule predicate branches and the enable and disable capsule notifications
 */
HWTEST_F(BluetoothHwInterfaceCovTest, BluetoothHwInterfaceCovTest_CapsuleHelpers_001, TestSize.Level1)
{
    HILOGI("BluetoothHwInterfaceCovTest_CapsuleHelpers_001 start");
    VerifyCapsulePredicates();
    VerifyEnableCapsuleNotifications();
    VerifyDisableCapsuleNotifications();
    VerifyShowCapsuleHelper();
    EXPECT_TRUE(RefusePlayHelper::GetInstance()->IsShowCapsuleAfterHangUp("AA:BB:CC:DD:EE:31"));
    EXPECT_FALSE(RefusePlayHelper::GetInstance()->IsShowCapsuleAfterHangUp("AA:BB:CC:DD:EE:99"));
    HILOGI("BluetoothHwInterfaceCovTest_CapsuleHelpers_001 end");
}

}  // namespace bluetooth
}  // namespace OHOS
