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

#ifndef TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_H
#define TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_H

#include <cstddef>
#include <cstdint>

#include "bluetooth_service_ipc_interface_code.h"
#include "bluetooth_service_profile_interface_code.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {
// Longest reply-read sequence found in the proxy layer; +1 keeps the END sentinel.
inline constexpr uint8_t IPC_REPLY_SHAPE_MAX_FIELDS = 4 + 1;

inline constexpr size_t IPC_DOMAIN_COUNT = 19;

// One domain per proxy that owns an IPC code namespace.
enum class IpcDomain : uint8_t {
    A2DP_SINK,
    A2DP_SRC,
    AUDIO_MANAGER,
    AVRCP_CT,
    AVRCP_TG,
    BLE_ADVERTISER,
    BLE_CENTRAL,
    GATT_CLIENT,
    GATT_SERVER,
    HFP_AG,
    HFP_HF,
    HID_DEVICE,
    HID_HOST,
    HOST,
    MAP_MSE,
    OPP,
    PAN,
    PBAP_PSE,
    SOCKET,
};

// Field kinds mirror the reply.ReadXxx calls found in frameworks/inner/ipc/src/*_proxy.cpp.
enum class ReplyField : uint8_t {
    END,
    BOOL,
    FILE_DESCRIPTOR,
    INT32,
    INT64,
    PARCEL_A2DP_CODEC_INFO,
    PARCEL_A2DP_CODEC_STATUS,
    PARCEL_A2DP_OFFLOAD_CODEC_STATUS,
    PARCEL_BATTERY_INFO,
    PARCEL_GATT_DEVICE,
    PARCEL_GATT_SERVICE,
    PARCEL_HFP_HF_CALL,
    PARCEL_OPP_TRANSFER_INFO,
    PARCEL_RAW_ADDRESS,
    PARCEL_REMOTE_DEVICE_INFO,
    REMOTE_OBJECT,
    STRING,
    UINT32,
    UINT32_VECTOR,
    UINT64,
    UINT8,
};

struct ReplyEntry {
    IpcDomain domain;
    uint32_t code;
    ReplyField fields[IPC_REPLY_SHAPE_MAX_FIELDS];
};

// Generated from the proxy sources by material/generate_reply_table.py; one entry per unique (domain, code).
inline constexpr ReplyEntry IPC_REPLY_TABLE[] = {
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
inline constexpr size_t IPC_REPLY_TABLE_SIZE = sizeof(IPC_REPLY_TABLE) / sizeof(IPC_REPLY_TABLE[0]);
} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS

#endif // TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_H
