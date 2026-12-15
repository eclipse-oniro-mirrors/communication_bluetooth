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

#include "inner_avrcp_fuzzer.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "bluetooth_avrcp_ct.h"
#include "bluetooth_avrcp_tg.h"
#include "bluetooth_host.h"
#include "bluetooth_log.h"
#include "bluetooth_remote_device.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "inner_api_fuzz_utils.h"

namespace OHOS {
namespace Bluetooth {
namespace {
using Fuzz::ConsumeAddress;
using Fuzz::UseResult;


constexpr int32_t TRANSPORT_MAX = 3;
constexpr int32_t STATE_MAX = 8;
constexpr int32_t BUTTON_MAX = 0x7F;
constexpr int32_t PLAYER_ID_MAX = 0xFFFF;
constexpr int32_t ATTRIBUTE_MAX = 0xFF;
constexpr int32_t ITEM_INDEX_MAX = 0xFFFF;
constexpr int32_t UID_COUNTER_MAX = 0xFFFF;
constexpr int32_t FOLDER_UID_MAX = 0xFFFFFFFF;
constexpr int32_t PDU_ID_MAX = 0xFF;
constexpr int32_t DIRECTION_MAX = 2;
constexpr int32_t VOLUME_MAX = 0x7F;
constexpr int32_t VECTOR_LEN_MAX = 6;
constexpr int32_t INTERVAL_MAX = 10;

class FuzzCtObserver : public AvrcpController::IObserver {
public:
    void OnConnectionStateChanged(const BluetoothRemoteDevice &, int, int) override
    {}
    void OnActionCompleted(const BluetoothRemoteDevice &, const AvrcpCtResponse &) override
    {}
};

class FuzzTgObserver : public AvrcpTarget::IObserver {
public:
    void OnConnectionStateChanged(const BluetoothRemoteDevice &, int, int) override
    {}
};

BluetoothRemoteDevice MakeDevice(FuzzedDataProvider &provider)
{
    return BluetoothRemoteDevice(ConsumeAddress(provider),
        provider.ConsumeIntegralInRange<int32_t>(0, TRANSPORT_MAX));
}

std::vector<uint8_t> MakeByteVector(FuzzedDataProvider &provider)
{
    std::vector<uint8_t> values;
    int32_t count = provider.ConsumeIntegralInRange<int32_t>(0, VECTOR_LEN_MAX);
    for (int32_t i = 0; i < count; i++) {
        values.push_back(provider.ConsumeIntegral<uint8_t>());
    }
    return values;
}

std::vector<uint32_t> MakeUintVector(FuzzedDataProvider &provider)
{
    std::vector<uint32_t> values;
    int32_t count = provider.ConsumeIntegralInRange<int32_t>(0, VECTOR_LEN_MAX);
    for (int32_t i = 0; i < count; i++) {
        values.push_back(provider.ConsumeIntegral<uint32_t>());
    }
    return values;
}

std::vector<int> MakeStateVector(FuzzedDataProvider &provider)
{
    std::vector<int> states;
    int32_t count = provider.ConsumeIntegralInRange<int32_t>(0, VECTOR_LEN_MAX);
    for (int32_t i = 0; i < count; i++) {
        states.push_back(provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX));
    }
    return states;
}

void OpCtConnection(FuzzedDataProvider &provider)
{
    AvrcpController *controller = AvrcpController::GetProfile();
    if (controller == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    UseResult(static_cast<int64_t>(controller->GetConnectedDevices().size()));
    UseResult(static_cast<int64_t>(controller->GetDevicesByStates(MakeStateVector(provider)).size()));
    UseResult(controller->GetDeviceState(device));
    UseResult(controller->Connect(device));
    UseResult(controller->Disconnect(device));
}

void OpCtButton(FuzzedDataProvider &provider)
{
    AvrcpController *controller = AvrcpController::GetProfile();
    if (controller == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    UseResult(controller->PressButton(device, static_cast<uint8_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, BUTTON_MAX))));
    UseResult(controller->ReleaseButton(device, static_cast<uint8_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, BUTTON_MAX))));
    UseResult(controller->GetUnitInfo(device));
    UseResult(controller->GetSubUnitInfo(device));
}

