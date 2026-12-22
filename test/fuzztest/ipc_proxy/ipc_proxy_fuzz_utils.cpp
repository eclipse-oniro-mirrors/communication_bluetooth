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

#include "ipc_proxy_fuzz_utils.h"

#include <fcntl.h>
#include <unistd.h>

#include <cstdint>
#include <vector>

#include "bluetooth_a2dp_a2dpCodecInfo.h"
#include "bluetooth_a2dp_a2dpCodecStatus.h"
#include "bluetooth_bt_uuid.h"
#include "bluetooth_device_battery_info.h"
#include "bluetooth_gatt_device.h"
#include "bluetooth_gatt_service_parcel.h"
#include "bluetooth_hfp_hf_call.h"
#include "bluetooth_opp_transfer_information.h"
#include "bluetooth_raw_address.h"
#include "bluetooth_remote_device_info.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {
namespace {
constexpr uint32_t RNG_INIT_MIX = 0x9E3779B9;
constexpr uint32_t RNG_SHIFT_A = 13;
constexpr uint32_t RNG_SHIFT_B = 17;
constexpr uint32_t RNG_SHIFT_C = 5;
constexpr uint32_t RNG_VALUE_MASK = 0x7FFFFFFF;
constexpr uint8_t ADDRESS_BYTE_COUNT = 6;
constexpr uint8_t ADDRESS_BYTE_WIDTH = 2;
constexpr size_t ADDRESS_POOL_SIZE = 3;
const char *const ADDRESS_POOL[ADDRESS_POOL_SIZE] = {
    "11:22:33:44:55:66",
    "AA:BB:CC:DD:EE:FF",
    "00:00:00:00:00:00",
};
constexpr size_t STRING_POOL_SIZE = 4;
const char *const STRING_POOL[STRING_POOL_SIZE] = {
    "", "fuzz-host", "com.ohos.bluetooth", "0123456789ABCDEF",
};
constexpr size_t VECTOR_MAX_LEN = 8;
constexpr uint32_t UINT32_VECTOR_ITEM_MAX = 0xFF;
constexpr uint32_t INT32_VALUE_POOL_SIZE = 5;
constexpr uint32_t INT32_SUCCESS_WEIGHT = 2;
constexpr size_t TRUNCATE_DIVISOR = 2;
constexpr size_t BISECT_DIVISOR = 2;
constexpr char NULL_DEVICE_PATH[] = "/dev/null";
constexpr char HEX_DIGIT_POOL[] = "0123456789ABCDEF";
constexpr uint8_t HEX_NIBBLE_SHIFT = 4;
constexpr uint8_t HEX_NIBBLE_MASK = 0x0F;
constexpr char16_t FUZZ_EMPTY_DESCRIPTOR[] = u"ohos.ipc.FuzzEmptyRemote";
constexpr int IPC_FUZZ_OK = 0;

// Empty servant used where an interface argument or return needs a valid local IRemoteObject.
class EmptyStub : public IPCObjectStub {
public:
    EmptyStub() : IPCObjectStub(FUZZ_EMPTY_DESCRIPTOR)
    {}
    ~EmptyStub() override = default;
    int OnRemoteRequest(uint32_t, MessageParcel &, MessageParcel &, MessageOption &) override
    {
        return IPC_FUZZ_OK;
    }
};

// Deterministic per-(seed, code) generator: the same input reproduces the same reply values.
class ReplyRng {
public:
    ReplyRng(uint32_t seed, uint32_t code) : state_(seed ^ (code * RNG_INIT_MIX))
    {}
    ~ReplyRng() = default;

    uint32_t Next()
    {
        state_ ^= state_ << RNG_SHIFT_A;
        state_ ^= state_ >> RNG_SHIFT_B;
        state_ ^= state_ << RNG_SHIFT_C;
        return state_;
    }

    bool Bool()
    {
        return (Next() & 1U) != 0;
    }

    int32_t Int32()
    {
        // Most proxies read this as an error code and only continue on 0, so zero is weighted in.
        uint32_t pick = Next() % INT32_VALUE_POOL_SIZE;
        if (pick < INT32_SUCCESS_WEIGHT) {
            return 0;
        }
        if (pick == INT32_SUCCESS_WEIGHT) {
            return 1;
        }
        if (pick == INT32_SUCCESS_WEIGHT + 1) {
            return -1;
        }
        return static_cast<int32_t>(Next() & RNG_VALUE_MASK);
    }

