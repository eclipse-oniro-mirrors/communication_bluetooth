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

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "bluetooth_errorcode.h"
#include "bluetooth_host.h"
#include "bluetooth_host_server.h"
#include "bluetooth_host_stub.h"
#include "bluetooth_log.h"

using namespace testing::ext;

namespace OHOS {
namespace Bluetooth {
namespace {
struct HostStubHandlerCase {
    int32_t (BluetoothHostStub::*handler)(MessageParcel &, MessageParcel &);
    std::vector<std::string> fields;
    int32_t expected;
    const char *name;
    int32_t alternate = -1;
};

bool WriteDummyField(MessageParcel &data, const std::string &type)
{
    if (type == "ReadBool") {
        return data.WriteBool(false);
    }
    if (type == "ReadInt32") {
        return data.WriteInt32(0);
    }
    if (type == "ReadInt32One") {
        return data.WriteInt32(1);
    }
    if (type == "ReadUint32") {
        return data.WriteUint32(0);
    }
    if (type == "ReadString") {
        return data.WriteString(std::string("00:11:22:33:44:55"));
    }
    return false;
}


void AppendHostStubCases1(std::vector<HostStubHandlerCase> &cases)
{
    const std::vector<HostStubHandlerCase> part = {
        {&BluetoothHostStub::DisableBtInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "DisableBtInner/ReadBool#1"},
        {&BluetoothHostStub::GenerateLocalOobDataInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "GenerateLocalOobDataInner/ReadInt32#1"},
        {&BluetoothHostStub::EnableBleInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "EnableBleInner/ReadBool#1"},
        {&BluetoothHostStub::EnableBleInner,
         {"ReadBool"},
         BT_ERR_IPC_TRANS_FAILED, "EnableBleInner/ReadBool#2"},
        {&BluetoothHostStub::GetDeviceTypeInner,
         {},
         TRANSACTION_ERR, "GetDeviceTypeInner/ReadInt32#1"},
        {&BluetoothHostStub::GetDeviceTypeInner,
         {"ReadInt32"},
         TRANSACTION_ERR, "GetDeviceTypeInner/ReadString#1"},
        {&BluetoothHostStub::GetPhonebookPermissionInner,
         {},
         TRANSACTION_ERR, "GetPhonebookPermissionInner/ReadString#1"},
        {&BluetoothHostStub::SetPhonebookPermissionInner,
         {},
         TRANSACTION_ERR, "SetPhonebookPermissionInner/ReadString#1"},
        {&BluetoothHostStub::SetPhonebookPermissionInner,
         {"ReadString"},
         TRANSACTION_ERR, "SetPhonebookPermissionInner/ReadInt32#1"},
        {&BluetoothHostStub::GetMessagePermissionInner,
         {},
         TRANSACTION_ERR, "GetMessagePermissionInner/ReadString#1"},
        {&BluetoothHostStub::SetMessagePermissionInner,
         {},
         TRANSACTION_ERR, "SetMessagePermissionInner/ReadString#1"},
        {&BluetoothHostStub::SetMessagePermissionInner,
         {"ReadString"},
         TRANSACTION_ERR, "SetMessagePermissionInner/ReadInt32#1"},
        {&BluetoothHostStub::GetPowerModeInner,
         {},
         TRANSACTION_ERR, "GetPowerModeInner/ReadString#1"},
    };
    cases.insert(cases.end(), part.begin(), part.end());
}

void AppendHostStubCases2(std::vector<HostStubHandlerCase> &cases)
{
    const std::vector<HostStubHandlerCase> part = {
        {&BluetoothHostStub::GetDeviceNameInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "GetDeviceNameInner/ReadInt32#1"},
        {&BluetoothHostStub::GetDeviceNameInner,
         {"ReadInt32"},
         BT_ERR_IPC_TRANS_FAILED, "GetDeviceNameInner/ReadString#1"},
        {&BluetoothHostStub::GetDeviceNameInner,
         {"ReadInt32", "ReadString"},
         BT_ERR_IPC_TRANS_FAILED, "GetDeviceNameInner/ReadBool#1"},
        {&BluetoothHostStub::GetDeviceAliasInner,
         {},
         TRANSACTION_ERR, "GetDeviceAliasInner/ReadString#1"},
        {&BluetoothHostStub::SetDeviceAliasInner,
         {},
         TRANSACTION_ERR, "SetDeviceAliasInner/ReadString#1"},
        {&BluetoothHostStub::SetDeviceAliasInner,
         {"ReadString"},
         TRANSACTION_ERR, "SetDeviceAliasInner/ReadString#2"},
        {&BluetoothHostStub::GetRemoteDeviceBatteryInfoInner,
         {},
         BT_ERR_INTERNAL_ERROR, "GetRemoteDeviceBatteryInfoInner/ReadString#1"},
        {&BluetoothHostStub::SetRemoteDeviceBatteryInfoInner,
         {},
         BT_ERR_INTERNAL_ERROR, "SetRemoteDeviceBatteryInfoInner/ReadString#1"},
        {&BluetoothHostStub::GetPairStateInner,
         {},
         TRANSACTION_ERR, "GetPairStateInner/ReadInt32#1"},
        {&BluetoothHostStub::GetPairStateInner,
         {"ReadInt32"},
         TRANSACTION_ERR, "GetPairStateInner/ReadString#1"},
        {&BluetoothHostStub::StartPairInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "StartPairInner/ReadInt32#1"},
        {&BluetoothHostStub::StartCrediblePairInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "StartCrediblePairInner/ReadInt32#1"},
        {&BluetoothHostStub::StartCrediblePairInner,
         {"ReadInt32"},
         BT_ERR_IPC_TRANS_FAILED, "StartCrediblePairInner/ReadString#1"},
    };
    cases.insert(cases.end(), part.begin(), part.end());
}

void AppendHostStubCases3(std::vector<HostStubHandlerCase> &cases)
{
    const std::vector<HostStubHandlerCase> part = {
        {&BluetoothHostStub::CancelPairingInner,
         {},
         TRANSACTION_ERR, "CancelPairingInner/ReadInt32#1"},
        {&BluetoothHostStub::CancelPairingInner,
         {"ReadInt32"},
         TRANSACTION_ERR, "CancelPairingInner/ReadString#1"},
        {&BluetoothHostStub::IsBondedFromLocalInner,
         {},
         TRANSACTION_ERR, "IsBondedFromLocalInner/ReadInt32#1"},
        {&BluetoothHostStub::IsBondedFromLocalInner,
         {"ReadInt32"},
         TRANSACTION_ERR, "IsBondedFromLocalInner/ReadString#1"},
        {&BluetoothHostStub::SetDevicePinInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "SetDevicePinInner/ReadString#1"},
        {&BluetoothHostStub::SetDevicePinInner,
         {"ReadString"},
         BT_ERR_IPC_TRANS_FAILED, "SetDevicePinInner/ReadString#2"},
        {&BluetoothHostStub::IsAclConnectedInner,
         {},
         TRANSACTION_ERR, "IsAclConnectedInner/ReadInt32#1"},
        {&BluetoothHostStub::IsAclConnectedInner,
         {"ReadInt32"},
         TRANSACTION_ERR, "IsAclConnectedInner/ReadString#1"},
        {&BluetoothHostStub::GetConnectedBLEDevicesInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "GetConnectedBLEDevicesInner/ReadInt32#1"},
        {&BluetoothHostStub::IsAclEncryptedInner,
         {},
         TRANSACTION_ERR, "IsAclEncryptedInner/ReadInt32#1"},
        {&BluetoothHostStub::IsAclEncryptedInner,
         {"ReadInt32"},
         TRANSACTION_ERR, "IsAclEncryptedInner/ReadString#1"},
        {&BluetoothHostStub::GetDeviceClassInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "GetDeviceClassInner/ReadString#1"},
        {&BluetoothHostStub::SetDevicePairingConfirmationInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "SetDevicePairingConfirmationInner/ReadInt32#1"},
    };
    cases.insert(cases.end(), part.begin(), part.end());
}

void AppendHostStubCases4(std::vector<HostStubHandlerCase> &cases)
{
    const std::vector<HostStubHandlerCase> part = {
        {&BluetoothHostStub::SetDevicePairingConfirmationInner,
         {"ReadInt32"},
         BT_ERR_IPC_TRANS_FAILED, "SetDevicePairingConfirmationInner/ReadString#1"},
        {&BluetoothHostStub::SetDevicePairingConfirmationInner,
         {"ReadInt32", "ReadString"},
         BT_ERR_IPC_TRANS_FAILED, "SetDevicePairingConfirmationInner/ReadBool#1"},
        {&BluetoothHostStub::SetDevicePasskeyInner,
         {},
         TRANSACTION_ERR, "SetDevicePasskeyInner/ReadInt32#1"},
        {&BluetoothHostStub::SetDevicePasskeyInner,
         {"ReadInt32"},
         TRANSACTION_ERR, "SetDevicePasskeyInner/ReadString#1"},
        {&BluetoothHostStub::SetDevicePasskeyInner,
         {"ReadInt32", "ReadString"},
         TRANSACTION_ERR, "SetDevicePasskeyInner/ReadInt32#2"},
        {&BluetoothHostStub::SetDevicePasskeyInner,
         {"ReadInt32", "ReadString", "ReadInt32"},
         TRANSACTION_ERR, "SetDevicePasskeyInner/ReadBool#1"},
        {&BluetoothHostStub::PairRequestReplyInner,
         {},
         TRANSACTION_ERR, "PairRequestReplyInner/ReadInt32#1"},
        {&BluetoothHostStub::PairRequestReplyInner,
         {"ReadInt32"},
         TRANSACTION_ERR, "PairRequestReplyInner/ReadString#1"},
        {&BluetoothHostStub::PairRequestReplyInner,
         {"ReadInt32", "ReadString"},
         TRANSACTION_ERR, "PairRequestReplyInner/ReadBool#1"},
        {&BluetoothHostStub::ReadRemoteRssiValueInner,
         {},
         TRANSACTION_ERR, "ReadRemoteRssiValueInner/ReadString#1"},
        {&BluetoothHostStub::GetDeviceUuidsInner,
         {},
         TRANSACTION_ERR, "GetDeviceUuidsInner/ReadString#1"},
        {&BluetoothHostStub::SetFastScanInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "SetFastScanInner/ReadBool#1"},
        {&BluetoothHostStub::GetRandomAddressInner,
         {},
         TRANSACTION_ERR, "GetRandomAddressInner/ReadString#1"},
    };
    cases.insert(cases.end(), part.begin(), part.end());
}

void AppendHostStubCases5(std::vector<HostStubHandlerCase> &cases)
{
    const std::vector<HostStubHandlerCase> part = {
        {&BluetoothHostStub::GetRandomAddressInner,
         {"ReadString"},
         TRANSACTION_ERR, "GetRandomAddressInner/ReadUint64#1"},
        {&BluetoothHostStub::GetRealAddressInner,
         {},
         BT_ERR_INTERNAL_ERROR, "GetRealAddressInner/ReadString#1"},
        {&BluetoothHostStub::SyncRandomAddressInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "SyncRandomAddressInner/ReadString#1"},
        {&BluetoothHostStub::SyncRandomAddressInner,
         {"ReadString"},
         BT_ERR_IPC_TRANS_FAILED, "SyncRandomAddressInner/ReadString#2"},
        {&BluetoothHostStub::ConnectAllowedProfilesInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "ConnectAllowedProfilesInner/ReadString#1"},
        {&BluetoothHostStub::DisconnectAllowedProfilesInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "DisconnectAllowedProfilesInner/ReadString#1"},
        {&BluetoothHostStub::SetDeviceCustomTypeInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "SetDeviceCustomTypeInner/ReadString#1"},
        {&BluetoothHostStub::SetDeviceCustomTypeInner,
         {"ReadString"},
         BT_ERR_IPC_TRANS_FAILED, "SetDeviceCustomTypeInner/ReadInt32#1"},
        {&BluetoothHostStub::GetRemoteDeviceInfoInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "GetRemoteDeviceInfoInner/ReadString#1"},
        {&BluetoothHostStub::GetRemoteDeviceInfoInner,
         {"ReadString"},
         BT_ERR_IPC_TRANS_FAILED, "GetRemoteDeviceInfoInner/ReadInt32#1"},
        {&BluetoothHostStub::UpdateVirtualDeviceInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "UpdateVirtualDeviceInner/ReadInt32#1"},
        {&BluetoothHostStub::UpdateVirtualDeviceInner,
         {"ReadInt32", "ReadInt32"},
         BT_ERR_IPC_TRANS_FAILED, "UpdateVirtualDeviceInner/ReadString#1"},
        {&BluetoothHostStub::SatelliteControlInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "SatelliteControlInner/ReadInt32#1"},
    };
    cases.insert(cases.end(), part.begin(), part.end());
}

void AppendHostStubCases6(std::vector<HostStubHandlerCase> &cases)
{
    const std::vector<HostStubHandlerCase> part = {
        {&BluetoothHostStub::SatelliteControlInner,
         {"ReadInt32"},
         BT_ERR_IPC_TRANS_FAILED, "SatelliteControlInner/ReadInt32#2"},
        {&BluetoothHostStub::IsSupportVirtualAutoConnectInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "IsSupportVirtualAutoConnectInner/ReadString#1"},
        {&BluetoothHostStub::SetVirtualAutoConnectTypeInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "SetVirtualAutoConnectTypeInner/ReadString#1"},
        {&BluetoothHostStub::SetVirtualAutoConnectTypeInner,
         {"ReadString"},
         BT_ERR_IPC_TRANS_FAILED, "SetVirtualAutoConnectTypeInner/ReadInt32#1"},
        {&BluetoothHostStub::SetVirtualAutoConnectTypeInner,
         {"ReadString", "ReadInt32"},
         BT_ERR_IPC_TRANS_FAILED, "SetVirtualAutoConnectTypeInner/ReadInt32#2"},
        {&BluetoothHostStub::SetFastScanLevelInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "SetFastScanLevelInner/ReadInt32#1"},
        {&BluetoothHostStub::ControlDeviceActionInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "ControlDeviceActionInner/ReadString#1"},
        {&BluetoothHostStub::ControlDeviceActionInner,
         {"ReadString"},
         BT_ERR_IPC_TRANS_FAILED, "ControlDeviceActionInner/ReadUint32#1"},
        {&BluetoothHostStub::ControlDeviceActionInner,
         {"ReadString", "ReadUint32"},
         BT_ERR_IPC_TRANS_FAILED, "ControlDeviceActionInner/ReadUint32#2"},
        {&BluetoothHostStub::ControlDeviceActionInner,
         {"ReadString", "ReadUint32", "ReadUint32"},
         BT_ERR_IPC_TRANS_FAILED, "ControlDeviceActionInner/ReadUint32#3"},
        {&BluetoothHostStub::GetLastConnectionTimeInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "GetLastConnectionTimeInner/ReadString#1"},
        {&BluetoothHostStub::GetCloudBondStateInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "GetCloudBondStateInner/ReadString#1"},
        {&BluetoothHostStub::GetDeviceTransportInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "GetDeviceTransportInner/ReadString#1"},
    };
    cases.insert(cases.end(), part.begin(), part.end());
}

void AppendHostStubCases7(std::vector<HostStubHandlerCase> &cases)
{
    const std::vector<HostStubHandlerCase> part = {
        {&BluetoothHostStub::UpdateCloudBluetoothDeviceInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "UpdateCloudBluetoothDeviceInner/ReadInt32#1"},
        // UpdateRefusePolicyInner compiles to a no-op when BLUETOOTH_KIA_ENABLE is off, so both the
        // guarded error and the no-op success are valid depending on the product build.
        {&BluetoothHostStub::UpdateRefusePolicyInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "UpdateRefusePolicyInner/ReadInt32#1", BT_NO_ERROR},
        {&BluetoothHostStub::UpdateRefusePolicyInner,
         {"ReadInt32", "ReadInt32"},
         BT_ERR_IPC_TRANS_FAILED, "UpdateRefusePolicyInner/ReadInt32#2", BT_NO_ERROR},
        {&BluetoothHostStub::UpdateRefusePolicyInner,
         {"ReadInt32", "ReadInt32", "ReadInt32", "ReadInt32"},
         BT_ERR_IPC_TRANS_FAILED, "UpdateRefusePolicyInner/ReadInt64#1", BT_NO_ERROR},
        {&BluetoothHostStub::SetCarKeyCardDataInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "SetCarKeyCardDataInner/ReadString#1"},
        {&BluetoothHostStub::SetCarKeyCardDataInner,
         {"ReadString"},
         BT_ERR_IPC_TRANS_FAILED, "SetCarKeyCardDataInner/ReadInt32#1"},
        {&BluetoothHostStub::NotifyDialogResultInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "NotifyDialogResultInner/ReadUint32#1"},
        {&BluetoothHostStub::NotifyDialogResultInner,
         {"ReadUint32"},
         BT_ERR_IPC_TRANS_FAILED, "NotifyDialogResultInner/ReadBool#1"},
        {&BluetoothHostStub::IsProfileExistInner,
         {},
         BT_ERR_INTERNAL_ERROR, "IsProfileExistInner/ReadString#1"},
        {&BluetoothHostStub::SetCallingPackageNameInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "SetCallingPackageNameInner/ReadString#1"},
        {&BluetoothHostStub::SetCallingPackageNameInner,
         {"ReadString"},
         BT_ERR_IPC_TRANS_FAILED, "SetCallingPackageNameInner/ReadString#2"},
        {&BluetoothHostStub::StartRemoteSdpSearchInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "StartRemoteSdpSearchInner/ReadString#1"},
        {&BluetoothHostStub::StartRemoteSdpSearchInner,
         {"ReadString"},
         BT_ERR_IPC_TRANS_FAILED, "StartRemoteSdpSearchInner/ReadString#2"},
    };
    cases.insert(cases.end(), part.begin(), part.end());
}

void AppendHostStubCases8(std::vector<HostStubHandlerCase> &cases)
{
    const std::vector<HostStubHandlerCase> part = {
        {&BluetoothHostStub::GetRemoteServicesInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "GetRemoteServicesInner/ReadString#1"},
        {&BluetoothHostStub::GetVirtualAddressByHashInner,
         {},
         BT_ERR_IPC_TRANSACTION_FAILED, "GetVirtualAddressByHashInner/ReadInt32#1"},
        {&BluetoothHostStub::GetVirtualAddressByHashInner,
         {"ReadInt32"},
         BT_ERR_IPC_TRANSACTION_FAILED, "GetVirtualAddressByHashInner/ReadString#1"},
        {&BluetoothHostStub::SetConnectionPriorityInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "SetConnectionPriorityInner/ReadString#1"},
        {&BluetoothHostStub::SetConnectionPriorityInner,
         {"ReadString"},
         BT_ERR_IPC_TRANS_FAILED, "SetConnectionPriorityInner/ReadInt32#1"},
        {&BluetoothHostStub::VerifyMultiPermissionsInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "VerifyMultiPermissionsInner/ReadBool#1"},
        {&BluetoothHostStub::VerifyMultiPermissionsInner,
         {"ReadBool"},
         BT_ERR_IPC_TRANS_FAILED, "VerifyMultiPermissionsInner/ReadInt32#1"},
        {&BluetoothHostStub::VerifyMultiPermissionsInner,
         {"ReadBool", "ReadInt32One"},
         BT_ERR_IPC_TRANS_FAILED, "VerifyMultiPermissionsInner/ReadString#1"},
        {&BluetoothHostStub::UpdateSecondaryPhonePairModeInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "UpdateSecondaryPhonePairModeInner/ReadInt32#1"},
        {&BluetoothHostStub::SetBtChannelScanInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "SetBtChannelScanInner/ReadBool#1"},
        {&BluetoothHostStub::SetBtChannelScanInner,
         {"ReadBool", "ReadBool"},
         BT_ERR_IPC_TRANS_FAILED, "SetBtChannelScanInner/ReadUint32#1"},
        {&BluetoothHostStub::GetBrAddressByBleAddressInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "GetBrAddressByBleAddressInner/ReadString#1"},
        {&BluetoothHostStub::GetBleMacByBrMacInner,
         {},
         BT_ERR_IPC_TRANS_FAILED, "GetBleMacByBrMacInner/ReadString#1"},
    };
    cases.insert(cases.end(), part.begin(), part.end());
}

std::vector<HostStubHandlerCase> BuildHostStubCases()
{
    std::vector<HostStubHandlerCase> cases;
    AppendHostStubCases1(cases);
    AppendHostStubCases2(cases);
    AppendHostStubCases3(cases);
    AppendHostStubCases4(cases);
    AppendHostStubCases5(cases);
    AppendHostStubCases6(cases);
    AppendHostStubCases7(cases);
    AppendHostStubCases8(cases);
    return cases;
}

}  // namespace

class HostStubTruncationTest : public testing::Test {
public:
    static void SetUpTestCase()
    {
        hostServer_ = BluetoothHostServer::GetInstance();
    }