void OpCtPlayer(FuzzedDataProvider &provider)
{
    AvrcpController *controller = AvrcpController::GetProfile();
    if (controller == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    UseResult(controller->SetAddressedPlayer(device, static_cast<uint16_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, PLAYER_ID_MAX))));
    UseResult(controller->SetBrowsedPlayer(device, static_cast<uint16_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, PLAYER_ID_MAX))));
    UseResult(controller->GetSupportedCompanies(device));
    UseResult(controller->GetSupportedEvents(device));
}

void OpCtSettings(FuzzedDataProvider &provider)
{
    AvrcpController *controller = AvrcpController::GetProfile();
    if (controller == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    std::vector<uint8_t> attributes = MakeByteVector(provider);
    std::vector<uint8_t> values = MakeByteVector(provider);
    UseResult(controller->GetPlayerAppSettingAttributes(device));
    UseResult(controller->GetPlayerAppSettingValues(device, static_cast<uint8_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, ATTRIBUTE_MAX))));
    UseResult(controller->GetPlayerAppSettingCurrentValue(device, attributes));
    UseResult(controller->SetPlayerAppSettingCurrentValue(device, attributes, values));
    UseResult(controller->GetPlayerApplicationSettingAttributeText(device, attributes));
    UseResult(controller->GetPlayerApplicationSettingValueText(device,
        static_cast<uint8_t>(provider.ConsumeIntegralInRange<int32_t>(0, ATTRIBUTE_MAX)), values));
}

void OpCtBrowse(FuzzedDataProvider &provider)
{
    AvrcpController *controller = AvrcpController::GetProfile();
    if (controller == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    std::vector<uint32_t> attributes = MakeUintVector(provider);
    UseResult(controller->GetElementAttributes(device, attributes));
    UseResult(controller->GetPlayStatus(device));
    UseResult(controller->PlayItem(device,
        provider.ConsumeIntegral<uint64_t>(),
        static_cast<uint16_t>(provider.ConsumeIntegralInRange<int32_t>(0, UID_COUNTER_MAX))));
    UseResult(controller->AddToNowPlaying(device,
        provider.ConsumeIntegral<uint64_t>(),
        static_cast<uint16_t>(provider.ConsumeIntegralInRange<int32_t>(0, UID_COUNTER_MAX))));
    UseResult(controller->RequestContinuingResponse(device, static_cast<uint8_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, PDU_ID_MAX))));
    UseResult(controller->AbortContinuingResponse(device, static_cast<uint8_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, PDU_ID_MAX))));
    UseResult(controller->ChangePath(device,
        static_cast<uint16_t>(provider.ConsumeIntegralInRange<int32_t>(0, UID_COUNTER_MAX)),
        static_cast<uint16_t>(provider.ConsumeIntegralInRange<int32_t>(0, DIRECTION_MAX)),
        provider.ConsumeIntegralInRange<uint32_t>(0, FOLDER_UID_MAX)));
}

void OpCtFolder(FuzzedDataProvider &provider)
{
    AvrcpController *controller = AvrcpController::GetProfile();
    if (controller == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    std::vector<uint32_t> attributes = MakeUintVector(provider);
    uint32_t startItem = static_cast<uint32_t>(provider.ConsumeIntegralInRange<int32_t>(0, ITEM_INDEX_MAX));
    uint32_t endItem = static_cast<uint32_t>(provider.ConsumeIntegralInRange<int32_t>(0, ITEM_INDEX_MAX));
    UseResult(controller->GetFolderItems(device, startItem, endItem, attributes));
    UseResult(controller->GetMeidaPlayerList(device, startItem, endItem));
    UseResult(controller->GetItemAttributes(device, provider.ConsumeIntegral<uint64_t>(),
        static_cast<uint16_t>(provider.ConsumeIntegralInRange<int32_t>(0, UID_COUNTER_MAX)), attributes));
    UseResult(controller->GetTotalNumberOfItems(device));
}

void OpCtVolumeAndObserver(FuzzedDataProvider &provider)
{
    AvrcpController *controller = AvrcpController::GetProfile();
    if (controller == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    UseResult(controller->SetAbsoluteVolume(device, static_cast<uint8_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, VOLUME_MAX))));
    std::vector<uint8_t> events = MakeByteVector(provider);
    UseResult(controller->EnableNotification(device, events,
        static_cast<uint32_t>(provider.ConsumeIntegralInRange<int32_t>(0, INTERVAL_MAX))));
    UseResult(controller->DisableNotification(device, events));
    auto observer = std::make_shared<FuzzCtObserver>();
    controller->RegisterObserver(observer);
    controller->UnregisterObserver(observer);
}

