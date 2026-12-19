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


#ifndef TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_PART2_H
#define TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_PART2_H

#include "ipc_proxy_reply_shapes_types.h"

#include "bluetooth_service_ipc_interface_code.h"
#include "bluetooth_service_profile_interface_code.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {
inline constexpr ReplyEntry IPC_REPLY_TABLE_PART2[] = {
    {IpcDomain::BLE_ADVERTISER,
        static_cast<uint32_t>(
            BluetoothBleAdvertiserInterfaceCode::BLE_REGISTER_BLE_ADVERTISER_CALLBACK),
        {ReplyField::END}}, // RegisterBleAdvertiserCallback
    {IpcDomain::BLE_ADVERTISER,
        static_cast<uint32_t>(
            BluetoothBleAdvertiserInterfaceCode::BLE_DE_REGISTER_BLE_ADVERTISER_CALLBACK),
        {ReplyField::END}}, // DeregisterBleAdvertiserCallback
    {IpcDomain::BLE_ADVERTISER,
        static_cast<uint32_t>(
            BluetoothBleAdvertiserInterfaceCode::BLE_START_ADVERTISING),
        {ReplyField::INT32}}, // StartAdvertising
    {IpcDomain::BLE_ADVERTISER,
        static_cast<uint32_t>(
            BluetoothBleAdvertiserInterfaceCode::BLE_STOP_ADVERTISING),
        {ReplyField::INT32}}, // StopAdvertising
    {IpcDomain::BLE_ADVERTISER,
        static_cast<uint32_t>(
            BluetoothBleAdvertiserInterfaceCode::BLE_CLOSE),
        {ReplyField::END}}, // Close
    {IpcDomain::BLE_ADVERTISER,
        static_cast<uint32_t>(
            BluetoothBleAdvertiserInterfaceCode::BLE_GET_ADVERTISER_HANDLE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetAdvertiserHandle
    {IpcDomain::BLE_ADVERTISER,
        static_cast<uint32_t>(
            BluetoothBleAdvertiserInterfaceCode::BLE_SET_ADVERTISING_DATA),
        {ReplyField::END}}, // SetAdvertisingData
    {IpcDomain::BLE_ADVERTISER,
        static_cast<uint32_t>(
            BluetoothBleAdvertiserInterfaceCode::BLE_ENABLE_ADVERTISING),
        {ReplyField::INT32}}, // EnableAdvertising
    {IpcDomain::BLE_ADVERTISER,
        static_cast<uint32_t>(
            BluetoothBleAdvertiserInterfaceCode::BLE_DISABLE_ADVERTISING),
        {ReplyField::INT32}}, // DisableAdvertising
    {IpcDomain::BLE_ADVERTISER,
        static_cast<uint32_t>(
            BluetoothBleAdvertiserInterfaceCode::BLE_CHANGE_ADVERTISING_PARAMS),
        {ReplyField::END}}, // ChangeAdvertisingParams
    {IpcDomain::BLE_ADVERTISER,
        static_cast<uint32_t>(
            BluetoothBleAdvertiserInterfaceCode::BLE_GET_ADVPOWER_FOR_RANGING),
        {ReplyField::INT32, ReplyField::INT32}}, // GetAdvPowerForRangingBusiness
    {IpcDomain::BLE_ADVERTISER,
        static_cast<uint32_t>(
            BluetoothBleAdvertiserInterfaceCode::BLE_RESTORE_RANGING_ANT_SWITCH),
        {ReplyField::INT32}}, // BleRestoreRangingAntSwitch
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_REGISTER_BLE_CENTRAL_MANAGER_CALLBACK),
        {ReplyField::INT32}}, // RegisterBleCentralManagerCallback
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_DE_REGISTER_BLE_CENTRAL_MANAGER_CALLBACK),
        {ReplyField::END}}, // DeregisterBleCentralManagerCallback
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_START_SCAN),
        {ReplyField::INT32}}, // StartScan
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_STOP_SCAN),
        {ReplyField::INT32}}, // StopScan
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_REMOVE_SCAN_FILTER),
        {ReplyField::END}}, // RemoveScanFilter
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_FREEZE_BY_RSS),
        {ReplyField::END}}, // FreezeByRss
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_RESET_ALL_PROXY),
        {ReplyField::END}}, // ResetAllProxy
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_SET_LPDEVICE_ADV_PARAM),
        {ReplyField::INT32}}, // SetLpDeviceAdvParam
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_SET_SCAN_REPORT_CHANNEL_TO_LPDEVICE),
        {ReplyField::INT32}}, // SetScanReportChannelToLpDevice
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_ENABLE_SYNC_DATA_TO_LPDEVICE),
        {ReplyField::INT32}}, // EnableSyncDataToLpDevice
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_DISABLE_SYNC_DATA_TO_LPDEVICE),
        {ReplyField::INT32}}, // DisableSyncDataToLpDevice
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_SEND_PARAMS_TO_LPDEVICE),
        {ReplyField::INT32}}, // SendParamsToLpDevice
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_IS_LPDEVICE_AVAILABLE),
        {ReplyField::BOOL}}, // IsLpDeviceAvailable
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_SET_LPDEVICE_PARAM),
        {ReplyField::INT32}}, // SetLpDeviceParam
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_REMOVE_LPDEVICE_PARAM),
        {ReplyField::INT32}}, // RemoveLpDeviceParam
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_CHANGE_SCAN_PARAM),
        {ReplyField::INT32}}, // ChangeScanParams
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_IS_VALID_SCANNERID),
        {ReplyField::BOOL}}, // IsValidScannerId
    {IpcDomain::BLE_CENTRAL,
        static_cast<uint32_t>(
            BluetoothBleCentralManagerInterfaceCode::BLE_FLUSH_BATCH_SCAN_RESULTS),
        {ReplyField::INT32}}, // FlushBatchScanResults
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_REGISTER_APP),
        {ReplyField::INT32, ReplyField::INT32}}, // RegisterApplication
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_DEREGISTER_APP),
        {ReplyField::INT32}}, // DeregisterApplication
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_CONNECT),
        {ReplyField::INT32}}, // Connect
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_DIS_CONNECT),
        {ReplyField::INT32}}, // Disconnect
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_DISCOVERY_SERVICES),
        {ReplyField::INT32}}, // DiscoveryServices
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_READ_CHARACTERISTIC),
        {ReplyField::INT32}}, // ReadCharacteristic
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_WRITE_CHARACTERISTIC),
        {ReplyField::INT32}}, // WriteCharacteristic
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_SIGNED_WRITE_CHARACTERISTIC),
        {ReplyField::INT32}}, // SignedWriteCharacteristic
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_READ_DESCRIPTOR),
        {ReplyField::INT32}}, // ReadDescriptor
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_WRITE_DESCRIPTOR),
        {ReplyField::INT32}}, // WriteDescriptor
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_REQUEST_EXCHANGE_MTU),
        {ReplyField::INT32}}, // RequestExchangeMtu
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_GET_ALL_DEVICE),
        {ReplyField::INT32, ReplyField::PARCEL_GATT_DEVICE}}, // GetAllDevice
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_REQUEST_CONNECTION_PRIORITY),
        {ReplyField::INT32}}, // RequestConnectionPriority
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_GET_SERVICES),
        {ReplyField::INT32, ReplyField::INT32, ReplyField::PARCEL_GATT_SERVICE}}, // GetServices
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_REQUEST_FASTEST_CONNECTION),
        {ReplyField::INT32}}, // RequestFastestConn
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_READ_REMOTE_RSSI_VALUE),
        {ReplyField::INT32}}, // ReadRemoteRssiValue
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_REQUEST_NOTIFICATION),
        {ReplyField::INT32}}, // RequestNotification
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_GET_CONNECTED_STATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetConnectedState
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_SET_PHY),
        {ReplyField::INT32}}, // SetPhy
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_READ_PHY),
        {ReplyField::INT32}}, // ReadPhy
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_READ_CHARACTERISTIC_BY_UUID),
        {ReplyField::INT32}}, // ReadCharacteristicByUuid
    {IpcDomain::GATT_CLIENT,
        static_cast<uint32_t>(
            BluetoothGattClientInterfaceCode::BT_GATT_CLIENT_REFRESH_SERVICES),
        {ReplyField::INT32}}, // RefreshServices
    {IpcDomain::GATT_SERVER,
        static_cast<uint32_t>(
            BluetoothGattServerInterfaceCode::GATT_SERVER_CLEAR_SERVICES),
        {ReplyField::INT32}}, // ClearServices
    {IpcDomain::GATT_SERVER,
        static_cast<uint32_t>(
            BluetoothGattServerInterfaceCode::GATT_SERVER_ADD_SERVICE),
        {ReplyField::INT32}}, // AddService
    {IpcDomain::GATT_SERVER,
        static_cast<uint32_t>(
            BluetoothGattServerInterfaceCode::GATT_SERVER_REGISTER),
        {ReplyField::INT32}}, // RegisterApplication
    {IpcDomain::GATT_SERVER,
        static_cast<uint32_t>(
            BluetoothGattServerInterfaceCode::GATT_SERVER_DEREGISTER),
        {ReplyField::INT32}}, // DeregisterApplication
    {IpcDomain::GATT_SERVER,
        static_cast<uint32_t>(
            BluetoothGattServerInterfaceCode::GATT_SERVER_CANCEL_CONNECTION),
        {ReplyField::INT32}}, // CancelConnection
    {IpcDomain::GATT_SERVER,
        static_cast<uint32_t>(
            BluetoothGattServerInterfaceCode::GATT_SERVER_NOTIFY_CLIENT),
        {ReplyField::INT32}}, // NotifyClient
    {IpcDomain::GATT_SERVER,
        static_cast<uint32_t>(
            BluetoothGattServerInterfaceCode::GATT_SERVER_REMOVE_SERVICE),
        {ReplyField::INT32}}, // RemoveService
    {IpcDomain::GATT_SERVER,
        static_cast<uint32_t>(
            BluetoothGattServerInterfaceCode::GATT_SERVER_RESPOND_CHARACTERISTIC_READ),
        {ReplyField::INT32}}, // RespondCharacteristicRead
    {IpcDomain::GATT_SERVER,
        static_cast<uint32_t>(
            BluetoothGattServerInterfaceCode::GATT_SERVER_RESPOND_CHARACTERISTIC_WRITE),
        {ReplyField::INT32}}, // RespondCharacteristicWrite
    {IpcDomain::GATT_SERVER,
        static_cast<uint32_t>(
            BluetoothGattServerInterfaceCode::GATT_SERVER_RESPOND_DESCRIPTOR_READ),
        {ReplyField::INT32}}, // RespondDescriptorRead
    {IpcDomain::GATT_SERVER,
        static_cast<uint32_t>(
            BluetoothGattServerInterfaceCode::GATT_SERVER_RESPOND_DESCRIPTOR_WRITE),
        {ReplyField::INT32}}, // RespondDescriptorWrite
    {IpcDomain::GATT_SERVER,
        static_cast<uint32_t>(
            BluetoothGattServerInterfaceCode::GATT_SERVER_CONNECT),
        {ReplyField::INT32}}, // Connect
    {IpcDomain::GATT_SERVER,
        static_cast<uint32_t>(
            BluetoothGattServerInterfaceCode::GATT_SERVER_GET_CONNECTED_STATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetConnectedState
    {IpcDomain::GATT_SERVER,
        static_cast<uint32_t>(
            BluetoothGattServerInterfaceCode::GATT_SERVER_SET_PHY),
        {ReplyField::INT32}}, // SetPhy
    {IpcDomain::GATT_SERVER,
        static_cast<uint32_t>(
            BluetoothGattServerInterfaceCode::GATT_SERVER_READ_PHY),
        {ReplyField::INT32}}, // ReadPhy
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_GET_CONNECT_DEVICES),
        {ReplyField::UINT32, ReplyField::PARCEL_RAW_ADDRESS}}, // GetConnectDevices
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_GET_DEVICES_BY_STATES),
        {ReplyField::UINT32, ReplyField::PARCEL_RAW_ADDRESS}}, // GetDevicesByStates
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_GET_DEVICE_STATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetDeviceState
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_CONNECT),
        {ReplyField::INT32}}, // Connect
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_DISCONNECT),
        {ReplyField::INT32}}, // Disconnect
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_GET_SCO_STATE),
        {ReplyField::INT32}}, // GetScoState
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_CONNECT_SCO),
        {ReplyField::BOOL}}, // ConnectSco
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_DISCONNECT_SCO),
        {ReplyField::BOOL}}, // DisconnectSco
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_PHONE_STATE_CHANGED),
        {ReplyField::END}}, // PhoneStateChanged
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_CLCC_RESPONSE),
        {ReplyField::END}}, // ClccResponse
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_OPEN_VOICE_RECOGNITION),
        {ReplyField::BOOL}}, // OpenVoiceRecognition
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_CLOSE_VOICE_RECOGNITION),
        {ReplyField::BOOL}}, // CloseVoiceRecognition
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_SET_ACTIVE_DEVICE),
        {ReplyField::BOOL}}, // SetActiveDevice
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_INTO_MOCK),
        {ReplyField::BOOL}}, // IntoMock
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_SEND_NO_CARRIER),
        {ReplyField::BOOL}}, // SendNoCarrier
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_GET_ACTIVE_DEVICE),
        {ReplyField::STRING}}, // GetActiveDevice
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_REGISTER_OBSERVER),
        {ReplyField::END}}, // RegisterObserver
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_DEREGISTER_OBSERVER),
        {ReplyField::END}}, // DeregisterObserver
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_SET_CONNECT_STRATEGY),
        {ReplyField::INT32}}, // SetConnectStrategy
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_GET_CONNECT_STRATEGY),
        {ReplyField::INT32, ReplyField::INT32}}, // GetConnectStrategy
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_CONNECT_SCO_EX),
        {ReplyField::INT32}}, // ConnectSco
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_DISCONNECT_SCO_EX),
        {ReplyField::INT32}}, // DisconnectSco
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_IS_IN_BAND_RINGING_ENABLE),
        {ReplyField::INT32, ReplyField::BOOL}}, // IsInbandRingingEnabled
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_CALL_DETAILS_CHANGED),
        {ReplyField::END}}, // CallDetailsChanged
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_IS_HFP_FEATURE_SUPPORTED),
        {ReplyField::INT32, ReplyField::BOOL}}, // IsHfpFeatureSupported
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_CALL_LOG),
        {ReplyField::END}}, // EnableBtCallLog
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_GET_VIRTUALDEVICE_LIST),
        {ReplyField::INT32, ReplyField::STRING}}, // GetVirtualDeviceList
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_UPDATE_VIRTUALDEVICE),
        {ReplyField::END}}, // UpdateVirtualDevice
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_GET_CALLTYPE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetCurrentCallType
    {IpcDomain::HFP_AG,
        static_cast<uint32_t>(
            BluetoothHfpAgInterfaceCode::BT_HFP_AG_IS_AUDIO_CONNECTED),
        {ReplyField::INT32, ReplyField::BOOL}}, // IsAudioConnected
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_CONNECT_SCO),
        {ReplyField::BOOL}}, // ConnectSco
    {IpcDomain::HFP_HF,
        static_cast<uint32_t>(
            BluetoothHfpHfInterfaceCode::BT_HFP_HF_DISCONNECT_SCO),
        {ReplyField::BOOL}}, // DisconnectSco
};
inline constexpr size_t IPC_REPLY_TABLE_PART2_SIZE =
    sizeof(IPC_REPLY_TABLE_PART2) / sizeof(IPC_REPLY_TABLE_PART2[0]);
} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS

#endif // TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_PART2_H