    static void TearDownTestCase()
    {
        hostServer_ = nullptr;
    }

    static sptr<BluetoothHostServer> hostServer_;
};

sptr<BluetoothHostServer> HostStubTruncationTest::hostServer_ = nullptr;

/**
 * @tc.name: HostStub_TruncatedPayload_00100
 * @tc.desc: A payload truncated before a guarded field is rejected with that guard's return code
 */
HWTEST_F(HostStubTruncationTest, HostStub_TruncatedPayload_00100, TestSize.Level1)
{
    auto cases = BuildHostStubCases();
    ASSERT_FALSE(cases.empty());
    for (const auto &item : cases) {
        SCOPED_TRACE(item.name);
        MessageParcel data;
        MessageParcel reply;
        for (const auto &field : item.fields) {
            ASSERT_TRUE(WriteDummyField(data, field));
        }
        int32_t ret = (hostServer_.GetRefPtr()->*(item.handler))(data, reply);
        EXPECT_TRUE(ret == item.expected || ret == item.alternate)
            << item.name << ": ret=" << ret << ", expected=" << item.expected
            << " or alternate=" << item.alternate;
    }
}

/**
 * @tc.name: HostStub_Dispatch_00100
 * @tc.desc: A wrong interface token is rejected and an unknown code falls through to the stub default
 */
HWTEST_F(HostStubTruncationTest, HostStub_Dispatch_00100, TestSize.Level1)
{
    MessageOption option;
    {
        MessageParcel data;
        MessageParcel reply;
        data.WriteInterfaceToken(std::u16string(u"wrong.token"));
        int32_t ret = hostServer_->OnRemoteRequest(
            static_cast<uint32_t>(BluetoothHostInterfaceCode::BT_REGISTER_OBSERVER), data, reply, option);
        EXPECT_EQ(ret, BT_ERR_IPC_TRANS_FAILED);
    }
    {
        MessageParcel data;
        MessageParcel reply;
        data.WriteInterfaceToken(BluetoothHostStub::GetDescriptor());
        int32_t ret = hostServer_->OnRemoteRequest(0xFFFFU, data, reply, option);
        EXPECT_EQ(ret, 305);
    }
}

}  // namespace Bluetooth
}  // namespace OHOS
