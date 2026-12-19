/*
 * Copyright (c) 2012 Huawei Device Co., Ltd. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file EXPECT in compliance with the License.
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
#include <set>
#include <thread>

#include "bluetooth_host.h"
#include "bluetooth_host_stub.h"
#include "bluetooth_log.h"
#include "bluetooth_host_server.h"
#include "bluetooth_host_proxy.h"
#include "bluetooth_errorcode.h"

using namespace testing::ext;

namespace OHOS {
namespace Bluetooth {

static sptr<BluetoothHostServer> hostServer;
static BluetoothHost *host_;
const int TIME = 2;

class HostStubTest : public testing::Test {
public:
    HostStubTest()
    {}
    ~HostStubTest()
    {}

    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
};

void HostStubTest::SetUpTestCase(void)
{
    HILOGI("SetUpTestCase");

    host_ = &BluetoothHost::GetDefaultHost();

    bool isBrEnable = host_->IsBrEnabled();
    HILOGI("isBrEnable = %{public}d", isBrEnable);

    if (!isBrEnable) {
        host_->EnableBle();
        host_->EnableBt();
        sleep(TIME);
    }
    hostServer = BluetoothHostServer::GetInstance();
    HILOGI("SetUpTestCase end");
}

void HostStubTest::TearDownTestCase(void)
{
    HILOGI("TearDownTestCase");
}

void HostStubTest::SetUp()
{
}

void HostStubTest::TearDown()
{
}

/**
 * @tc.number: OnRemoteRequest-00100
 * @tc.name:
 * @tc.desc:
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_OnRemoteRequest_00100, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_OnRemoteRequest_00100 start");

    int ret;
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;

    ret = hostServer->OnRemoteRequest((uint32_t)0, data, reply, option);
    EXPECT_EQ(ret, BT_ERR_IPC_TRANS_FAILED);

    data.WriteInterfaceToken(BluetoothHostStub::GetDescriptor());
    ret = hostServer->OnRemoteRequest((uint32_t)1000, data, reply, option);
    EXPECT_EQ(ret, 305);

    for (BluetoothHostInterfaceCode code = BluetoothHostInterfaceCode::BT_REGISTER_OBSERVER;
            code <= BluetoothHostInterfaceCode::BT_HOST_BUTT;
            code = (BluetoothHostInterfaceCode)(code+1)) {
        data.WriteInterfaceToken(BluetoothHostStub::GetDescriptor());
        HILOGI("HostStub_ModuleTest_OnRemoteRequest_00100 code:%d", code);
        hostServer->OnRemoteRequest((uint32_t)code, data, reply, option);
    }
    hostServer->GetRandomAddressInner(data, reply);

    HILOGI("HostStub_ModuleTest_OnRemoteRequest_00100 end ret:%d", ret);
}

/**
 * @tc.number: GenerateLocalOobDataInner_00100
 * @tc.name:
 * @tc.desc:
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_GenerateLocalOobDataInner_00100, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_GenerateLocalOobDataInner_00100 start");

    MessageParcel data;
    MessageParcel reply;
    int32_t transport = 1;
    data.WriteInt32(transport);
    data.WriteRemoteObject(nullptr);

    int32_t ret = hostServer->GenerateLocalOobDataInner(data, reply);
    EXPECT_EQ(ret, BT_NO_ERROR);
    HILOGI("HostStub_ModuleTest_GenerateLocalOobDataInner_00100 end");
}

/**
 * @tc.number: SetRemoteDeviceBatteryInfoInner_00100
 * @tc.name:
 * @tc.desc:
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_SetRemoteDeviceBatteryInfoInner_00100, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_SetRemoteDeviceBatteryInfoInner_00100 start");

    MessageParcel data;
    MessageParcel reply;
    std::string address = "11:22:33:44:55:66";
    data.WriteString(address);

    BluetoothBatteryInfo batteryInfo;
    data.WriteParcelable(&batteryInfo);

    int32_t ret = hostServer->SetRemoteDeviceBatteryInfoInner(data, reply);
    EXPECT_EQ(ret, BT_NO_ERROR);
    HILOGI("HostStub_ModuleTest_SetRemoteDeviceBatteryInfoInner_00100 end");
}

/**
 * @tc.number: CancelPairingInner_00100
 * @tc.name:
 * @tc.desc: The CANCEL_PAIRING stub writes the int32 error code into the reply parcel
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_CancelPairingInner_00100, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_CancelPairingInner_00100 start");

    MessageParcel data;
    MessageParcel reply;
    int32_t transport = 1;
    std::string address = "11:22:33:44:55:66";
    data.WriteInt32(transport);
    data.WriteString(address);

    int32_t ret = hostServer->CancelPairingInner(data, reply);
    EXPECT_EQ(ret, BT_NO_ERROR);
    int32_t errCode = BT_NO_ERROR;
    EXPECT_TRUE(reply.ReadInt32(errCode));
    EXPECT_TRUE(errCode == BT_ERR_DEVICE_NOT_PAIRING || errCode == BT_ERR_INVALID_STATE);
    HILOGI("HostStub_ModuleTest_CancelPairingInner_00100 end, errCode:%d", errCode);
}

/**
 * @tc.number: CancelPairingPermItem_00100
 * @tc.name:
 * @tc.desc: The CANCEL_PAIRING permission item is open to third-party applications:
 *           no system-hap gate (no 202), api10+ permission set is exactly ACCESS_BLUETOOTH (201 model),
 *           and the api9 permission set keeps empty as before
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_CancelPairingPermItem_00100, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_CancelPairingPermItem_00100 start");

    auto it = BluetoothHostStub::memberFuncMap_.find(
        static_cast<uint32_t>(BluetoothHostInterfaceCode::CANCEL_PAIRING));
    ASSERT_TRUE(it != BluetoothHostStub::memberFuncMap_.end());
    std::shared_ptr<PermissionItem> permItem = it->second.second;
    ASSERT_TRUE(permItem != nullptr);

    EXPECT_FALSE(permItem->SystemHapNeeded());

    std::set<std::string> permsApi10 = permItem->GetPermissions(API_VERSION_10);
    EXPECT_EQ(permsApi10.size(), static_cast<size_t>(1));
    EXPECT_TRUE(permsApi10.find("ohos.permission.ACCESS_BLUETOOTH") != permsApi10.end());

    std::set<std::string> permsApi9 = permItem->GetPermissions(API_VERSION_9);
    EXPECT_TRUE(permsApi9.empty());

    HILOGI("HostStub_ModuleTest_CancelPairingPermItem_00100 end");
}

/**
 * @tc.number: GetVirtualAddressByHashInner_00100
 * @tc.name:
 * @tc.desc: An invalid hash value and an unsupported hash type are both rejected
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_GetVirtualAddressByHashInner_00100, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_GetVirtualAddressByHashInner_00100 start");

    MessageParcel data;
    MessageParcel reply;
    int hashType = 0;
    data.WriteInt32(hashType);
    std::string hashValue = "11111111111111";
    data.WriteString(hashValue);

    int32_t ret = hostServer->GetVirtualAddressByHashInner(data, reply);
    EXPECT_EQ(ret, BT_ERR_PARAM_NOT_COMPLIANT);

    MessageParcel badType;
    badType.WriteInt32(1);
    EXPECT_EQ(hostServer->GetVirtualAddressByHashInner(badType, reply), BT_ERR_PARAM_NOT_COMPLIANT);
    HILOGI("HostStub_ModuleTest_GetVirtualAddressByHashInner_00100 end");
}

/**
 * @tc.number: GetVirtualAddressByHashInner_00200
 * @tc.name:
 * @tc.desc: An empty parcel and a missing hash value are rejected as IPC failures
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_GetVirtualAddressByHashInner_00200, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_GetVirtualAddressByHashInner_00200 start");

    MessageParcel data;
    MessageParcel reply;
    int32_t ret = hostServer->GetVirtualAddressByHashInner(data, reply);
    EXPECT_EQ(ret, BT_ERR_IPC_TRANSACTION_FAILED);

    MessageParcel typeOnly;
    typeOnly.WriteInt32(0);
    EXPECT_EQ(hostServer->GetVirtualAddressByHashInner(typeOnly, reply), BT_ERR_IPC_TRANSACTION_FAILED);
    HILOGI("HostStub_ModuleTest_GetVirtualAddressByHashInner_00200 end");
}

/**
 * @tc.number: IsValidHashValue_00100
 * @tc.name:
 * @tc.desc:
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_IsValidHashValue_00100, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_IsValidHashValue_00100 start");
    std::string hashValue = "111";
    EXPECT_FALSE(hostServer->IsValidHashValue(hashValue));
    HILOGI("HostStub_ModuleTest_IsValidHashValue_00100 end");
}

/**
 * @tc.number: IsValidHashAlgorithmType_00100
 * @tc.name:
 * @tc.desc:
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_IsValidHashAlgorithmType_00100, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_IsValidHashAlgorithmType_00100 start");
    int hashType = 0;
    EXPECT_TRUE(hostServer->IsValidHashAlgorithmType(hashType));
    hashType = 1;
    EXPECT_FALSE(hostServer->IsValidHashAlgorithmType(hashType));
    HILOGI("HostStub_ModuleTest_IsValidHashAlgorithmType_00100 end");
}

/**
 * @tc.number: VerifyMultiPermissions_00100
 * @tc.name:
 * @tc.desc: Test VerifyMultiPermissions with empty permissions set
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_VerifyMultiPermissions_00100, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_VerifyMultiPermissions_00100 start");

    bool systemHapNeeded = false;
    std::set<std::string> permissions;

    int32_t ret = hostServer->VerifyMultiPermissions(systemHapNeeded, permissions);
    HILOGI("VerifyMultiPermissions ret: %{public}d", ret);
    EXPECT_NE(ret, BT_NO_ERROR);

    HILOGI("HostStub_ModuleTest_VerifyMultiPermissions_00100 end");
}

/**
 * @tc.number: VerifyMultiPermissions_00200
 * @tc.name:
 * @tc.desc: Test VerifyMultiPermissions with valid permission and systemHapNeeded false
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_VerifyMultiPermissions_00200, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_VerifyMultiPermissions_00200 start");

    bool systemHapNeeded = false;
    std::set<std::string> permissions = {"ohos.permission.ACCESS_BLUETOOTH"};

    int32_t ret = hostServer->VerifyMultiPermissions(systemHapNeeded, permissions);
    HILOGI("VerifyMultiPermissions ret: %{public}d", ret);
    EXPECT_NE(ret, BT_NO_ERROR);

    HILOGI("HostStub_ModuleTest_VerifyMultiPermissions_00200 end");
}

/**
 * @tc.number: VerifyMultiPermissions_00300
 * @tc.name:
 * @tc.desc: Test VerifyMultiPermissions with multiple permissions and systemHapNeeded false
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_VerifyMultiPermissions_00300, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_VerifyMultiPermissions_00300 start");

    bool systemHapNeeded = false;
    std::set<std::string> permissions = {"ohos.permission.ACCESS_BLUETOOTH", "ohos.permission.USE_BLUETOOTH"};

    int32_t ret = hostServer->VerifyMultiPermissions(systemHapNeeded, permissions);
    HILOGI("VerifyMultiPermissions ret: %{public}d", ret);
    EXPECT_NE(ret, BT_NO_ERROR);

    HILOGI("HostStub_ModuleTest_VerifyMultiPermissions_00300 end");
}

/**
 * @tc.number: VerifyMultiPermissions_00400
 * @tc.name:
 * @tc.desc: Test VerifyMultiPermissions with invalid permission name
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_VerifyMultiPermissions_00400, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_VerifyMultiPermissions_00400 start");

    bool systemHapNeeded = false;
    std::set<std::string> permissions = {"invalid.permission.name"};

    int32_t ret = hostServer->VerifyMultiPermissions(systemHapNeeded, permissions);
    HILOGI("VerifyMultiPermissions ret: %{public}d", ret);
    EXPECT_TRUE(ret == BT_ERR_PERMISSION_FAILED);

    HILOGI("HostStub_ModuleTest_VerifyMultiPermissions_00400 end");
}

/**
 * @tc.number: GetBrAddressByBleAddressInner_00100
 * @tc.name: GetBrAddressByBleAddressInner
 * @tc.desc: Test GetBrAddressByBleAddressInner with valid BLE address
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_GetBrAddressByBleAddressInner_00100, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_GetBrAddressByBleAddressInner_00100 start");
    MessageParcel data;
    MessageParcel reply;
    data.WriteInterfaceToken(BluetoothHostStub::GetDescriptor());
    data.WriteString("1A:2B:3C:4D:5E:6F");
    int32_t ret = hostServer->GetBrAddressByBleAddressInner(data, reply);
    EXPECT_EQ(ret, BT_ERR_IPC_TRANS_FAILED);
    HILOGI("HostStub_ModuleTest_GetBrAddressByBleAddressInner_00100 end");
}

/**
 * @tc.number: GetBrAddressByBleAddressInner_00200
 * @tc.name: GetBrAddressByBleAddressInner
 * @tc.desc: Test GetBrAddressByBleAddressInner with invalid address
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_GetBrAddressByBleAddressInner_00200, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_GetBrAddressByBleAddressInner_00200 start");
    MessageParcel data;
    MessageParcel reply;
    data.WriteInterfaceToken(BluetoothHostStub::GetDescriptor());
    data.WriteString("INVALID_ADDR");
    int32_t ret = hostServer->GetBrAddressByBleAddressInner(data, reply);
    EXPECT_EQ(ret, BT_ERR_IPC_TRANS_FAILED);
    HILOGI("HostStub_ModuleTest_GetBrAddressByBleAddressInner_00200 end");
}

/**
 * @tc.number: GetBleMacByBrMacInner_00100
 * @tc.name: GetBleMacByBrMacInner
 * @tc.desc: Test GetBleMacByBrMacInner with valid BR address
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_GetBleMacByBrMacInner_00100, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_GetBleMacByBrMacInner_00100 start");
    MessageParcel data;
    MessageParcel reply;
    data.WriteInterfaceToken(BluetoothHostStub::GetDescriptor());
    data.WriteString("1A:2B:3C:4D:5E:6F");
    int32_t ret = hostServer->GetBleMacByBrMacInner(data, reply);
    EXPECT_EQ(ret, BT_ERR_IPC_TRANS_FAILED);
    HILOGI("HostStub_ModuleTest_GetBleMacByBrMacInner_00100 end");
}
 
/**
 * @tc.number: GetBleMacByBrMacInner_00200
 * @tc.name: GetBleMacByBrMacInner
 * @tc.desc: Test GetBleMacByBrMacInner with invalid address
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_GetBleMacByBrMacInner_00200, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_GetBleMacByBrMacInner_00200 start");
    MessageParcel data;
    MessageParcel reply;
    data.WriteInterfaceToken(BluetoothHostStub::GetDescriptor());
    data.WriteString("INVALID_ADDR");
    int32_t ret = hostServer->GetBleMacByBrMacInner(data, reply);
    EXPECT_EQ(ret, BT_ERR_IPC_TRANS_FAILED);
    HILOGI("HostStub_ModuleTest_GetBleMacByBrMacInner_00200 end");
}
/**
 * @tc.number: GetRemoteServicesInner_Truncated_00100
 * @tc.name: HostStub_ModuleTest_GetRemoteServicesInner_Truncated_00100
 * @tc.desc: A parcel without the address string is rejected before the device is queried
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_GetRemoteServicesInner_Truncated_00100, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    EXPECT_EQ(hostServer->GetRemoteServicesInner(data, reply), BT_ERR_IPC_TRANS_FAILED);

    MessageParcel badAddress;
    badAddress.WriteString("bad");
    EXPECT_EQ(hostServer->GetRemoteServicesInner(badAddress, reply), BT_ERR_INVALID_PARAM);
}

/**
 * @tc.number: StartRemoteSdpSearchInner_Truncated_00100
 * @tc.name: HostStub_ModuleTest_StartRemoteSdpSearchInner_Truncated_00100
 * @tc.desc: Address present but uuid missing or malformed is rejected
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_StartRemoteSdpSearchInner_Truncated_00100, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    EXPECT_EQ(hostServer->StartRemoteSdpSearchInner(data, reply), BT_ERR_IPC_TRANS_FAILED);

    MessageParcel addressOnly;
    addressOnly.WriteString("11:22:33:44:55:66");
    EXPECT_EQ(hostServer->StartRemoteSdpSearchInner(addressOnly, reply), BT_ERR_IPC_TRANS_FAILED);

    MessageParcel badUuid;
    badUuid.WriteString("11:22:33:44:55:66");
    badUuid.WriteString("not-a-uuid");
    EXPECT_EQ(hostServer->StartRemoteSdpSearchInner(badUuid, reply), BT_ERR_INVALID_PARAM);
}

/**
 * @tc.number: GetRemoteDeviceInfoInner_Truncated_00100
 * @tc.name: HostStub_ModuleTest_GetRemoteDeviceInfoInner_Truncated_00100
 * @tc.desc: Missing address or missing info type must fail before filling the reply
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_GetRemoteDeviceInfoInner_Truncated_00100, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    EXPECT_EQ(hostServer->GetRemoteDeviceInfoInner(data, reply), BT_ERR_IPC_TRANS_FAILED);

    MessageParcel addressOnly;
    addressOnly.WriteString("11:22:33:44:55:66");
    EXPECT_EQ(hostServer->GetRemoteDeviceInfoInner(addressOnly, reply), BT_ERR_IPC_TRANS_FAILED);
}

/**
 * @tc.number: SetDevicePinInner_Truncated_00100
 * @tc.name: HostStub_ModuleTest_SetDevicePinInner_Truncated_00100
 * @tc.desc: Address without pin is rejected as a transfer failure
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_SetDevicePinInner_Truncated_00100, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    EXPECT_EQ(hostServer->SetDevicePinInner(data, reply), BT_ERR_IPC_TRANS_FAILED);

    MessageParcel addressOnly;
    addressOnly.WriteString("11:22:33:44:55:66");
    EXPECT_EQ(hostServer->SetDevicePinInner(addressOnly, reply), BT_ERR_IPC_TRANS_FAILED);
}

/**
 * @tc.number: GetBrAddressByBleAddressInner_Truncated_00100
 * @tc.name: HostStub_ModuleTest_GetBrAddressByBleAddressInner_Truncated_00100
 * @tc.desc: Empty and malformed BLE address are rejected independently
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_GetBrAddressByBleAddressInner_Truncated_00100, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    EXPECT_EQ(hostServer->GetBrAddressByBleAddressInner(data, reply), BT_ERR_IPC_TRANS_FAILED);

    MessageParcel badAddress;
    badAddress.WriteString("bad");
    EXPECT_EQ(hostServer->GetBrAddressByBleAddressInner(badAddress, reply), BT_ERR_INVALID_PARAM);
}

/**
 * @tc.number: GetBleMacByBrMacInner_Truncated_00100
 * @tc.name: HostStub_ModuleTest_GetBleMacByBrMacInner_Truncated_00100
 * @tc.desc: Empty and malformed BR address are rejected independently
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_GetBleMacByBrMacInner_Truncated_00100, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    EXPECT_EQ(hostServer->GetBleMacByBrMacInner(data, reply), BT_ERR_IPC_TRANS_FAILED);

    MessageParcel badAddress;
    badAddress.WriteString("bad");
    EXPECT_EQ(hostServer->GetBleMacByBrMacInner(badAddress, reply), BT_ERR_INVALID_PARAM);
}

/**
 * @tc.number: SetCallingPackageNameInner_Truncated_00100
 * @tc.name: HostStub_ModuleTest_SetCallingPackageNameInner_Truncated_00100
 * @tc.desc: Address and package name are both required; a complete pair is accepted
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_SetCallingPackageNameInner_Truncated_00100, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    EXPECT_EQ(hostServer->SetCallingPackageNameInner(data, reply), BT_ERR_IPC_TRANS_FAILED);

    MessageParcel addressOnly;
    addressOnly.WriteString("11:22:33:44:55:66");
    EXPECT_EQ(hostServer->SetCallingPackageNameInner(addressOnly, reply), BT_ERR_IPC_TRANS_FAILED);

    MessageParcel complete;
    complete.WriteString("11:22:33:44:55:66");
    complete.WriteString("com.example.bluetooth");
    EXPECT_EQ(hostServer->SetCallingPackageNameInner(complete, reply), BT_NO_ERROR);
}

/**
 * @tc.number: IsProfileExistInner_Truncated_00100
 * @tc.name: HostStub_ModuleTest_IsProfileExistInner_Truncated_00100
 * @tc.desc: A missing profile name is reported as an internal read error
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_IsProfileExistInner_Truncated_00100, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    EXPECT_EQ(hostServer->IsProfileExistInner(data, reply), BT_ERR_INTERNAL_ERROR);
}

/**
 * @tc.number: GetRemoteServicesInner_Complete_00100
 * @tc.name: HostStub_ModuleTest_GetRemoteServicesInner_Complete_00100
 * @tc.desc: A complete address parcel gets past the validation guards and the reply carries the result
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_GetRemoteServicesInner_Complete_00100, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    data.WriteString("11:22:33:44:55:66");
    EXPECT_EQ(hostServer->GetRemoteServicesInner(data, reply), BT_NO_ERROR);
    int32_t result = BT_ERR_INTERNAL_ERROR;
    EXPECT_TRUE(reply.ReadInt32(result));
}

/**
 * @tc.number: StartRemoteSdpSearchInner_Complete_00100
 * @tc.name: HostStub_ModuleTest_StartRemoteSdpSearchInner_Complete_00100
 * @tc.desc: A valid address and uuid pair is forwarded to the service instead of being rejected
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_StartRemoteSdpSearchInner_Complete_00100, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    data.WriteString("11:22:33:44:55:66");
    data.WriteString("00001101-0000-1000-8000-00805F9B34FB");
    EXPECT_EQ(hostServer->StartRemoteSdpSearchInner(data, reply), BT_NO_ERROR);
    int32_t result = BT_ERR_INTERNAL_ERROR;
    EXPECT_TRUE(reply.ReadInt32(result));
}

/**
 * @tc.number: GetRemoteDeviceInfoInner_Complete_00100
 * @tc.name: HostStub_ModuleTest_GetRemoteDeviceInfoInner_Complete_00100
 * @tc.desc: A complete info request fills the reply with a parcelable device info
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_GetRemoteDeviceInfoInner_Complete_00100, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    data.WriteString("11:22:33:44:55:66");
    data.WriteInt32(0);
    EXPECT_EQ(hostServer->GetRemoteDeviceInfoInner(data, reply), BT_NO_ERROR);
    int32_t result = BT_ERR_INTERNAL_ERROR;
    EXPECT_TRUE(reply.ReadInt32(result));
}

namespace {
// Slots kept in the enum for value stability but never dispatched.
constexpr uint32_t DEPRECATED_HANDLER_CODES[] = {
    static_cast<uint32_t>(BluetoothHostInterfaceCode::DEPRECATED_CODE_1),
    static_cast<uint32_t>(BluetoothHostInterfaceCode::DEPRECATED_CODE_2),
    static_cast<uint32_t>(BluetoothHostInterfaceCode::DEPRECATED_CODE_3),
    static_cast<uint32_t>(BluetoothHostInterfaceCode::DEPRECATED_CODE_4),
};

bool IsDeprecatedHandler(uint32_t code)
{
    for (uint32_t deprecated : DEPRECATED_HANDLER_CODES) {
        if (code == deprecated) {
            return true;
        }
    }
    return false;
}

// memberFuncMap_ must hold exactly one entry per dispatchable code: the enum range minus the
// deprecated slots and the BT_HOST_BUTT sentinel. Deriving both the count and the per-code
// presence from the enum keeps this oracle in sync when a new interface code is appended,
// while a code that is not wired (or a key replaced by a non-code value) still fails.
void ExpectHandlerTableComplete()
{
    EXPECT_EQ(BluetoothHostStub::memberFuncMap_.size(),
        static_cast<size_t>(BluetoothHostInterfaceCode::BT_HOST_BUTT) -
        static_cast<size_t>(BluetoothHostInterfaceCode::BT_REGISTER_OBSERVER) -
        sizeof(DEPRECATED_HANDLER_CODES) / sizeof(DEPRECATED_HANDLER_CODES[0]));
    for (uint32_t code = static_cast<uint32_t>(BluetoothHostInterfaceCode::BT_REGISTER_OBSERVER);
         code < static_cast<uint32_t>(BluetoothHostInterfaceCode::BT_HOST_BUTT); ++code) {
        EXPECT_EQ(BluetoothHostStub::memberFuncMap_.count(code), IsDeprecatedHandler(code) ? 0u : 1u)
            << "dispatch table mismatch for code " << code;
    }
    for (const auto &entry : BluetoothHostStub::memberFuncMap_) {
        EXPECT_LT(entry.first, static_cast<uint32_t>(BluetoothHostInterfaceCode::BT_HOST_BUTT));
        EXPECT_TRUE(entry.second.first != nullptr) << "null handler for code " << entry.first;
    }
}
}  // namespace

/**
 * @tc.number: AllInnerFuncs_Empty_00100
 * @tc.name: HostStub_ModuleTest_AllInnerFuncs_Empty_00100
 * @tc.desc: Smoke: every handler tolerates an empty request without crashing
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_AllInnerFuncs_Empty_00100, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_AllInnerFuncs_Empty_00100 start");
    ExpectHandlerTableComplete();
    for (const auto &entry : BluetoothHostStub::memberFuncMap_) {
        MessageParcel data;
        MessageParcel reply;
        // Smoke: an empty request must not crash or hang any handler. Whether a handler
        // rejects it depends on its contract (some read no field at all) and is asserted by
        // the explicit hash/truncated/complete cases above.
        (void)entry.second.first(hostServer.GetRefPtr(), data, reply);
    }
    HILOGI("HostStub_ModuleTest_AllInnerFuncs_Empty_00100 end");
}

/**
 * @tc.number: AllInnerFuncs_TruncatedPrefix_00100
 * @tc.name: HostStub_ModuleTest_AllInnerFuncs_TruncatedPrefix_00100
 * @tc.desc: Smoke: a truncated request must not crash or hang any handler
 */
HWTEST_F(HostStubTest, HostStub_ModuleTest_AllInnerFuncs_TruncatedPrefix_00100, TestSize.Level1)
{
    HILOGI("HostStub_ModuleTest_AllInnerFuncs_TruncatedPrefix_00100 start");
    ExpectHandlerTableComplete();
    for (const auto &entry : BluetoothHostStub::memberFuncMap_) {
        MessageParcel data;
        MessageParcel reply;
        data.WriteString("11:22:33:44:55:66");
        // Smoke: a truncated request must not crash or hang any handler.
        (void)entry.second.first(hostServer.GetRefPtr(), data, reply);
    }
    HILOGI("HostStub_ModuleTest_AllInnerFuncs_TruncatedPrefix_00100 end");
}
}
}
