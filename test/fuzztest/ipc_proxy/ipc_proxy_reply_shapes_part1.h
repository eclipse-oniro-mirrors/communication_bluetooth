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


#ifndef TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_PART1_H
#define TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_PART1_H

#include "ipc_proxy_reply_shapes_types.h"

#include "bluetooth_service_ipc_interface_code.h"
#include "bluetooth_service_profile_interface_code.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {
inline constexpr ReplyEntry IPC_REPLY_TABLE_PART1[] = {
    {IpcDomain::A2DP_SINK,
        static_cast<uint32_t>(
            BluetoothA2dpSinkInterfaceCode::BT_A2DP_SINK_CONNECT),
        {ReplyField::INT32}}, // Connect
    {IpcDomain::A2DP_SINK,
        static_cast<uint32_t>(
            BluetoothA2dpSinkInterfaceCode::BT_A2DP_SINK_DISCONNECT),
        {ReplyField::INT32}}, // Disconnect
    {IpcDomain::A2DP_SINK,
        static_cast<uint32_t>(
            BluetoothA2dpSinkInterfaceCode::BT_A2DP_SINK_REGISTER_OBSERVER),
        {ReplyField::END}}, // RegisterObserver
    {IpcDomain::A2DP_SINK,
        static_cast<uint32_t>(
            BluetoothA2dpSinkInterfaceCode::BT_A2DP_SINK_DEREGISTER_OBSERVER),
        {ReplyField::END}}, // DeregisterObserver
    {IpcDomain::A2DP_SINK,
        static_cast<uint32_t>(
            BluetoothA2dpSinkInterfaceCode::BT_A2DP_SINK_GET_DEVICE_BY_STATES),
        {ReplyField::INT32, ReplyField::STRING}}, // GetDevicesByStates
    {IpcDomain::A2DP_SINK,
        static_cast<uint32_t>(
            BluetoothA2dpSinkInterfaceCode::BT_A2DP_SINK_GET_DEVICE_STATE),
        {ReplyField::INT32}}, // GetDeviceState
    {IpcDomain::A2DP_SINK,
        static_cast<uint32_t>(
            BluetoothA2dpSinkInterfaceCode::BT_A2DP_SINK_GET_PLAYING_STATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetPlayingState
    {IpcDomain::A2DP_SINK,
        static_cast<uint32_t>(
            BluetoothA2dpSinkInterfaceCode::BT_A2DP_SINK_SET_CONNECT_STRATEGY),
        {ReplyField::INT32}}, // SetConnectStrategy
    {IpcDomain::A2DP_SINK,
        static_cast<uint32_t>(
            BluetoothA2dpSinkInterfaceCode::BT_A2DP_SINK_GET_CONNECT_STRATEGY),
        {ReplyField::INT32}}, // GetConnectStrategy
    {IpcDomain::A2DP_SINK,
        static_cast<uint32_t>(
            BluetoothA2dpSinkInterfaceCode::BT_A2DP_SINK_SEND_DELAY),
        {ReplyField::INT32}}, // SendDelay
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_CONNECT),
        {ReplyField::INT32}}, // Connect
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_DISCONNECT),
        {ReplyField::INT32}}, // Disconnect
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_REGISTER_OBSERVER),
        {ReplyField::END}}, // RegisterObserver
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_DEREGISTER_OBSERVER),
        {ReplyField::END}}, // DeregisterObserver
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_GET_DEVICE_BY_STATES),
        {ReplyField::INT32, ReplyField::INT32, ReplyField::STRING}}, // GetDevicesByStates
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_GET_DEVICE_STATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetDeviceState
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_GET_PLAYING_STATE),
        {ReplyField::INT32, ReplyField::INT32}}, // GetPlayingState
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_SET_CONNECT_STRATEGY),
        {ReplyField::INT32}}, // SetConnectStrategy
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_GET_CONNECT_STRATEGY),
        {ReplyField::INT32, ReplyField::INT32}}, // GetConnectStrategy
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_SET_ACTIVE_SINK_DEVICE),
        {ReplyField::INT32}}, // SetActiveSinkDevice
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_GET_ACTIVE_SINK_DEVICE),
        {ReplyField::STRING}}, // GetActiveSinkDevice
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_GET_CODEC_STATUS),
        {ReplyField::PARCEL_A2DP_CODEC_STATUS}}, // GetCodecStatus
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_SET_CODEC_PREFERENCE),
        {ReplyField::INT32}}, // SetCodecPreference
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_SWITCH_OPTIONAL_CODECS),
        {ReplyField::END}}, // SwitchOptionalCodecs
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_GET_OPTIONAL_CODECS_SUPPORT_STATE),
        {ReplyField::INT32}}, // GetOptionalCodecsSupportState
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_START_PLAYING),
        {ReplyField::INT32}}, // StartPlaying
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_SUSPEND_PLAYING),
        {ReplyField::INT32}}, // SuspendPlaying
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_STOP_PLAYING),
        {ReplyField::INT32}}, // StopPlaying
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_WRITE_FRAME),
        {ReplyField::INT32}}, // WriteFrame
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_GET_RENDER_POSITION),
        {ReplyField::INT32, ReplyField::UINT32, ReplyField::UINT64, ReplyField::UINT32}}, // GetRenderPosition
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_GET_CODEC_PREFERENCE),
        {ReplyField::INT32, ReplyField::PARCEL_A2DP_CODEC_INFO}}, // GetCodecPreference
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_OFFLOAD_START_PLAYING),
        {ReplyField::END}}, // OffloadStartPlaying
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_OFFLOAD_STOP_PLAYING),
        {ReplyField::END}}, // OffloadStopPlaying
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_OFFLOAD_SESSION_REQUEST),
        {ReplyField::INT32}}, // A2dpOffloadSessionPathRequest
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_OFFLOAD_GET_CODEC_STATUS),
        {ReplyField::PARCEL_A2DP_OFFLOAD_CODEC_STATUS}}, // GetOffloadCodecStatus
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_ENABLE_AUTO_PLAY),
        {ReplyField::INT32}}, // EnableAutoPlay
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_DISABLE_AUTO_PLAY),
        {ReplyField::INT32}}, // DisableAutoPlay
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_GET_AUTO_PLAY_DISABLED_DURATION),
        {ReplyField::INT32, ReplyField::INT32}}, // GetAutoPlayDisabledDuration
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_SET_VIRTUAL_DEVICE),
        {ReplyField::END}}, // UpdateVirtualDevice
    {IpcDomain::A2DP_SRC,
        static_cast<uint32_t>(
            BluetoothA2dpSrcInterfaceCode::BT_A2DP_SRC_GET_VIRTUALDEVICE_LIST),
        {ReplyField::INT32, ReplyField::STRING}}, // GetVirtualDeviceList
    {IpcDomain::AUDIO_MANAGER,
        static_cast<uint32_t>(
            BluetoothAudioManagerInterfaceCode::WEAR_DETECTION_ENABLE),
        {ReplyField::INT32}}, // WEAR_DETECTION_ENABLE
    {IpcDomain::AUDIO_MANAGER,
        static_cast<uint32_t>(
            BluetoothAudioManagerInterfaceCode::WEAR_DETECTION_DISABLE),
        {ReplyField::INT32}}, // SetWearDetection
    {IpcDomain::AUDIO_MANAGER,
        static_cast<uint32_t>(
            BluetoothAudioManagerInterfaceCode::IS_WEAR_DETECTION_ENABLED),
        {ReplyField::INT32, ReplyField::INT32}}, // GetWearDetectionState
    {IpcDomain::AUDIO_MANAGER,
        static_cast<uint32_t>(
            BluetoothAudioManagerInterfaceCode::BT_IS_WEAR_DETECTION_SUPPORTED),
        {ReplyField::BOOL, ReplyField::INT32}}, // IsWearDetectionSupported
    {IpcDomain::AUDIO_MANAGER,
        static_cast<uint32_t>(
            BluetoothAudioManagerInterfaceCode::BT_SEND_DEVICE_SELECTION),
        {ReplyField::INT32}}, // SendDeviceSelection
    {IpcDomain::AUDIO_MANAGER,
        static_cast<uint32_t>(
            BluetoothAudioManagerInterfaceCode::IS_DEVICE_WEARING),
        {ReplyField::INT32}}, // IsDeviceWearing
    {IpcDomain::AUDIO_MANAGER,
        static_cast<uint32_t>(
            BluetoothAudioManagerInterfaceCode::BT_GET_PROFILE_STATUS),
        {ReplyField::INT32, ReplyField::UINT8, ReplyField::UINT8}}, // GetProfileStatus
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_REGISTER_OBSERVER),
        {ReplyField::END}}, // RegisterObserver
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_UNREGISTER_OBSERVER),
        {ReplyField::END}}, // UnregisterObserver
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_CONNECTED_DEVICES),
        {ReplyField::INT32, ReplyField::STRING}}, // GetConnectedDevices
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_DEVICES_BY_STATES),
        {ReplyField::INT32, ReplyField::STRING}}, // GetDevicesByStates
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_DEVICE_STATE),
        {ReplyField::INT32}}, // GetDeviceState
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_CONNECT),
        {ReplyField::INT32}}, // Connect
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_DISCONNECT),
        {ReplyField::INT32}}, // Disconnect
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_PRESS_BUTTON),
        {ReplyField::INT32}}, // PressButton
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_RELEASE_BUTTON),
        {ReplyField::INT32}}, // ReleaseButton
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_UNIT_INFO),
        {ReplyField::INT32}}, // GetUnitInfo
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_SUB_UNIT_INFO),
        {ReplyField::INT32}}, // GetSubUnitInfo
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_SUPPORTED_COMPANIES),
        {ReplyField::INT32}}, // GetSupportedCompanies
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_SUPPORTED_EVENTS),
        {ReplyField::INT32}}, // GetSupportedEvents
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_PLAYER_APP_SETTING_ATTRIBUTES),
        {ReplyField::INT32}}, // GetPlayerAppSettingAttributes
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_PLAYER_APP_SETTING_VALUES),
        {ReplyField::INT32}}, // GetPlayerAppSettingValues
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_PLAYER_APP_SETTING_CURRENT_VALUE),
        {ReplyField::INT32}}, // GetPlayerAppSettingCurrentValue
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_SET_PLAYER_APP_SETTING_CURRENT_VALUE),
        {ReplyField::INT32}}, // SetPlayerAppSettingCurrentValue
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_PLAYER_APP_SETTING_ATTRIBUTE_TEXT),
        {ReplyField::INT32}}, // GetPlayerAppSettingAttributeText
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_PLAYER_APP_SETTING_VALUES_TEXT),
        {ReplyField::INT32}}, // GetPlayerAppSettingValueText
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_ELEMENT_ATTRIBUTES),
        {ReplyField::INT32}}, // GetElementAttributes
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_PLAYER_STATUS),
        {ReplyField::INT32}}, // GetPlayStatus
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_PLAY_ITEM),
        {ReplyField::INT32}}, // PlayItem
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_FOLDER_ITEMS),
        {ReplyField::INT32}}, // GetFolderItems
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_TOTAL_NUMBER_OF_ITEMS),
        {ReplyField::INT32}}, // GetTotalNumberOfItems
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_SET_ABSOLUTE_VOLUME),
        {ReplyField::INT32}}, // SetAbsoluteVolume
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_ENABLE_NOTIFICATION),
        {ReplyField::INT32}}, // EnableNotification
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_DISABLE_NOTIFICATION),
        {ReplyField::INT32}}, // DisableNotification
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_GET_ITEM_ATTRIBUTES),
        {ReplyField::INT32}}, // GetItemAttributes
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_SET_BROWSERED_PLAYER),
        {ReplyField::INT32}}, // SetBrowsedPlayer
    {IpcDomain::AVRCP_CT,
        static_cast<uint32_t>(
            BluetoothAvrcpCtInterfaceCode::AVRCP_CT_MEDIA_PLAYER_LIST),
        {ReplyField::INT32}}, // GetMeidaPlayerList
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_REGISTER_OBSERVER),
        {ReplyField::END}}, // RegisterObserver
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_UNREGISTER_OBSERVER),
        {ReplyField::END}}, // UnregisterObserver
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_SET_ACTIVE_DEVICE),
        {ReplyField::END}}, // SetActiveDevice
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_CONNECT),
        {ReplyField::INT32}}, // Connect
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_DISCONNECT),
        {ReplyField::INT32}}, // Disconnect
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_GET_CONNECTED_DEVICES),
        {ReplyField::INT32, ReplyField::PARCEL_RAW_ADDRESS}}, // GetConnectedDevices
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_GET_DEVICES_BY_STATES),
        {ReplyField::INT32, ReplyField::PARCEL_RAW_ADDRESS}}, // GetDevicesByStates
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_GET_DEVICE_STATE),
        {ReplyField::INT32}}, // GetDeviceState
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_NOTIFY_PLAYBACK_STATUS_CHANGED),
        {ReplyField::END}}, // NotifyPlaybackStatusChanged
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_NOTIFY_TRACK_CHANGED),
        {ReplyField::END}}, // NotifyTrackChanged
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_NOTIFY_TRACK_REACHED_END),
        {ReplyField::END}}, // NotifyTrackReachedEnd
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_NOTIFY_TRACK_REACHED_START),
        {ReplyField::END}}, // NotifyTrackReachedStart
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_NOTIFY_PLAYBACK_POS_CHANGED),
        {ReplyField::END}}, // NotifyPlaybackPosChanged
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_NOTIFY_PLAYER_APP_SETTING_CHANGED),
        {ReplyField::END}}, // NotifyPlayerAppSettingChanged
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_NOTIFY_NOWPLAYING_CONTENT_CHANGED),
        {ReplyField::END}}, // NotifyNowPlayingContentChanged
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_NOTIFY_AVAILABLE_PLAYERS_CHANGED),
        {ReplyField::END}}, // NotifyAvailablePlayersChanged
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_NOTIFY_ADDRESSED_PLAYER_CHANGED),
        {ReplyField::END}}, // NotifyAddressedPlayerChanged
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_NOTIFY_UID_CHANGED),
        {ReplyField::END}}, // NotifyUidChanged
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_NOTIFY_VOLUME_CHANGED),
        {ReplyField::END}}, // NotifyVolumeChanged
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_SET_DEVICE_ABSOLUTE_VOLUME),
        {ReplyField::INT32}}, // SetDeviceAbsoluteVolume
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_SET_DEVICE_ABS_VOLUME_ABILITY),
        {ReplyField::INT32}}, // SetDeviceAbsVolumeAbility
    {IpcDomain::AVRCP_TG,
        static_cast<uint32_t>(
            BluetoothAvrcpTgInterfaceCode::BT_AVRCP_TG_GET_DEVICE_ABS_VOLUME_ABILITY),
        {ReplyField::INT32, ReplyField::INT32}}, // GetDeviceAbsVolumeAbility
};
inline constexpr size_t IPC_REPLY_TABLE_PART1_SIZE =
    sizeof(IPC_REPLY_TABLE_PART1) / sizeof(IPC_REPLY_TABLE_PART1[0]);
} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS

#endif // TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_PART1_H