void OpTgConnection(FuzzedDataProvider &provider)
{
    AvrcpTarget *target = AvrcpTarget::GetProfile();
    if (target == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    target->SetActiveDevice(device);
    UseResult(static_cast<int64_t>(target->GetConnectedDevices().size()));
    UseResult(static_cast<int64_t>(target->GetDevicesByStates(MakeStateVector(provider)).size()));
    UseResult(target->GetDeviceState(device));
    UseResult(target->Connect(device));
    UseResult(target->Disconnect(device));
}

void OpTgNotify(FuzzedDataProvider &provider)
{
    AvrcpTarget *target = AvrcpTarget::GetProfile();
    if (target == nullptr) {
        return;
    }
    uint32_t playbackPos = provider.ConsumeIntegral<uint32_t>();
    target->NotifyPlaybackStatusChanged(provider.ConsumeIntegral<uint8_t>(), playbackPos);
    target->NotifyTrackChanged(provider.ConsumeIntegral<uint64_t>(), playbackPos);
    target->NotifyTrackReachedEnd(playbackPos);
    target->NotifyTrackReachedStart(playbackPos);
    target->NotifyPlaybackPosChanged(playbackPos);
    target->NotifyPlayerAppSettingChanged(MakeByteVector(provider), MakeByteVector(provider));
    target->NotifyNowPlayingContentChanged();
    target->NotifyAvailablePlayersChanged();
    target->NotifyAddressedPlayerChanged(static_cast<uint16_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, PLAYER_ID_MAX)), static_cast<uint16_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, UID_COUNTER_MAX)));
    target->NotifyUidChanged(static_cast<uint16_t>(provider.ConsumeIntegralInRange<int32_t>(0, UID_COUNTER_MAX)));
}

void OpTgVolume(FuzzedDataProvider &provider)
{
    AvrcpTarget *target = AvrcpTarget::GetProfile();
    if (target == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    target->NotifyVolumeChanged(static_cast<uint8_t>(provider.ConsumeIntegralInRange<int32_t>(0, VOLUME_MAX)));
    UseResult(target->SetDeviceAbsoluteVolume(device, provider.ConsumeIntegralInRange<int32_t>(0, VOLUME_MAX)));
    UseResult(target->SetDeviceAbsVolumeAbility(device, provider.ConsumeIntegralInRange<int32_t>(0, VOLUME_MAX)));
    int32_t ability = 0;
    UseResult(target->GetDeviceAbsVolumeAbility(device, ability));
}

void OpTgObserver(FuzzedDataProvider &)
{
    AvrcpTarget *target = AvrcpTarget::GetProfile();
    if (target == nullptr) {
        return;
    }
    auto observer = std::make_shared<FuzzTgObserver>();
    target->RegisterObserver(observer);
    target->UnregisterObserver(observer);
}

using OpFunc = void (*)(FuzzedDataProvider &);

constexpr OpFunc CT_OPS[] = {
    OpCtConnection, OpCtButton, OpCtPlayer, OpCtSettings, OpCtBrowse, OpCtFolder, OpCtVolumeAndObserver,
};
constexpr OpFunc TG_OPS[] = {
    OpTgConnection, OpTgNotify, OpTgVolume, OpTgObserver,
};
constexpr uint32_t CT_OP_COUNT = sizeof(CT_OPS) / sizeof(CT_OPS[0]);
constexpr uint32_t TG_OP_COUNT = sizeof(TG_OPS) / sizeof(TG_OPS[0]);
constexpr uint32_t OP_TOTAL = CT_OP_COUNT + TG_OP_COUNT;
} // namespace

bool InnerAvrcpFuzzTest(const uint8_t *data, size_t size)
{
    if (data == nullptr || size == 0) {
        return false;
    }
    Fuzz::SeedFakeRemotes();
    FuzzedDataProvider provider(data, size);
    Fuzz::SetFakeBtState(Fuzz::FUZZ_BT_STATE_ON);
    uint32_t op = provider.ConsumeIntegralInRange<uint32_t>(0, OP_TOTAL - 1);
    if (op < CT_OP_COUNT) {
        CT_OPS[op](provider);
    } else {
        TG_OPS[op - CT_OP_COUNT](provider);
    }
    Fuzz::ResetFakeRemotes();
    return true;
}
} // namespace Bluetooth
} // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr || size == 0) {
        return 0;
    }
    OHOS::Bluetooth::InnerAvrcpFuzzTest(data, size);
    return 0;
}
