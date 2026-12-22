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


#ifndef TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_PART3_H
#define TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_PART3_H

#include "ipc_proxy_reply_shapes_types.h"

#include "bluetooth_service_ipc_interface_code.h"
#include "bluetooth_service_profile_interface_code.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {
inline constexpr ReplyEntry IPC_REPLY_TABLE_PART3[] = {
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_GET_DEVICES_BY_STATES),
        {ReplyField::UINT32, ReplyField::PARCEL_RAW_ADDRESS}}, // GetDevicesByStates
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_GET_DEVICE_STATE),
        {ReplyField::INT32}}, // GetDeviceState
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_GET_SCO_STATE),
        {ReplyField::INT32}}, // GetScoState
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_SEND_DTMF_TONE),
        {ReplyField::BOOL}}, // SendDTMFTone
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_CONNECT),
        {ReplyField::INT32}}, // Connect
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_DISCONNECT),
        {ReplyField::INT32}}, // Disconnect
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_OPEN_VOICE_RECOGNITION),
        {ReplyField::BOOL}}, // OpenVoiceRecognition
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_CLOSE_VOICE_RECOGNITION),
        {ReplyField::BOOL}}, // CloseVoiceRecognition
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_GET_CURRENT_CALL_LIST),
        {ReplyField::UINT32, ReplyField::PARCEL_HFP_HF_CALL}}, // GetCurrentCallList
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_ACCEPT_INCOMING_CALL),
        {ReplyField::BOOL}}, // AcceptIncomingCall
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_HOLD_ACTIVE_CALL),
        {ReplyField::BOOL}}, // HoldActiveCall
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_REJECT_INCOMING_CALL),
        {ReplyField::BOOL}}, // RejectIncomingCall
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_HANDLE_INCOMING_CALL),
        {ReplyField::BOOL}}, // HandleIncomingCall
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_HANDLE_MULLTI_CALL),
        {ReplyField::BOOL}}, // HandleMultiCall
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_DIAL_LAST_NUMBER),
        {ReplyField::BOOL}}, // DialLastNumber
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_DIAL_MEMORY),
        {ReplyField::BOOL}}, // DialMemory
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_FINISH_ATIVE_CALL),
        {ReplyField::BOOL}}, // FinishActiveCall
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_START_DIAL),
        {ReplyField::INT32}}, // StartDial
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_REGISTER_OBSERVER),
        {ReplyField::END}}, // RegisterObserver
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_DEREGISTER_OBSERVER),
        {ReplyField::END}}, // DeregisterObserver
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_SEND_VOICE_TAG),
        {ReplyField::BOOL}}, // SendVoiceTag
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_SEND_KEY_PRESSED),
        {ReplyField::BOOL}}, // SendKeyPressed
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_SET_CONNECT_STRATEGY),
        {ReplyField::INT32}}, // SetConnectStrategy
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_GET_CONNECT_STRATEGY),
        {ReplyField::INT32, ReplyField::INT32}}, // GetConnectStrategy
    {IpcDomain::HID_DEVICE,
        static_cast<uint32_t>(
            BluetoothHidDeviceInterfaceCode::COMMAND_REGISTER_APP),
        {ReplyField::INT32}}, // RegisterHidDevice
    {IpcDomain::HID_DEVICE,
        static_cast<uint32_t>(
            BluetoothHidDeviceInterfaceCode::COMMAND_UNREGISTER_APP),
        {ReplyField::INT32}}, // UnregisterHidDevice
    {IpcDomain::HID_DEVICE,
        static_cast<uint32_t>(
            BluetoothHidDeviceInterfaceCode::COMMAND_CONNECT),
        {ReplyField::INT32}}, // Connect
    {IpcDomain::HID_DEVICE,
        static_cast<uint32_t>(
            BluetoothHidDeviceInterfaceCode::COMMAND_DISCONNECT),
        {ReplyField::INT32}}, // Disconnect
    {IpcDomain::HID_DEVICE,
        static_cast<uint32_t>(
            BluetoothHidDeviceInterfaceCode::COMMAND_GET_CONNECTION_STATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetConnectionState
    {IpcDomain::HID_DEVICE,
        static_cast<uint32_t>(
            BluetoothHidDeviceInterfaceCode::COMMAND_GET_CONNECTED_DEVICES),
        {ReplyField::INT32, ReplyField::INT32, ReplyField::PARCEL_RAW_ADDRESS}}, // GetConnectedDevices
    {IpcDomain::HID_DEVICE,
        static_cast<uint32_t>(
            BluetoothHidDeviceInterfaceCode::COMMAND_REGISTER_OBSERVER),
        {ReplyField::END}}, // RegisterObserver
    {IpcDomain::HID_DEVICE,
        static_cast<uint32_t>(
            BluetoothHidDeviceInterfaceCode::COMMAND_DEREGISTER_OBSERVER),
        {ReplyField::END}}, // DeregisterObserver
    {IpcDomain::HID_DEVICE,
        static_cast<uint32_t>(
            BluetoothHidDeviceInterfaceCode::COMMAND_SEND_REPORT),
        {ReplyField::INT32}}, // SendReport
    {IpcDomain::HID_DEVICE,
        static_cast<uint32_t>(
            BluetoothHidDeviceInterfaceCode::COMMAND_REPLY_REPORT),
        {ReplyField::INT32}}, // ReplyReport
    {IpcDomain::HID_DEVICE,
        static_cast<uint32_t>(
            BluetoothHidDeviceInterfaceCode::COMMAND_REPORT_ERROR),
        {ReplyField::INT32}}, // ReportError
    {IpcDomain::HID_DEVICE,
        static_cast<uint32_t>(
            BluetoothHidDeviceInterfaceCode::COMMAND_SET_CONNECT_STRATEGY),
        {ReplyField::INT32}}, // SetConnectStrategy
    {IpcDomain::HID_DEVICE,
        static_cast<uint32_t>(
            BluetoothHidDeviceInterfaceCode::COMMAND_GET_CONNECT_STRATEGY),
        {ReplyField::INT32, ReplyField::INT32}}, // GetConnectStrategy
    {IpcDomain::HID_HOST,
        static_cast<uint32_t>(
            BluetoothHidHostInterfaceCode::COMMAND_CONNECT),
        {ReplyField::INT32}}, // Connect
    {IpcDomain::HID_HOST,
        static_cast<uint32_t>(
            BluetoothHidHostInterfaceCode::COMMAND_DISCONNECT),
        {ReplyField::INT32}}, // Disconnect
    {IpcDomain::HID_HOST,
        static_cast<uint32_t>(
            BluetoothHidHostInterfaceCode::COMMAND_GET_DEVICE_STATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetDeviceState
    {IpcDomain::HID_HOST,
        static_cast<uint32_t>(
            BluetoothHidHostInterfaceCode::COMMAND_GET_DEVICES_BY_STATES),
        {ReplyField::INT32, ReplyField::INT32, ReplyField::PARCEL_RAW_ADDRESS}}, // GetDevicesByStates
    {IpcDomain::HID_HOST,
        static_cast<uint32_t>(
            BluetoothHidHostInterfaceCode::COMMAND_REGISTER_OBSERVER),
        {ReplyField::END}}, // RegisterObserver
    {IpcDomain::HID_HOST,
        static_cast<uint32_t>(
            BluetoothHidHostInterfaceCode::COMMAND_DEREGISTER_OBSERVER),
        {ReplyField::END}}, // DeregisterObserver
    {IpcDomain::HID_HOST,
        static_cast<uint32_t>(
            BluetoothHidHostInterfaceCode::COMMAND_VCUN_PLUG),
        {ReplyField::INT32}}, // HidHostVCUnplug
    {IpcDomain::HID_HOST,
        static_cast<uint32_t>(
            BluetoothHidHostInterfaceCode::COMMAND_SEND_DATA),
        {ReplyField::END}}, // HidHostSendData
    {IpcDomain::HID_HOST,
        static_cast<uint32_t>(
            BluetoothHidHostInterfaceCode::COMMAND_SET_REPORT),
        {ReplyField::INT32}}, // HidHostSetReport
    {IpcDomain::HID_HOST,
        static_cast<uint32_t>(
            BluetoothHidHostInterfaceCode::COMMAND_GET_REPORT),
        {ReplyField::INT32}}, // HidHostGetReport
    {IpcDomain::HID_HOST,
        static_cast<uint32_t>(
            BluetoothHidHostInterfaceCode::COMMAND_SET_CONNECT_STRATEGY),
        {ReplyField::INT32}}, // SetConnectStrategy
    {IpcDomain::HID_HOST,
        static_cast<uint32_t>(
            BluetoothHidHostInterfaceCode::COMMAND_GET_CONNECT_STRATEGY),
        {ReplyField::INT32, ReplyField::INT32}}, // GetConnectStrategy
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_REGISTER_OBSERVER),
        {ReplyField::END}}, // RegisterObserver
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_DEREGISTER_OBSERVER),
        {ReplyField::END}}, // DeregisterObserver
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_ENABLE),
        {ReplyField::INT32}}, // EnableBt
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_DISABLE),
        {ReplyField::INT32}}, // DisableBt
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GETSTATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetBtState
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GETPROFILE),
        {ReplyField::REMOTE_OBJECT}}, // GetProfile
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GET_BLE),
        {ReplyField::REMOTE_OBJECT}}, // GetBleRemote
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_FACTORY_RESET),
        {ReplyField::INT32}}, // BluetoothFactoryReset
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_DISABLE_BLE),
        {ReplyField::INT32}}, // DisableBle
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_ENABLE_BLE),
        {ReplyField::INT32}}, // EnableBle
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GET_PROFILE_LIST),
        {ReplyField::UINT32_VECTOR}}, // GetProfileList
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GET_MAXNUM_CONNECTED_AUDIODEVICES),
        {ReplyField::INT32}}, // GetMaxNumConnectedAudioDevices
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GET_BT_STATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetBtConnectionState
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GET_BT_PROFILE_CONNSTATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetBtProfileConnState
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GET_LOCAL_DEVICE_CLASS),
        {ReplyField::INT32}}, // GetLocalDeviceClass
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_SET_LOCAL_DEVICE_CLASS),
        {ReplyField::BOOL}}, // SetLocalDeviceClass
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GET_LOCAL_ADDRESS),
        {ReplyField::INT32, ReplyField::STRING}}, // GetLocalAddress
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GET_LOCAL_NAME),
        {ReplyField::INT32, ReplyField::STRING}}, // GetLocalName
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_SET_LOCAL_NAME),
        {ReplyField::INT32}}, // SetLocalName
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GENERATE_LOCAL_OOB_DATA),
        {ReplyField::INT32}}, // GenerateLocalOobData
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GET_BT_SCAN_MODE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetBtScanMode
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_SET_BT_SCAN_MODE),
        {ReplyField::INT32}}, // SetBtScanMode
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GET_BONDABLE_MODE),
        {ReplyField::INT32}}, // GetBondableMode
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_SET_BONDABLE_MODE),
        {ReplyField::BOOL}}, // SetBondableMode
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_START_BT_DISCOVERY),
        {ReplyField::INT32}}, // StartBtDiscovery
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_CANCEL_BT_DISCOVERY),
        {ReplyField::INT32}}, // CancelBtDiscovery
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_IS_BT_DISCOVERING),
        {ReplyField::INT32, ReplyField::BOOL}}, // IsBtDiscovering
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GET_BT_DISCOVERY_END_MILLIS),
        {ReplyField::INT64}}, // GetBtDiscoveryEndMillis
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GET_PAIRED_DEVICES),
        {ReplyField::INT32, ReplyField::PARCEL_RAW_ADDRESS, ReplyField::INT32}}, // GetPairedDevices
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_REMOVE_PAIR),
        {ReplyField::INT32}}, // RemovePair
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_REMOVE_ALL_PAIRS),
        {ReplyField::BOOL}}, // RemoveAllPairs
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_REGISTER_REMOTE_DEVICE_OBSERVER),
        {ReplyField::END}}, // RegisterRemoteDeviceObserver
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_DEREGISTER_REMOTE_DEVICE_OBSERVER),
        {ReplyField::END}}, // DeregisterRemoteDeviceObserver
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::BT_GET_BLE_MAX_ADVERTISING_DATALENGTH),
        {ReplyField::INT32}}, // GetBleMaxAdvertisingDataLength
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_DEVICE_TYPE),
        {ReplyField::INT32}}, // GetDeviceType
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_PHONEBOOK_PERMISSION),
        {ReplyField::INT32}}, // GetPhonebookPermission
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::SET_PHONEBOOK_PERMISSION),
        {ReplyField::BOOL}}, // SetPhonebookPermission
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_MESSAGE_PERMISSION),
        {ReplyField::INT32}}, // GetMessagePermission
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::SET_MESSAGE_PERMISSION),
        {ReplyField::BOOL}}, // SetMessagePermission
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_POWER_MODE),
        {ReplyField::INT32}}, // GetPowerMode
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_DEVICE_NAME),
        {ReplyField::INT32, ReplyField::STRING}}, // GetDeviceName
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_DEVICE_ALIAS),
        {ReplyField::STRING}}, // GetDeviceAlias
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::SET_DEVICE_ALIAS),
        {ReplyField::INT32}}, // SetDeviceAlias
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_DEVICE_BATTERY_INFO),
        {ReplyField::INT32, ReplyField::PARCEL_BATTERY_INFO}}, // GetRemoteDeviceBatteryInfo
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::SET_DEVICE_BATTERY_INFO),
        {ReplyField::INT32}}, // SetRemoteDeviceBatteryInfo
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::GET_PAIR_STATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetPairState
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::START_PAIR),
        {ReplyField::INT32}}, // StartPair
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::CANCEL_PAIRING),
        {ReplyField::INT32}}, // CancelPairing
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::IS_BONDED_FROM_LOCAL),
        {ReplyField::BOOL}}, // IsBondedFromLocal
    {IpcDomain::HOST,
        static_cast<uint32_t>(
            BluetoothHostInterfaceCode::IS_ACL_CONNECTED),
        {ReplyField::BOOL}}, // IsAclConnected
};
inline constexpr size_t IPC_REPLY_TABLE_PART3_SIZE =
    sizeof(IPC_REPLY_TABLE_PART3) / sizeof(IPC_REPLY_TABLE_PART3[0]);
} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS

#endif // TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_PART3_H
