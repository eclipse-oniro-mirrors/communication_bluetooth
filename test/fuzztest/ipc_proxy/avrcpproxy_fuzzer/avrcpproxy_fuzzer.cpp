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

#include "avrcpproxy_fuzzer.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "bluetooth_avrcp_ct_observer_stub.h"
#include "bluetooth_avrcp_ct_proxy.h"
#include "bluetooth_avrcp_meItem.h"
#include "bluetooth_avrcp_mpItem.h"
#include "bluetooth_avrcp_tg_observer_stub.h"
#include "bluetooth_avrcp_tg_proxy.h"
#include "bluetooth_raw_address.h"
#include "bluetooth_service_profile_interface_code.h"
#include "raw_address.h"
#include "../ipc_proxy_fuzz_utils.h"
#include "../../bt_utils/fuzztest_utils.h"
#include "fuzzer/FuzzedDataProvider.h"

namespace OHOS {
namespace Bluetooth {
namespace {
// Codes the product CT observer stub registers in its constructor (bluetooth_avrcp_ct_observer_stub.cpp).
constexpr uint32_t AVRCP_CT_OBSERVER_CODES[] = {
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_CONNECTION_STATE_CHANGED),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_PRESS_BUTTON),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_RELEASE_BUTTON),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_SET_BROWSED_PLAYER),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_GET_CAPABILITIES),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_GET_PLAYER_APP_SETTING_ATTRIBUTES),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_GET_PLAYER_APP_SETTING_VALUES),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_GET_PLAYER_APP_SETTING_CURRENT_VALUE),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_SET_PLAYER_APP_SETTING_CURRENT_VALUE),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_GET_PLAYER_APP_SETTING_ATTRIBUTE_TEXT),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_GET_PLAYER_APP_SETTING_VALUE_TEXT),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_ELEMENT_ATTRIBUTRES),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_GET_PLAY_STATUS),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_PLAY_ITEM),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_GET_TOTAL_NUMBER_OF_ITEMS),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_GET_ITEM_ATTRIBUTES),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_SET_ABSOLUTE_VOLUME),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_PLAYBACK_STATUS_CHANGED),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_TRACK_CHANGED),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_TRACK_REACHED_END),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_TRACK_REACHED_START),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_PLAYBACK_POS_CHANGED),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_PLAY_APP_SETTING_CHANGED),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_NOW_PLAYING_CONTENT_CHANGED),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_AVAILABLE_PLAYER_CHANGED),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_ADDRESSED_PLAYER_CHANGED),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_UID_CHANGED),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_VOLUME_CHANGED),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_GET_MEDIA_PLAYERS),
    static_cast<uint32_t>(BluetoothAvrcpCtObserverInterfaceCode::AVRCP_CT_GET_FOLDER_ITEMS),
};
// The product TG observer stub registers only the connection state callback.
constexpr uint32_t AVRCP_TG_OBSERVER_CODES[] = {
    static_cast<uint32_t>(BluetoothAvrcpTgObserverInterfaceCode::BT_AVRCP_TG_OBSERVER_CONNECTION_STATE_CHANGED),
};
constexpr size_t AVRCP_CT_OBSERVER_CODE_COUNT =
    sizeof(AVRCP_CT_OBSERVER_CODES) / sizeof(AVRCP_CT_OBSERVER_CODES[0]);
constexpr size_t AVRCP_TG_OBSERVER_CODE_COUNT =
    sizeof(AVRCP_TG_OBSERVER_CODES) / sizeof(AVRCP_TG_OBSERVER_CODES[0]);

// Element/attribute array tiers: empty, single element, stub-side maximum, one past the stub-side maximum.
constexpr size_t AVRCP_ARRAY_EMPTY_LEN = 0;
constexpr size_t AVRCP_ARRAY_SINGLE_LEN = 1;
constexpr size_t AVRCP_ARRAY_MAX_LEN = 0xFF;
constexpr size_t AVRCP_ARRAY_OVERFLOW_LEN = 0x100;
constexpr uint32_t AVRCP_TIER_EMPTY = 0;
constexpr uint32_t AVRCP_TIER_SINGLE = 1;
constexpr uint32_t AVRCP_TIER_MAX = 2;
constexpr uint32_t AVRCP_TIER_OVERFLOW = 3;
constexpr int32_t AVRCP_DEFAULT_INT = 0;
constexpr int64_t AVRCP_DEFAULT_LONG = 0;