    std::string String()
    {
        return STRING_POOL[Next() % STRING_POOL_SIZE];
    }

private:
    uint32_t state_;
};

const ReplyEntry *FindInPart(const ReplyEntry *entries, size_t size, IpcDomain domain, uint32_t code)
{
    // Every table part is generated sorted by (domain, code); binary search keeps the 426 proxy calls cheap.
    size_t low = 0;
    size_t high = size;
    while (low < high) {
        size_t mid = (low + high) / BISECT_DIVISOR;
        const ReplyEntry &entry = entries[mid];
        bool before = entry.domain < domain || (entry.domain == domain && entry.code < code);
        if (before) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
    if (low < size && entries[low].domain == domain && entries[low].code == code) {
        return &entries[low];
    }
    return nullptr;
}

const ReplyEntry *FindEntry(IpcDomain domain, uint32_t code)
{
    for (size_t i = 0; i < IPC_REPLY_TABLE_PARTS_COUNT; ++i) {
        const ReplyEntry *entry = FindInPart(IPC_REPLY_TABLE_PARTS[i].entries,
            IPC_REPLY_TABLE_PARTS[i].size, domain, code);
        if (entry != nullptr) {
            return entry;
        }
    }
    return nullptr;
}

int GetNullFd()
{
    static int nullFd = open(NULL_DEVICE_PATH, O_RDONLY);
    return nullFd;
}

bool WriteParcelField(ReplyField field, MessageParcel &reply)
{
    switch (field) {
        case ReplyField::PARCEL_RAW_ADDRESS: {
            BluetoothRawAddress value(ADDRESS_POOL[0]);
            return reply.WriteParcelable(&value);
        }
        case ReplyField::PARCEL_REMOTE_DEVICE_INFO: {
            BluetoothRemoteDeviceInfo value;
            return reply.WriteParcelable(&value);
        }
        case ReplyField::PARCEL_OPP_TRANSFER_INFO: {
            BluetoothIOppTransferInformation value;
            return reply.WriteParcelable(&value);
        }
        case ReplyField::PARCEL_HFP_HF_CALL: {
            BluetoothHfpHfCall value;
            return reply.WriteParcelable(&value);
        }
        case ReplyField::PARCEL_GATT_SERVICE: {
            BluetoothGattService value;
            return reply.WriteParcelable(&value);
        }
        case ReplyField::PARCEL_GATT_DEVICE: {
            BluetoothGattDevice value;
            return reply.WriteParcelable(&value);
        }
        case ReplyField::PARCEL_BATTERY_INFO: {
            BluetoothBatteryInfo value;
            return reply.WriteParcelable(&value);
        }
        case ReplyField::PARCEL_A2DP_CODEC_INFO: {
            BluetoothA2dpCodecInfo value;
            return reply.WriteParcelable(&value);
        }
        case ReplyField::PARCEL_A2DP_CODEC_STATUS: {
            BluetoothA2dpCodecStatus value;
            return reply.WriteParcelable(&value);
        }
        case ReplyField::PARCEL_A2DP_OFFLOAD_CODEC_STATUS: {
            BluetoothA2dpOffloadCodecStatus value;
            return reply.WriteParcelable(&value);
        }
        default:
            return false;
    }
}

bool WritePrimitiveField(ReplyField field, ReplyRng &rng, MessageParcel &reply)
{
    switch (field) {
        case ReplyField::INT32:
            return reply.WriteInt32(rng.Int32());
        case ReplyField::BOOL:
            return reply.WriteBool(rng.Bool());
        case ReplyField::STRING:
            return reply.WriteString(rng.String());
        case ReplyField::UINT32:
            return reply.WriteUint32(rng.Next() % UINT32_VECTOR_ITEM_MAX);
        case ReplyField::UINT8:
            return reply.WriteUint8(static_cast<uint8_t>(rng.Next()));
        case ReplyField::INT64:
            return reply.WriteInt64(static_cast<int64_t>(rng.Next()) * rng.Next());
        case ReplyField::UINT64:
            return reply.WriteUint64(static_cast<uint64_t>(rng.Next()) * rng.Next());
        case ReplyField::REMOTE_OBJECT:
            return reply.WriteRemoteObject(EmptyRemoteObject());
        case ReplyField::FILE_DESCRIPTOR:
            return reply.WriteFileDescriptor(GetNullFd());
        case ReplyField::UINT32_VECTOR: {
            std::vector<uint32_t> values;
            values.push_back(rng.Next() % UINT32_VECTOR_ITEM_MAX);
            return reply.WriteUInt32Vector(values);
        }
        default:
            return WriteParcelField(field, reply);
    }
}

bool WriteField(ReplyField field, ReplyRng &rng, MessageParcel &reply)
{
    if (field == ReplyField::END) {
        return false;
    }
    return WritePrimitiveField(field, rng, reply);
}

size_t ShapeFieldCount(const ReplyEntry &entry)
{
    size_t count = 0;
    while (count < IPC_REPLY_SHAPE_MAX_FIELDS && entry.fields[count] != ReplyField::END) {
        ++count;
    }
    return count;
}
} // namespace

FuzzRemoteObject::FuzzRemoteObject(const std::u16string &descriptor, IpcDomain domain, uint32_t seed)
    : IPCObjectStub(descriptor), domain_(domain), seed_(seed)
{}

void FuzzRemoteObject::WriteReply(uint32_t code, MessageParcel &reply) const
{
    const ReplyEntry *entry = FindEntry(domain_, code);
    if (entry == nullptr) {
        return;
    }
    ReplyMode mode = static_cast<ReplyMode>((seed_ + code) % static_cast<uint32_t>(ReplyMode::MODE_COUNT));
    if (mode == ReplyMode::EMPTY) {
        return;
    }
    if (mode == ReplyMode::ERRCODE) {
        reply.WriteInt32(IPC_FUZZ_ERROR_CODE);
        return;
    }
    ReplyRng rng(seed_, code);
    size_t count = ShapeFieldCount(*entry);
    size_t limit = (mode == ReplyMode::TRUNCATED) ? count / TRUNCATE_DIVISOR : count;
    for (size_t i = 0; i < limit; ++i) {
        size_t index = i;
        if (mode == ReplyMode::WRONG_ORDER && count > 1) {
            index = (i + 1) % count;
        }
        WriteField(entry->fields[index], rng, reply);
    }
}

int FuzzRemoteObject::OnRemoteRequest(
    uint32_t code, MessageParcel &data, MessageParcel &reply, MessageOption &option)
{
    (void)data;
    (void)option;
    WriteReply(code, reply);
    return IPC_FUZZ_OK;
}

sptr<IRemoteObject> EmptyRemoteObject()
{
    static sptr<EmptyStub> stub = new EmptyStub();
    sptr<IRemoteObject> result = stub;
    return result;
}

std::string ConsumeAddress(FuzzedDataProvider &provider)
{
    if (provider.remaining_bytes() == 0) {
        return ADDRESS_POOL[0];
    }
    uint8_t selector = provider.ConsumeIntegral<uint8_t>();
    if (selector < ADDRESS_POOL_SIZE) {
        return ADDRESS_POOL[selector];
    }
    std::vector<uint8_t> bytes = provider.ConsumeBytes<uint8_t>(ADDRESS_BYTE_COUNT);
    if (bytes.size() != ADDRESS_BYTE_COUNT) {
        return ADDRESS_POOL[0];
    }
    char buffer[ADDRESS_BYTE_COUNT * (ADDRESS_BYTE_WIDTH + 1)];
    int offset = 0;
    for (size_t i = 0; i < ADDRESS_BYTE_COUNT; ++i) {
        buffer[offset++] = HEX_DIGIT_POOL[(bytes[i] >> HEX_NIBBLE_SHIFT) & HEX_NIBBLE_MASK];
        buffer[offset++] = HEX_DIGIT_POOL[bytes[i] & HEX_NIBBLE_MASK];
        if (i + 1 < ADDRESS_BYTE_COUNT) {
            buffer[offset++] = ':';
        }
    }
    return std::string(buffer, static_cast<size_t>(offset));
}

std::string ConsumeShortString(FuzzedDataProvider &provider)
{
    return provider.ConsumeRandomLengthString(IPC_FUZZ_STRING_MAX_LEN);
}

std::vector<uint32_t> ConsumeUint32Vector(FuzzedDataProvider &provider)
{
    size_t length = provider.ConsumeIntegralInRange<size_t>(0, VECTOR_MAX_LEN);
    std::vector<uint32_t> values;
    for (size_t i = 0; i < length; ++i) {
        values.push_back(provider.ConsumeIntegral<uint32_t>());
    }
    return values;
}

void WriteFuzzedPayload(FuzzedDataProvider &provider, MessageParcel &data)
{
    size_t length = provider.ConsumeIntegralInRange<size_t>(0, IPC_FUZZ_PAYLOAD_MAX_LEN);
    std::vector<uint8_t> bytes = provider.ConsumeBytes<uint8_t>(length);
    if (!bytes.empty()) {
        data.WriteBuffer(bytes.data(), bytes.size());
    }
}
} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS
