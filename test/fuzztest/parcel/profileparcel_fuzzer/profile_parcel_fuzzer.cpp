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

#include "profile_parcel_fuzzer.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "a2dp_parcel_codec.h"
#include "avrcp_media.h"
#include "bluetooth_a2dp_a2dpCodecInfo.h"
#include "bluetooth_a2dp_a2dpCodecStatus.h"
#include "bluetooth_avrcp_meItem.h"
#include "bluetooth_avrcp_mpItem.h"
#include "bluetooth_phone_state.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "message_parcel.h"
#include "parcel.h"

namespace OHOS {
namespace Bluetooth {
namespace {
constexpr size_t FUZZ_MIN_INPUT_LEN = 1;
constexpr size_t FUZZ_MAX_STRING_LEN = 32;
constexpr int FUZZ_MAX_CONTAINER_ITEMS = 3;

std::string MakeString(FuzzedDataProvider &provider)
{
    return provider.ConsumeRandomLengthString(FUZZ_MAX_STRING_LEN);
}

bool FeedRawParcel(Parcel &parcel, const uint8_t *data, size_t size)
{
    return parcel.WriteBuffer(const_cast<uint8_t *>(data), size);
}

template <typename T>
void DriveRawParcel(Parcel &parcel)
{
    if (!parcel.RewindRead(0)) {
        return;
    }
    T *parsed = T::Unmarshalling(parcel);
    if (parsed == nullptr) {
        return;
    }
    MessageParcel written;
    if (parsed->Marshalling(written) && written.RewindRead(0)) {
        T *reparsed = T::Unmarshalling(written);
        delete reparsed;
    }
    delete parsed;
}

template <typename T, typename Fill>
void DrivePopulatedRoundTrip(FuzzedDataProvider &provider, Fill fill)
{
    T object;
    fill(provider, object);
    MessageParcel written;
    if (!object.Marshalling(written) || !written.RewindRead(0)) {
        return;
    }
    T *parsed = T::Unmarshalling(written);
    delete parsed;
}

void FillMeItem(FuzzedDataProvider &provider, BluetoothAvrcpMeItem &item)
{
    item.itemType_ = provider.ConsumeIntegral<uint8_t>();
    item.uid_ = provider.ConsumeIntegral<uint64_t>();
    item.type_ = provider.ConsumeIntegral<uint8_t>();
    item.playable_ = provider.ConsumeIntegral<uint8_t>();
    item.name_ = MakeString(provider);
    int count = provider.ConsumeIntegralInRange<int>(0, FUZZ_MAX_CONTAINER_ITEMS);
    for (int index = 0; index < count; ++index) {
        item.attributes_.push_back(provider.ConsumeIntegral<uint32_t>());
        item.values_.push_back(MakeString(provider));
    }
}

void FillMpItem(FuzzedDataProvider &provider, BluetoothAvrcpMpItem &item)
{
    bluetooth::AvrcMpItem &data = item.avrcpMpItem_;
    data.itemType_ = provider.ConsumeIntegral<uint8_t>();
    data.playerId_ = provider.ConsumeIntegral<uint16_t>();
    data.majorType_ = provider.ConsumeIntegral<uint8_t>();
    data.subType_ = provider.ConsumeIntegral<uint32_t>();
    data.playStatus_ = provider.ConsumeIntegral<uint8_t>();
    int count = provider.ConsumeIntegralInRange<int>(0, FUZZ_MAX_CONTAINER_ITEMS);
    for (int index = 0; index < count; ++index) {
        data.features_.push_back(provider.ConsumeIntegral<uint8_t>());
    }
    data.name_ = MakeString(provider);
}

void FillPhoneState(FuzzedDataProvider &provider, BluetoothPhoneState &state)
{
    state.SetActiveNum(provider.ConsumeIntegral<int32_t>());
    state.SetHeldNum(provider.ConsumeIntegral<int32_t>());
    state.SetCallState(provider.ConsumeIntegral<int32_t>());
    state.SetNumber(MakeString(provider));
    state.SetCallType(provider.ConsumeIntegral<int32_t>());
    state.SetName(MakeString(provider));
}

void FillCodecInfo(FuzzedDataProvider &provider, bluetooth::CodecInfo &info)
{
    info.codecPriority = provider.ConsumeIntegral<uint8_t>();
    info.codecType = provider.ConsumeIntegral<uint8_t>();
    info.sampleRate = provider.ConsumeIntegral<uint32_t>();
    info.bitsPerSample = provider.ConsumeIntegral<uint8_t>();
    info.channelMode = provider.ConsumeIntegral<uint8_t>();
    info.codecSpecific1 = provider.ConsumeIntegral<uint64_t>();
    info.codecSpecific2 = provider.ConsumeIntegral<uint64_t>();
    info.codecSpecific3 = provider.ConsumeIntegral<uint64_t>();
    info.codecSpecific4 = provider.ConsumeIntegral<uint64_t>();
}

void FillCodecInfoParcel(FuzzedDataProvider &provider, BluetoothA2dpCodecInfo &info)
{
    FillCodecInfo(provider, static_cast<bluetooth::CodecInfo &>(info));
}

void FillCodecStatus(FuzzedDataProvider &provider, BluetoothA2dpCodecStatus &status)
{
    FillCodecInfo(provider, status.codecInfo);
    int count = provider.ConsumeIntegralInRange<int>(0, FUZZ_MAX_CONTAINER_ITEMS);
    for (int index = 0; index < count; ++index) {
        bluetooth::CodecInfo info {};
        FillCodecInfo(provider, info);
        status.codecInfoLocalCap.push_back(info);
        status.codecInfoConfirmCap.push_back(info);
    }
}

void FillOffloadInfo(FuzzedDataProvider &provider, bluetooth::OffloadCodecInfo &info)
{
    info.mediaPacketHeader = provider.ConsumeIntegral<uint16_t>();
    info.mPt = provider.ConsumeIntegral<uint8_t>();
    info.ssrc = provider.ConsumeIntegral<uint32_t>();
    info.boundaryFlag = provider.ConsumeIntegral<uint8_t>();
    info.broadcastFlag = provider.ConsumeIntegral<uint8_t>();
    info.codecType = provider.ConsumeIntegral<uint32_t>();
    info.maxLatency = provider.ConsumeIntegral<uint16_t>();
    info.scmsTEnable = provider.ConsumeIntegral<uint16_t>();
    info.sampleRate = provider.ConsumeIntegral<uint32_t>();
    info.encodedAudioBitrate = provider.ConsumeIntegral<uint32_t>();
    info.bitsPerSample = provider.ConsumeIntegral<uint8_t>();
    info.chMode = provider.ConsumeIntegral<uint8_t>();
    info.aclHdl = provider.ConsumeIntegral<uint16_t>();
    info.l2cRcid = provider.ConsumeIntegral<uint16_t>();
    info.mtu = provider.ConsumeIntegral<uint16_t>();
    info.codecSpecific0 = provider.ConsumeIntegral<uint8_t>();
    info.codecSpecific1 = provider.ConsumeIntegral<uint8_t>();
    info.codecSpecific2 = provider.ConsumeIntegral<uint8_t>();
    info.codecSpecific3 = provider.ConsumeIntegral<uint8_t>();
    info.codecSpecific4 = provider.ConsumeIntegral<uint8_t>();
    info.codecSpecific5 = provider.ConsumeIntegral<uint8_t>();
    info.codecSpecific6 = provider.ConsumeIntegral<uint8_t>();
    info.codecSpecific7 = provider.ConsumeIntegral<uint8_t>();
}

void FillOffloadInfoParcel(FuzzedDataProvider &provider, BluetoothA2dpOffloadCodecInfo &info)
{
    FillOffloadInfo(provider, static_cast<bluetooth::OffloadCodecInfo &>(info));
}

void FillOffloadStatus(FuzzedDataProvider &provider, BluetoothA2dpOffloadCodecStatus &status)
{
    FillOffloadInfo(provider, status.offloadInfo);
}
}  // namespace

bool DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < FUZZ_MIN_INPUT_LEN) {
        return false;
    }
    MessageParcel raw;
    if (!FeedRawParcel(raw, data, size)) {
        return false;
    }
    DriveRawParcel<BluetoothAvrcpMeItem>(raw);
    DriveRawParcel<BluetoothAvrcpMpItem>(raw);
    DriveRawParcel<BluetoothPhoneState>(raw);
    DriveRawParcel<BluetoothA2dpCodecInfo>(raw);
    DriveRawParcel<BluetoothA2dpOffloadCodecInfo>(raw);
    DriveRawParcel<BluetoothA2dpCodecStatus>(raw);
    DriveRawParcel<BluetoothA2dpOffloadCodecStatus>(raw);

    FuzzedDataProvider provider(data, size);
    DrivePopulatedRoundTrip<BluetoothAvrcpMeItem>(provider, FillMeItem);
    DrivePopulatedRoundTrip<BluetoothAvrcpMpItem>(provider, FillMpItem);
    DrivePopulatedRoundTrip<BluetoothPhoneState>(provider, FillPhoneState);
    DrivePopulatedRoundTrip<BluetoothA2dpCodecInfo>(provider, FillCodecInfoParcel);
    DrivePopulatedRoundTrip<BluetoothA2dpOffloadCodecInfo>(provider, FillOffloadInfoParcel);
    DrivePopulatedRoundTrip<BluetoothA2dpCodecStatus>(provider, FillCodecStatus);
    DrivePopulatedRoundTrip<BluetoothA2dpOffloadCodecStatus>(provider, FillOffloadStatus);
    return true;
}
}  // namespace Bluetooth
}  // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr) {
        return 0;
    }
    OHOS::Bluetooth::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}