// Empty interface implementations: the proxies only forward AsObject() over IPC; callbacks never fire here.
class AvrcpCtObserverNoop : public BluetoothAvrcpCtObserverStub {
public:
    void OnConnectionStateChanged(const RawAddress &, int, int) override {}
    void OnPressButton(const RawAddress &, uint8_t, int) override {}
    void OnReleaseButton(const RawAddress &, uint8_t, int) override {}
    void OnSetBrowsedPlayer(const RawAddress &, uint16_t, uint32_t,
        const std::vector<std::string> &, int, int) override {}
    void OnGetCapabilities(const RawAddress &, const std::vector<uint32_t> &,
        const std::vector<uint8_t> &, int) override {}
    void OnGetPlayerAppSettingAttributes(const RawAddress &, std::vector<uint8_t>, int) override {}
    void OnGetPlayerAppSettingValues(const RawAddress &, int, const std::vector<uint8_t> &, int) override {}
    void OnGetPlayerAppSettingCurrentValue(const RawAddress &, const std::vector<uint8_t>,
        const std::vector<uint8_t> &, int) override {}
    void OnSetPlayerAppSettingCurrentValue(const RawAddress &, int) override {}
    void OnGetPlayerAppSettingAttributeText(const RawAddress &, const std::vector<uint8_t>,
        const std::vector<std::string> &, int) override {}
    void OnGetPlayerAppSettingValueText(const RawAddress &, const std::vector<uint8_t> &,
        const std::vector<std::string> &, int) override {}
    void OnGetElementAttributes(const RawAddress &, const std::vector<uint32_t> &,
        const std::vector<std::string> &, int) override {}
    void OnGetPlayStatus(const RawAddress &, uint32_t, uint32_t, uint8_t, int) override {}
    void OnPlayItem(const RawAddress &, int, int) override {}
    void OnGetTotalNumberOfItems(const RawAddress &, uint16_t, uint32_t, int, int) override {}
    void OnGetItemAttributes(const RawAddress &, const std::vector<uint32_t> &,
        const std::vector<std::string> &, int, int) override {}
    void OnSetAbsoluteVolume(const RawAddress &, uint8_t, int) override {}
    void OnPlaybackStatusChanged(const RawAddress &, uint8_t, int) override {}
    void OnTrackChanged(const RawAddress &, uint64_t, int) override {}
    void OnTrackReachedEnd(const RawAddress &, int) override {}
    void OnTrackReachedStart(const RawAddress &, int) override {}
    void OnPlaybackPosChanged(const RawAddress &, uint32_t, int) override {}
    void OnPlayerAppSettingChanged(const RawAddress &, const std::vector<uint8_t> &,
        const std::vector<uint8_t> &, int) override {}
    void OnNowPlayingContentChanged(const RawAddress &, int) override {}
    void OnAvailablePlayersChanged(const RawAddress &, int) override {}
    void OnAddressedPlayerChanged(const RawAddress &, uint16_t, uint16_t, int) override {}
    void OnUidChanged(const RawAddress &, uint16_t, int) override {}
    void OnVolumeChanged(const RawAddress &, uint8_t, int) override {}
    void OnGetMediaPlayers(const RawAddress &, uint16_t, std::vector<BluetoothAvrcpMpItem> &,
        int, int) override {}
    void OnGetFolderItems(const RawAddress &, uint16_t, std::vector<BluetoothAvrcpMeItem> &,
        int, int) override {}
};

class AvrcpTgObserverNoop : public BluetoothAvrcpTgObserverStub {
public:
    void OnConnectionStateChanged(const BluetoothRawAddress &, int32_t, int32_t) override {}
};

struct AvrcpCtArgs {
    RawAddress device;
    std::vector<int32_t> states;
    std::vector<int32_t> attributes;
    std::vector<int32_t> values;
    std::vector<int32_t> events;
    sptr<IBluetoothAvrcpCtObserver> observer;
    int32_t value = AVRCP_DEFAULT_INT;
    int64_t longValue = AVRCP_DEFAULT_LONG;
};

