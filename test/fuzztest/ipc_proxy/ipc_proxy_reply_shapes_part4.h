/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. All rights reserved.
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


#ifndef TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_PART4_H
#define TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_PART4_H

#include "ipc_proxy_reply_shapes_types.h"

#include "bluetooth_service_ipc_interface_code.h"
#include "bluetooth_service_profile_interface_code.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {
inline constexpr ReplyEntry IPC_REPLY_TABLE_PART4[] = {
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::IS_ACL_ENCRYPTED),
        {ReplyField::BOOL}}, // IsAclEncrypted
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_DEVICE_CLASS),
        {ReplyField::INT32, ReplyField::INT32}}, // GetDeviceClass
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::SET_DEVICE_PIN),
        {ReplyField::INT32}}, // SetDevicePin
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::SET_DEVICE_PAIRING_CONFIRMATION),
        {ReplyField::INT32}}, // SetDevicePairingConfirmation
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::SET_DEVICE_PASSKEY),
        {ReplyField::BOOL}}, // SetDevicePasskey
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::PAIR_REQUEST_PEPLY),
        {ReplyField::BOOL}}, // PairRequestReply
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::READ_REMOTE_RSSI_VALUE),
        {ReplyField::BOOL}}, // ReadRemoteRssiValue
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_LOCAL_SUPPORTED_UUIDS),
        {ReplyField::INT32, ReplyField::STRING}}, // GetLocalSupportedUuids
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_DEVICE_UUIDS),
        {ReplyField::INT32, ReplyField::STRING, ReplyField::INT32}}, // GetDeviceUuids
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_REGISTER_BLE_ADAPTER_OBSERVER),
        {ReplyField::END}}, // RegisterBleAdapterObserver
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_DEREGISTER_BLE_ADAPTER_OBSERVER),
        {ReplyField::END}}, // DeregisterBleAdapterObserver
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_REGISTER_BLE_PERIPHERAL_OBSERVER),
        {ReplyField::END}}, // RegisterBlePeripheralCallback
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_DEREGISTER_BLE_PERIPHERAL_OBSERVER),
        {ReplyField::END}}, // DeregisterBlePeripheralCallback
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_LOCAL_PROFILE_UUIDS),
        {ReplyField::INT32, ReplyField::STRING, ReplyField::INT32}}, // GetLocalProfileUuids
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_SET_FAST_SCAN),
        {ReplyField::INT32}}, // SetFastScan
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_RANDOM_ADDRESS),
        {ReplyField::INT32, ReplyField::STRING}}, // GetRandomAddress
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::SYNC_RANDOM_ADDRESS),
        {ReplyField::INT32}}, // SyncRandomAddress
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::START_CREDIBLE_PAIR),
        {ReplyField::INT32}}, // StartCrediblePair
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::CONNECT_ALLOWED_PROFILES),
        {ReplyField::INT32}}, // ConnectAllowedProfiles
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::DISCONNECT_ALLOWED_PROFILES),
        {ReplyField::INT32}}, // DisconnectAllowedProfiles
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::SET_CUSTOM_TYPE),
        {ReplyField::INT32}}, // SetDeviceCustomType
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_DEVICE_INFO_ID),
        {ReplyField::INT32, ReplyField::PARCEL_REMOTE_DEVICE_INFO}}, // GetRemoteDeviceInfo
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::SATELLITE_CONTROL),
        {ReplyField::INT32}}, // SatelliteControl
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_REGISTER_RESOURCE_MANAGER_OBSERVER),
        {ReplyField::END}}, // RegisterBtResourceManagerObserver
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_DEREGISTER_RESOURCE_MANAGER_OBSERVER),
        {ReplyField::END}}, // DeregisterBtResourceManagerObserver
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_VIRTUAL_AUTO_CONN_SWITCH),
        {ReplyField::BOOL}}, // IsSupportVirtualAutoConnect
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::SET_VIRTUAL_AUTO_CONN_TYPE),
        {ReplyField::END}}, // SetVirtualAutoConnectType
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::SET_FAST_SCAN_LEVEL),
        {ReplyField::INT32}}, // SetFastScanLevel
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::UPDATE_VIRTUAL_DEVICE),
        {ReplyField::END}}, // UpdateVirtualDevice
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_ENABLE_BLUETOOTH_TO_RESTRICT_MODE),
        {ReplyField::INT32}}, // EnableBluetoothToRestrictMode
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::CTRL_DEVICE_ACTION),
        {ReplyField::INT32}}, // ControlDeviceAction
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_CONNECTION_TIME),
        {ReplyField::INT32, ReplyField::INT64}}, // GetLastConnectionTime
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_UPDATE_CLOUD_DEVICE),
        {ReplyField::INT32}}, // UpdateCloudBluetoothDevice
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_CLOUD_BOND_STATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetCloudBondState
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_DEVICE_TRANSPORT),
        {ReplyField::INT32, ReplyField::INT32}}, // GetDeviceTransport
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_UPDATE_REFUSE_POLICY),
        {ReplyField::INT32}}, // UpdateRefusePolicy
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::PROCESS_RANDOM_DEVICE_ID_COMMAND),
        {ReplyField::INT32, ReplyField::UINT32, ReplyField::STRING, ReplyField::BOOL}}, // ProcessRandomDeviceIdCommand
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GET_CAR_KEY_DFX_DATA),
        {ReplyField::INT32, ReplyField::STRING}}, // GetCarKeyDfxData
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_SET_CAR_KEY_CARD_DATA),
        {ReplyField::INT32}}, // SetCarKeyCardData
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_NOTIFY_DIALOG_RESULT),
        {ReplyField::INT32}}, // NotifyDialogResult
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_SET_CALLING_PACKAGE_NAME),
        {ReplyField::END}}, // SetCallingPackageName
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GET_CONNECTED_BLE_DEVICES),
        {ReplyField::INT32, ReplyField::UINT32, ReplyField::STRING}}, // GetConnectedBLEDevices
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::START_REMOTE_SDP_SEARCH),
        {ReplyField::INT32}}, // StartRemoteSdpSearch
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_REMOTE_SERVICES),
        {ReplyField::INT32}}, // GetRemoteServices
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::SET_CONNECTION_PRIORITY),
        {ReplyField::INT32}}, // SetConnectionPriority
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::IS_PROFILE_EXIST),
        {ReplyField::INT32, ReplyField::BOOL}}, // IsProfileExist
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_REAL_ADDRESS),
        {ReplyField::INT32, ReplyField::STRING}}, // GetRealAddress
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_VIRTUAL_ADDRESS_BY_HASH),
        {ReplyField::INT32, ReplyField::STRING}}, // GetVirtualAddressByHash
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_VERIFY_MULTI_PERMISSIONS),
        {ReplyField::INT32}}, // VerifyMultiPermissions
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_UPDATE_PHONE_TYPE),
        {ReplyField::INT32}}, // UpdateSecondaryPhonePairMode
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::SET_BT_CHANNEL_SCAN),
        {ReplyField::INT32}}, // SetBtChannelScan
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_BR_ADDRESS_BY_BLE_ADDRESS),
        {ReplyField::INT32, ReplyField::STRING}}, // GetBrAddressByBleAddress
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_BLE_MAC_BY_BR_MAC),
        {ReplyField::INT32, ReplyField::STRING}}, // GetBleMacByBrMac
    {IpcDomain::MAP_MSE,
        static_cast<uint32_t>(
            BluetoothMapMseInterfaceCode::MSE_REGISTER_OBSERVER),
        {ReplyField::END}}, // RegisterObserver
    {IpcDomain::MAP_MSE,
        static_cast<uint32_t>(
            BluetoothMapMseInterfaceCode::MSE_DEREGISTER_OBSERVER),
        {ReplyField::END}}, // DeregisterObserver
    {IpcDomain::MAP_MSE,
        static_cast<uint32_t>(
            BluetoothMapMseInterfaceCode::MSE_GET_DEVICE_STATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetDeviceState
    {IpcDomain::MAP_MSE,
        static_cast<uint32_t>(
            BluetoothMapMseInterfaceCode::MSE_DISCONNECT),
        {ReplyField::INT32}}, // Disconnect
    {IpcDomain::MAP_MSE,
        static_cast<uint32_t>(
            BluetoothMapMseInterfaceCode::MSE_GET_DEVICES_BY_STATES),
        {ReplyField::INT32, ReplyField::INT32, ReplyField::PARCEL_RAW_ADDRESS}}, // GetDevicesByStates
    {IpcDomain::MAP_MSE,
        static_cast<uint32_t>(
            BluetoothMapMseInterfaceCode::MSE_SET_CONNECTION_STRATEGY),
        {ReplyField::INT32}}, // SetConnectionStrategy
    {IpcDomain::MAP_MSE,
        static_cast<uint32_t>(
            BluetoothMapMseInterfaceCode::MSE_GET_CONNECTION_STRATEGY),
        {ReplyField::INT32, ReplyField::INT32}}, // GetConnectionStrategy
    {IpcDomain::MAP_MSE,
        static_cast<uint32_t>(
            BluetoothMapMseInterfaceCode::MSE_SET_ACCESS_AUTHORIZATION),
        {ReplyField::INT32}}, // SetMessageAccessAuthorization
    {IpcDomain::MAP_MSE,
        static_cast<uint32_t>(
            BluetoothMapMseInterfaceCode::MSE_GET_ACCESS_AUTHORIZATION),
        {ReplyField::INT32, ReplyField::INT32}}, // GetMessageAccessAuthorization
    {IpcDomain::OPP,
        static_cast<uint32_t>(
            BluetoothOppInterfaceCode::COMMAND_SEND_FILE),
        {ReplyField::INT32}}, // SendFile
    {IpcDomain::OPP,
        static_cast<uint32_t>(
            BluetoothOppInterfaceCode::COMMAND_SET_INCOMING_FILE_CONFIRMATION),
        {ReplyField::INT32}}, // SetIncomingFileConfirmation
    {IpcDomain::OPP,
        static_cast<uint32_t>(
            BluetoothOppInterfaceCode::COMMAND_GET_CURRENT_TRANSFER_INFORMATION),
        {ReplyField::INT32, ReplyField::PARCEL_OPP_TRANSFER_INFO}}, // GetCurrentTransferInformation
    {IpcDomain::OPP,
        static_cast<uint32_t>(
            BluetoothOppInterfaceCode::COMMAND_CANCEL_TRANSFER),
        {ReplyField::INT32}}, // CancelTransfer
    {IpcDomain::OPP,
        static_cast<uint32_t>(
            BluetoothOppInterfaceCode::COMMAND_REGISTER_OBSERVER),
        {ReplyField::END}}, // RegisterObserver
    {IpcDomain::OPP,
        static_cast<uint32_t>(
            BluetoothOppInterfaceCode::COMMAND_DEREGISTER_OBSERVER),
        {ReplyField::END}}, // DeregisterObserver
    {IpcDomain::OPP,
        static_cast<uint32_t>(
            BluetoothOppInterfaceCode::COMMAND_GET_DEVICE_STATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetDeviceState
    {IpcDomain::OPP,
        static_cast<uint32_t>(
            BluetoothOppInterfaceCode::COMMAND_GET_DEVICES_BY_STATES),
        {ReplyField::INT32, ReplyField::INT32, ReplyField::PARCEL_RAW_ADDRESS}}, // GetDevicesByStates
    {IpcDomain::OPP,
        static_cast<uint32_t>(
            BluetoothOppInterfaceCode::COMMAND_SET_LAST_RECEIVED_URI),
        {ReplyField::INT32}}, // SetLastReceivedFileUri
    {IpcDomain::PAN,
        static_cast<uint32_t>(
            BluetoothPanInterfaceCode::COMMAND_DISCONNECT),
        {ReplyField::INT32}}, // Disconnect
    {IpcDomain::PAN,
        static_cast<uint32_t>(
            BluetoothPanInterfaceCode::COMMAND_CONNECT),
        {ReplyField::INT32}}, // Connect
    {IpcDomain::PAN,
        static_cast<uint32_t>(
            BluetoothPanInterfaceCode::COMMAND_GET_DEVICE_STATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetDeviceState
    {IpcDomain::PAN,
        static_cast<uint32_t>(
            BluetoothPanInterfaceCode::COMMAND_GET_DEVICES_BY_STATES),
        {ReplyField::INT32, ReplyField::INT32, ReplyField::PARCEL_RAW_ADDRESS}}, // GetDevicesByStates
    {IpcDomain::PAN,
        static_cast<uint32_t>(
            BluetoothPanInterfaceCode::COMMAND_REGISTER_OBSERVER),
        {ReplyField::END}}, // RegisterObserver
    {IpcDomain::PAN,
        static_cast<uint32_t>(
            BluetoothPanInterfaceCode::COMMAND_DEREGISTER_OBSERVER),
        {ReplyField::END}}, // DeregisterObserver
    {IpcDomain::PAN,
        static_cast<uint32_t>(
            BluetoothPanInterfaceCode::COMMAND_SET_TETHERING),
        {ReplyField::INT32}}, // SetTethering
    {IpcDomain::PAN,
        static_cast<uint32_t>(
            BluetoothPanInterfaceCode::COMMAND_IS_TETHERING_ON),
        {ReplyField::INT32, ReplyField::BOOL}}, // IsTetheringOn
    {IpcDomain::PAN,
        static_cast<uint32_t>(
            BluetoothPanInterfaceCode::COMMAND_SET_CONNECT_STRATEGY),
        {ReplyField::INT32}}, // SetConnectStrategy
    {IpcDomain::PAN,
        static_cast<uint32_t>(
            BluetoothPanInterfaceCode::COMMAND_GET_CONNECT_STRATEGY),
        {ReplyField::INT32, ReplyField::INT32}}, // GetConnectStrategy
    {IpcDomain::PBAP_PSE,
        static_cast<uint32_t>(
            BluetoothPbapPseInterfaceCode::PBAP_PSE_GET_DEVICE_STATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetDeviceState
    {IpcDomain::PBAP_PSE,
        static_cast<uint32_t>(
            BluetoothPbapPseInterfaceCode::PBAP_PSE_GET_DEVICES_BY_STATES),
        {ReplyField::INT32, ReplyField::INT32, ReplyField::PARCEL_RAW_ADDRESS}}, // GetDevicesByStates
    {IpcDomain::PBAP_PSE,
        static_cast<uint32_t>(
            BluetoothPbapPseInterfaceCode::PBAP_PSE_DISCONNECT),
        {ReplyField::INT32}}, // Disconnect
    {IpcDomain::PBAP_PSE,
        static_cast<uint32_t>(
            BluetoothPbapPseInterfaceCode::PBAP_PSE_SET_CONNECTION_STRATEGY),
        {ReplyField::INT32}}, // SetConnectionStrategy
    {IpcDomain::PBAP_PSE,
        static_cast<uint32_t>(
            BluetoothPbapPseInterfaceCode::PBAP_PSE_GET_CONNECTION_STRATEGY),
        {ReplyField::INT32, ReplyField::INT32}}, // GetConnectionStrategy
    {IpcDomain::PBAP_PSE,
        static_cast<uint32_t>(
            BluetoothPbapPseInterfaceCode::PBAP_PSE_REGISTER_OBSERVER),
        {ReplyField::END}}, // RegisterObserver
    {IpcDomain::PBAP_PSE,
        static_cast<uint32_t>(
            BluetoothPbapPseInterfaceCode::PBAP_PSE_DEREGISTER_OBSERVER),
        {ReplyField::END}}, // DeregisterObserver
    {IpcDomain::PBAP_PSE,
        static_cast<uint32_t>(
            BluetoothPbapPseInterfaceCode::PBAP_PSE_SET_SHARE_TYPE),
        {ReplyField::INT32}}, // SetShareType
    {IpcDomain::PBAP_PSE,
        static_cast<uint32_t>(
            BluetoothPbapPseInterfaceCode::PBAP_PSE_GET_SHARE_TYPE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetShareType
    {IpcDomain::PBAP_PSE,
        static_cast<uint32_t>(
            BluetoothPbapPseInterfaceCode::PBAP_PSE_SET_ACCESS_AUTHORIZATION),
        {ReplyField::INT32}}, // SetPhoneBookAccessAuthorization
    {IpcDomain::PBAP_PSE,
        static_cast<uint32_t>(
            BluetoothPbapPseInterfaceCode::PBAP_PSE_GET_ACCESS_AUTHORIZATION),
        {ReplyField::INT32, ReplyField::INT32}}, // GetPhoneBookAccessAuthorization
    {IpcDomain::SOCKET,
        static_cast<uint32_t>(
            BluetoothSocketInterfaceCode::SOCKET_CONNECT),
        {ReplyField::INT32, ReplyField::FILE_DESCRIPTOR}}, // Connect
    {IpcDomain::SOCKET,
        static_cast<uint32_t>(
            BluetoothSocketInterfaceCode::SOCKET_LISTEN),
        {ReplyField::INT32, ReplyField::FILE_DESCRIPTOR}}, // Listen
    {IpcDomain::SOCKET,
        static_cast<uint32_t>(
            BluetoothSocketInterfaceCode::DEREGISTER_SERVER_OBSERVER),
        {ReplyField::INT32}}, // DeregisterServerObserver
    {IpcDomain::SOCKET,
        static_cast<uint32_t>(
            BluetoothSocketInterfaceCode::SOCKET_UPDATE_COC_PARAMS),
        {ReplyField::INT32}}, // UpdateCocConnectionParams
    {IpcDomain::SOCKET,
        static_cast<uint32_t>(
            BluetoothSocketInterfaceCode::REGISTER_CLIENT_OBSERVER),
        {ReplyField::INT32}}, // RegisterClientObserver
    {IpcDomain::SOCKET,
        static_cast<uint32_t>(
            BluetoothSocketInterfaceCode::DEREGISTER_CLIENT_OBSERVER),
        {ReplyField::INT32}}, // DeregisterClientObserver
    {IpcDomain::SOCKET,
        static_cast<uint32_t>(
            BluetoothSocketInterfaceCode::SOCKET_IS_ALLOW_CONNECT),
        {ReplyField::INT32, ReplyField::BOOL}}, // IsAllowSocketConnect
};
inline constexpr size_t IPC_REPLY_TABLE_PART4_SIZE =
    sizeof(IPC_REPLY_TABLE_PART4) / sizeof(IPC_REPLY_TABLE_PART4[0]);
} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS

#endif // TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_PART4_H