struct AvrcpTgArgs {
    BluetoothRawAddress device;
    std::vector<int32_t> states;
    std::vector<int32_t> attributes;
    std::vector<int32_t> values;
    sptr<IBluetoothAvrcpTgObserver> observer;
    int32_t value = AVRCP_DEFAULT_INT;
    int32_t outInt = AVRCP_DEFAULT_INT;
    int64_t longValue = AVRCP_DEFAULT_LONG;
};

size_t ConsumeArrayTierLength(FuzzedDataProvider &provider)
{
    uint32_t tier = provider.ConsumeIntegralInRange<uint32_t>(AVRCP_TIER_EMPTY, AVRCP_TIER_OVERFLOW);
    switch (tier) {
        case AVRCP_TIER_EMPTY:
            return AVRCP_ARRAY_EMPTY_LEN;
        case AVRCP_TIER_SINGLE:
            return AVRCP_ARRAY_SINGLE_LEN;
        case AVRCP_TIER_MAX:
            return AVRCP_ARRAY_MAX_LEN;
        default:
            return AVRCP_ARRAY_OVERFLOW_LEN;
    }
}

std::vector<int32_t> ConsumeInt32Vector(FuzzedDataProvider &provider)
{
    size_t length = ConsumeArrayTierLength(provider);
    std::vector<int32_t> values;
    values.reserve(length);
    for (size_t i = 0; i < length; ++i) {
        values.push_back(provider.ConsumeIntegral<int32_t>());
    }
    return values;
}

void FillCtArgs(AvrcpCtArgs &args, FuzzedDataProvider &provider)
{
    args.device.SetAddress(Fuzz::ConsumeAddress(provider));
    args.value = provider.ConsumeIntegral<int32_t>();
    args.longValue = provider.ConsumeIntegral<int64_t>();
    args.states = ConsumeInt32Vector(provider);
    args.attributes = ConsumeInt32Vector(provider);
    args.values = ConsumeInt32Vector(provider);
    args.events = ConsumeInt32Vector(provider);
    args.observer = new AvrcpCtObserverNoop();
}

void FillTgArgs(AvrcpTgArgs &args, FuzzedDataProvider &provider)
{
    args.device.SetAddress(Fuzz::ConsumeAddress(provider));
    args.value = provider.ConsumeIntegral<int32_t>();
    args.longValue = provider.ConsumeIntegral<int64_t>();
    args.states = ConsumeInt32Vector(provider);
    args.attributes = ConsumeInt32Vector(provider);
    args.values = ConsumeInt32Vector(provider);
    args.observer = new AvrcpTgObserverNoop();
}
} // namespace

void DriveCtProxyFirst(BluetoothAvrcpCtProxy &proxy, AvrcpCtArgs &args)
{
    proxy.RegisterObserver(args.observer);
    proxy.UnregisterObserver(args.observer);
    proxy.GetConnectedDevices();
    proxy.GetDevicesByStates(args.states);
    proxy.GetDeviceState(args.device);
    proxy.Connect(args.device);
    proxy.Disconnect(args.device);
    proxy.PressButton(args.device, args.value);
    proxy.ReleaseButton(args.device, args.value);
    proxy.GetUnitInfo(args.device);
    proxy.GetSubUnitInfo(args.device);
    proxy.GetSupportedCompanies(args.device);
    proxy.GetSupportedEvents(args.device);
    proxy.GetPlayerAppSettingAttributes(args.device);
    proxy.GetPlayerAppSettingValues(args.device, args.value);
}

void DriveCtProxySecond(BluetoothAvrcpCtProxy &proxy, AvrcpCtArgs &args)
{
    proxy.GetPlayerAppSettingCurrentValue(args.device, args.attributes);
    proxy.SetPlayerAppSettingCurrentValue(args.device, args.attributes, args.values);
    proxy.GetPlayerAppSettingAttributeText(args.device, args.attributes);
    proxy.GetPlayerAppSettingValueText(args.device, args.value, args.values);
    proxy.GetElementAttributes(args.device, args.attributes);
    proxy.GetPlayStatus(args.device);
    proxy.PlayItem(args.device, args.value, args.longValue, args.value);
    proxy.GetFolderItems(args.device, args.value, args.value, args.attributes);
    proxy.GetTotalNumberOfItems(args.device, args.value);
    proxy.SetAbsoluteVolume(args.device, args.value);
    proxy.EnableNotification(args.device, args.events, args.value);
    proxy.DisableNotification(args.device, args.events);
    proxy.GetItemAttributes(args.device, args.longValue, args.value, args.attributes);
    proxy.SetBrowsedPlayer(args.device, args.value);
    proxy.GetMeidaPlayerList(args.device, args.value, args.value);
}

void DriveTgProxyFirst(BluetoothAvrcpTgProxy &proxy, AvrcpTgArgs &args)
{
    proxy.RegisterObserver(args.observer);
    proxy.UnregisterObserver(args.observer);
    proxy.SetActiveDevice(args.device);
    proxy.Connect(args.device);
    proxy.Disconnect(args.device);
    proxy.GetConnectedDevices();
    proxy.GetDevicesByStates(args.states);
    proxy.GetDeviceState(args.device);
    proxy.NotifyPlaybackStatusChanged(args.value, args.value);
    proxy.NotifyTrackChanged(args.longValue, args.value);
    proxy.NotifyTrackReachedEnd(args.value);
    proxy.NotifyTrackReachedStart(args.value);
    proxy.NotifyPlaybackPosChanged(args.value);
    proxy.NotifyPlayerAppSettingChanged(args.attributes, args.values);
    proxy.NotifyNowPlayingContentChanged();
    proxy.NotifyAvailablePlayersChanged();
}

void DriveTgProxySecond(BluetoothAvrcpTgProxy &proxy, AvrcpTgArgs &args)
{
    proxy.NotifyAddressedPlayerChanged(args.value, args.value);
    proxy.NotifyUidChanged(args.value);
    proxy.NotifyVolumeChanged(args.value);
    proxy.SetDeviceAbsoluteVolume(args.device, args.value);
    proxy.SetDeviceAbsVolumeAbility(args.device, args.value);
    proxy.GetDeviceAbsVolumeAbility(args.device, args.outInt);
}

void DriveCtObserverStub(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    AvrcpCtObserverNoop observer;
    Fuzz::DriveStubCodes(observer, AVRCP_CT_OBSERVER_CODES, AVRCP_CT_OBSERVER_CODE_COUNT, provider);
}

void DriveTgObserverStub(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    AvrcpTgObserverNoop observer;
    Fuzz::DriveStubCodes(observer, AVRCP_TG_OBSERVER_CODES, AVRCP_TG_OBSERVER_CODE_COUNT, provider);
}

void DriveCtProxy(FuzzedDataProvider &provider, uint32_t seed)
{
    sptr<Fuzz::FuzzRemoteObject> remote =
        new Fuzz::FuzzRemoteObject(IBluetoothAvrcpCt::GetDescriptor(), Fuzz::IpcDomain::AVRCP_CT, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothAvrcpCtProxy proxy(remoteObject);
    AvrcpCtArgs args;
    FillCtArgs(args, provider);
    DriveCtProxyFirst(proxy, args);
    DriveCtProxySecond(proxy, args);
}

void DriveTgProxy(FuzzedDataProvider &provider, uint32_t seed)
{
    sptr<Fuzz::FuzzRemoteObject> remote =
        new Fuzz::FuzzRemoteObject(IBluetoothAvrcpTg::GetDescriptor(), Fuzz::IpcDomain::AVRCP_TG, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothAvrcpTgProxy proxy(remoteObject);
    AvrcpTgArgs args;
    FillTgArgs(args, provider);
    DriveTgProxyFirst(proxy, args);
    DriveTgProxySecond(proxy, args);
}

void FuzzAvrcpProxy(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    uint32_t seed = provider.ConsumeIntegral<uint32_t>();
    DriveCtProxy(provider, seed);
    DriveTgProxy(provider, seed);
    DriveCtObserverStub(data, size);
    DriveTgObserverStub(data, size);
}
} // namespace Bluetooth
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < OHOS::FUZZ_DATA_LEN) {
        return 0;
    }
    OHOS::Bluetooth::FuzzAvrcpProxy(data, size);
    return 0;
}
