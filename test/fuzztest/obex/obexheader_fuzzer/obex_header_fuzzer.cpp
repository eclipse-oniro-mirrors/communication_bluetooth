/*
 * Copyright (c) 2024 Huawei Device Co., Ltd. All rights reserved.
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

#include <atomic>
#include <cstdint>
#include <future>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "obex_header_fuzzer.h"
#include "permission_manager.h"
#include "bluetooth_log.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "obex_def.h"
#include "obex_header.h"

using namespace std;
using namespace OHOS::Bluetooth;
namespace OHOS {
namespace bluetooth {
// Control bytes, consumed from the end of the input in this order (the value bytes of the headers
// are whatever remains at the front):
//   entryCount | (idSelector, lengthSelector) x 8 | findStartSelector | findMaxSelector
static constexpr size_t FUZZ_DATA_LEN = 19;
static constexpr int FUZZ_MAX_ENTRIES = 8;
// Reserved/unknown header ids: they exercise the default branch of the id switch.
static constexpr uint8_t FUZZ_UNKNOWN_HEADER_ID_30 = 0x30;
static constexpr uint8_t FUZZ_UNKNOWN_HEADER_ID_70 = 0x70;
static constexpr uint8_t FUZZ_UNKNOWN_HEADER_ID_B0 = 0xB0;
static constexpr uint8_t FUZZ_UNKNOWN_HEADER_ID_F0 = 0xF0;
// Packet-size samples for FindHeaderEnd(), from "nothing fits" up to the protocol maximum.
static constexpr uint32_t FUZZ_FIND_SIZE_TWO = 2;
static constexpr uint32_t FUZZ_FIND_SIZE_THREE = 3;
static constexpr uint32_t FUZZ_FIND_SIZE_FIVE = 5;
static constexpr uint32_t FUZZ_FIND_SIZE_SIXTEEN = 0x10;
static constexpr uint32_t FUZZ_FIND_SIZE_255 = 0xFF;
static constexpr uint32_t FUZZ_FIND_SIZE_65535 = 0xFFFF;
static constexpr uint32_t FUZZ_FIND_SIZE_MAX = 0xFFFFFFFFU;
static constexpr uint16_t FUZZ_BYTE_MASK = 0xFF;
static constexpr uint16_t FUZZ_DECLARED_LEN_TWO = 2;
// UTF-16BE NAME values: empty, lone byte, embedded terminator, a lone surrogate.
static constexpr uint8_t FUZZ_UTF16_ZERO = 0x00;
static constexpr uint8_t FUZZ_UTF16_A = 0x61;
static constexpr uint8_t FUZZ_UTF16_CJK_30 = 0x30;
static constexpr uint8_t FUZZ_UTF16_CJK_42 = 0x42;
static constexpr uint8_t FUZZ_UTF16_CJK_44 = 0x44;
static constexpr uint8_t FUZZ_UTF16_SURROGATE_HIGH = 0xD8;
static constexpr uint8_t FUZZ_UTF16_SURROGATE_LOW = 0xD7;
static constexpr uint8_t FUZZ_UTF16_FF = 0xFF;
static constexpr uint8_t FUZZ_TYPE_BYTE_A = 0x61;
static constexpr uint8_t FUZZ_TYPE_BYTE_B = 0x62;
// Selector below the table size picks a known header id, anything else is used as the raw id, so
// that all four encodings and the reserved ranges stay reachable.
static constexpr uint8_t FUZZ_KNOWN_HEADER_IDS[] = {
    NAME, TYPE, LENGTH, TIME_ISO_8601, TIME_4_BYTE, DESCRIPTION, TARGET, HTTP, BODY, END_OF_BODY, WHO,
    CONNECTION_ID, APPLICATION_PARAMETER, AUTH_CHALLENGE, AUTH_RESPONSE, OBJECT_CLASS, COUNT,
    SINGLE_RESPONSE_MODE, SINGLE_RESPONSE_MODE_PARAMETER, FUZZ_UNKNOWN_HEADER_ID_30,
    FUZZ_UNKNOWN_HEADER_ID_70, FUZZ_UNKNOWN_HEADER_ID_B0, FUZZ_UNKNOWN_HEADER_ID_F0,
};
static constexpr uint8_t FUZZ_KNOWN_HEADER_ID_COUNT = sizeof(FUZZ_KNOWN_HEADER_IDS) / sizeof(FUZZ_KNOWN_HEADER_IDS[0]);
static constexpr uint8_t FUZZ_MAX_PAYLOAD_LEN = 16;  // modulus: value length 0..15
static constexpr uint8_t FUZZ_LENGTH_OVERSIZE_GAP = 1;
static constexpr uint8_t FUZZ_POOL_FILLER = 0x00;

// How the length field of a UNICODE_TEXT/BYTES header relates to the value bytes that follow.
enum FuzzLengthMode {
    FUZZ_LENGTH_ZERO = 0,   // declared length below HEADER_PREFIX_LENGTH: rejected by ParseBytes()
    FUZZ_LENGTH_ONE,
    FUZZ_LENGTH_TWO,
    FUZZ_LENGTH_EMPTY,      // exactly HEADER_PREFIX_LENGTH: a value without content
    FUZZ_LENGTH_NORMAL,     // HEADER_PREFIX_LENGTH plus the value bytes
    FUZZ_LENGTH_OVERSIZE,   // declares more than the stream holds
    FUZZ_LENGTH_MODE_COUNT,
};

// Total packet sizes handed to FindHeaderEnd(), from "nothing fits" up to the protocol maximum.
// The maximum is spelled out here: obex_socket_device.h, which defines MAX_PACKET_SIZE, is not part
// of this translation unit.
static constexpr uint32_t FUZZ_MAX_PACKET_SIZE = 0xFFFE;
static constexpr uint32_t FUZZ_FIND_MAX_TABLE[] = {
    0, 1, FUZZ_FIND_SIZE_TWO, FUZZ_FIND_SIZE_THREE, FUZZ_FIND_SIZE_FIVE, FUZZ_FIND_SIZE_SIXTEEN,
    FUZZ_FIND_SIZE_255, FUZZ_FIND_SIZE_65535, FUZZ_MAX_PACKET_SIZE, FUZZ_FIND_SIZE_MAX,
};
static constexpr uint8_t FUZZ_FIND_MAX_COUNT = 10;
static constexpr uint32_t FUZZ_FIND_START_RANGE = 3;
static constexpr uint32_t SIZE_HALF_DIVISOR = 2;

static constexpr const char *FUZZ_NAME_TEXT_TABLE[] = {"", "a", "\xE8\x93\x9D\xE7\x89\x99.txt"};
static constexpr uint8_t FUZZ_NAME_TEXT_COUNT = 3;  // the next index selects the long name
static constexpr size_t FUZZ_LONG_NAME_LEN = 200;
static constexpr size_t FUZZ_LONG_BODY_LEN = 300;
static constexpr uint8_t FUZZ_SETTER_FILL = 0x11;
static constexpr uint8_t FUZZ_SRM_DISABLED = 0;
static constexpr uint8_t FUZZ_SRM_ENABLED = 1;
static constexpr uint32_t FUZZ_SETTER_CONNECTION_ID = 0x01020304;
static constexpr uint32_t FUZZ_SETTER_LENGTH = 4096;
static constexpr uint32_t FUZZ_SETTER_COUNT = 3;
static constexpr int FUZZ_SETTER_RECV_TIMEOUT_MS = 5;


static uint8_t NextPoolByte(const std::vector<uint8_t> &pool, size_t &poolPos)
{
    if (poolPos >= pool.size()) {
        return FUZZ_POOL_FILLER;
    }
    return pool[poolPos++];
}

// Appends one OBEX header to the stream, shaped by the two selectors.
static void AppendHeaderEntry(std::vector<uint8_t> &stream, const std::vector<uint8_t> &pool, size_t &poolPos,
    uint8_t idSelector, uint8_t lengthSelector)
{
    const uint8_t headerId =
        (idSelector < FUZZ_KNOWN_HEADER_ID_COUNT) ? FUZZ_KNOWN_HEADER_IDS[idSelector] : idSelector;
    const FuzzLengthMode mode = static_cast<FuzzLengthMode>(lengthSelector % FUZZ_LENGTH_MODE_COUNT);
    const uint8_t valueLen = (lengthSelector / FUZZ_LENGTH_MODE_COUNT) % FUZZ_MAX_PAYLOAD_LEN;
    stream.push_back(headerId);
    switch (headerId & MASK) {
        case BYTE:
            // id + one value byte; the id alone is the truncated form.
            if (mode != FUZZ_LENGTH_ZERO) {
                stream.push_back(NextPoolByte(pool, poolPos));
            }
            return;
        case WORD:
            // id + four value bytes; a shorter value takes the "not enough data" branch.
            if (mode == FUZZ_LENGTH_ZERO || mode == FUZZ_LENGTH_ONE || mode == FUZZ_LENGTH_TWO) {
                for (uint8_t i = 0; i < valueLen % UINT32_LENGTH; i++) {
                    stream.push_back(NextPoolByte(pool, poolPos));
                }
                return;
            }
            for (uint8_t i = 0; i < UINT32_LENGTH; i++) {
                stream.push_back(NextPoolByte(pool, poolPos));
            }
            return;
        default: {
            // UNICODE_TEXT and BYTES share "id + two length bytes + value".
            uint16_t declaredLen = static_cast<uint16_t>(HEADER_PREFIX_LENGTH + valueLen);
            switch (mode) {
                case FUZZ_LENGTH_ZERO:
                    declaredLen = 0;
                    break;
                case FUZZ_LENGTH_ONE:
                    declaredLen = 1;
                    break;
                case FUZZ_LENGTH_TWO:
                    declaredLen = FUZZ_DECLARED_LEN_TWO;
                    break;
                case FUZZ_LENGTH_EMPTY:
                    declaredLen = HEADER_PREFIX_LENGTH;
                    break;
                case FUZZ_LENGTH_OVERSIZE:
                    declaredLen = static_cast<uint16_t>(HEADER_PREFIX_LENGTH + valueLen + FUZZ_LENGTH_OVERSIZE_GAP);
                    break;
                default:
                    break;
            }
            stream.push_back(static_cast<uint8_t>(declaredLen >> BIT_LEN_8));
            stream.push_back(static_cast<uint8_t>(declaredLen & FUZZ_BYTE_MASK));
            if (mode != FUZZ_LENGTH_EMPTY) {
                for (uint8_t i = 0; i < valueLen; i++) {
                    stream.push_back(NextPoolByte(pool, poolPos));
                }
            }
            return;
        }
    }
}

static void LogHeader(const char *tag, ObexHeader &header)
{
    uint16_t bodyLen = 0;
    uint32_t length = 0;
    const std::string name = header.GetName();
    const std::string type = header.GetType();
    (void)header.GetBody(bodyLen);
    const std::vector<uint8_t> endOfBody = header.GetEndOfBody(bodyLen);
    const bool hasLength = header.GetLength(length);
    HILOGI("header %{public}s: name=%{public}s type=%{public}s length=%{public}d hasLength=%{public}d "
           "count=%{public}d connectionId=%{public}d endOfBody=%{public}zu",
        tag, name.c_str(), type.c_str(), length, hasLength, header.GetCount(), header.GetConnectionId(),
        endOfBody.size());
}

// parse -> generate -> parse: every header family goes through both directions.
static void TestHeaderParsing(const std::vector<uint8_t> &stream)
{
    ObexHeader parsed;
    parsed.ParseHeaderValue(stream);
    std::vector<uint8_t> generated;
    parsed.GenerateHeaderValue(generated);
    ObexHeader reparsed;
    reparsed.ParseHeaderValue(generated);
    LogHeader("parsed", parsed);
    LogHeader("reparsed", reparsed);
}

// FindHeaderEnd() with starts before, inside and just past the stream, for every packet size class.
static void TestFindHeaderEnd(const std::vector<uint8_t> &stream, uint8_t startSelector, uint8_t maxSelector)
{
    const uint32_t size = static_cast<uint32_t>(stream.size());
    const uint32_t last = (size == 0) ? 0 : (size - 1);
    const uint32_t starts[] = {0, 1, size / SIZE_HALF_DIVISOR, last, size, size + 1};
    for (size_t s = 0; s < sizeof(starts) / sizeof(starts[0]); s++) {
        for (size_t m = 0; m < FUZZ_FIND_MAX_COUNT; m++) {
            (void)ObexHeader::FindHeaderEnd(stream, starts[s], FUZZ_FIND_MAX_TABLE[m]);
        }
    }
    // And one pair chosen by the fuzz input.
    (void)ObexHeader::FindHeaderEnd(stream, startSelector % (size + FUZZ_FIND_START_RANGE),
        FUZZ_FIND_MAX_TABLE[maxSelector % FUZZ_FIND_MAX_COUNT]);
}

// The value bytes themselves as unstructured header data, the way a peer would send them.
static void TestRawHeaderBytes(const std::vector<uint8_t> &pool)
{
    if (pool.empty()) {
        return;
    }
    ObexHeader raw;
    raw.ParseHeaderValue(pool);
    raw.SetHeader(pool[0], pool);
    (void)raw.GetHeader(pool[0]);
    (void)ObexHeader::FindHeaderEnd(pool, 0, static_cast<uint32_t>(pool.size()));
    (void)ObexHeader::FindHeaderEnd(pool, 0, FUZZ_MAX_PACKET_SIZE);
}

// Raw NAME values, UTF-16BE: odd lengths, an embedded terminator, a lone surrogate.
static void TestHeaderRawNames(ObexHeader &header)
{
    const std::vector<uint8_t> rawNames[] = {
        {FUZZ_UTF16_ZERO},
        {FUZZ_UTF16_ZERO, FUZZ_UTF16_A},
        {FUZZ_UTF16_ZERO, FUZZ_UTF16_A, FUZZ_UTF16_ZERO},
        {FUZZ_UTF16_ZERO, FUZZ_UTF16_A, FUZZ_UTF16_ZERO, FUZZ_UTF16_ZERO},
        {FUZZ_UTF16_CJK_30, FUZZ_UTF16_CJK_42, FUZZ_UTF16_CJK_30, FUZZ_UTF16_CJK_44},
        {FUZZ_UTF16_SURROGATE_HIGH, FUZZ_UTF16_ZERO},
        {FUZZ_UTF16_ZERO, FUZZ_UTF16_SURROGATE_LOW, FUZZ_UTF16_FF, FUZZ_UTF16_FF},
    };
    for (size_t i = 0; i < sizeof(rawNames) / sizeof(rawNames[0]); i++) {
        header.SetHeader(NAME, rawNames[i]);
        (void)header.GetName();
    }
}

// Empty and long BODY/END_OF_BODY values.
static void TestHeaderBodies(ObexHeader &header)
{
    uint16_t bodyLen = 0;
    header.SetBody(std::vector<uint8_t>(), 0);
    (void)header.GetBody(bodyLen);
    header.SetEndOfBody(std::vector<uint8_t>(), 0);
    (void)header.GetEndOfBody(bodyLen);
    header.SetBody(std::vector<uint8_t>(FUZZ_LONG_BODY_LEN, FUZZ_SETTER_FILL), 0);
    (void)header.GetBody(bodyLen);
    header.SetEndOfBody(std::vector<uint8_t>(FUZZ_LONG_BODY_LEN, FUZZ_SETTER_FILL), 0);
    (void)header.GetEndOfBody(bodyLen);
}

// Setters and getters with boundary values: names of every shape, LENGTH/COUNT/CONNECTION_ID with
// too few and too many value bytes, empty and long bodies.
static void TestHeaderSetters(uint8_t seed)
{
    ObexHeader header;
    const uint8_t nameIndex = seed % (FUZZ_NAME_TEXT_COUNT + 1);
    if (nameIndex < FUZZ_NAME_TEXT_COUNT) {
        header.SetName(FUZZ_NAME_TEXT_TABLE[nameIndex]);
    } else {
        header.SetName(std::string(FUZZ_LONG_NAME_LEN, 'x'));
    }
    (void)header.GetName();
    TestHeaderRawNames(header);
    for (size_t valueLen = 0; valueLen <= static_cast<size_t>(UINT32_LENGTH) + 1; valueLen++) {
        const std::vector<uint8_t> value(valueLen, FUZZ_SETTER_FILL);
        header.SetHeader(LENGTH, value);
        uint32_t length = 0;
        (void)header.GetLength(length);
        header.SetHeader(COUNT, value);
        (void)header.GetCount();
        header.SetHeader(CONNECTION_ID, value);
        (void)header.GetConnectionId();
        header.SetHeader(TYPE, value);
        (void)header.GetType();
    }
    // zero bytes are skipped by GetType()
    header.SetHeader(TYPE, {FUZZ_TYPE_BYTE_A, FUZZ_UTF16_ZERO, FUZZ_TYPE_BYTE_B});
    (void)header.GetType();
    TestHeaderBodies(header);
    header.SetSrm(true);
    header.SetSrm(false);
    header.SetSingleResponseMode(FUZZ_SRM_ENABLED);
    header.SetSingleResponseMode(FUZZ_SRM_DISABLED);
    header.SetConnectionId(FUZZ_SETTER_CONNECTION_ID);
    header.SetLength(FUZZ_SETTER_LENGTH);
    header.SetCount(FUZZ_SETTER_COUNT);
    header.SetRecvTimeoutMs(FUZZ_SETTER_RECV_TIMEOUT_MS);
    (void)header.GetRecvTimeoutMs();
    header.SetResponseCode(ResponseCodes::OBEX_HTTP_CONTINUE);
    (void)header.GetResponseCode();
    (void)header.GetHeader(TIME_4_BYTE);  // never set: empty
    std::vector<uint8_t> generated;
    header.GenerateHeaderValue(generated);
    header.Clear();
    (void)header.GetName();
    (void)header.GetCount();
    (void)header.GetResponseCode();
}

// Copy constructor and assignment, including the self-assignment guard.
static void TestHeaderCopy(const ObexHeader &populated)
{
    ObexHeader copied(populated);
    ObexHeader assigned;
    assigned = populated;
    ObexHeader &self = assigned;
    assigned = self;  // the guard must keep the contents
    assigned = copied;
    uint32_t length = 0;
    const bool hasLength = assigned.GetLength(length);
    HILOGI("copy: length=%{public}d hasLength=%{public}d count=%{public}d", length, hasLength,
        assigned.GetCount());
}

bool DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    HILOGI("start");
    if ((data == nullptr) || (size < FUZZ_DATA_LEN)) {
        return false;
    }
    FuzzedDataProvider provider(data, size);
    const int entryCount = provider.ConsumeIntegralInRange<uint8_t>(1, FUZZ_MAX_ENTRIES);
    uint8_t idSelectors[FUZZ_MAX_ENTRIES] = {0};
    uint8_t lengthSelectors[FUZZ_MAX_ENTRIES] = {0};
    for (int i = 0; i < FUZZ_MAX_ENTRIES; i++) {
        idSelectors[i] = provider.ConsumeIntegral<uint8_t>();
        lengthSelectors[i] = provider.ConsumeIntegral<uint8_t>();
    }
    const uint8_t findStartSelector = provider.ConsumeIntegral<uint8_t>();
    const uint8_t findMaxSelector = provider.ConsumeIntegral<uint8_t>();
    const std::vector<uint8_t> pool = provider.ConsumeRemainingBytes<uint8_t>();

    std::vector<uint8_t> stream;
    size_t poolPos = 0;
    for (int i = 0; i < entryCount; i++) {
        AppendHeaderEntry(stream, pool, poolPos, idSelectors[i], lengthSelectors[i]);
    }
    TestHeaderParsing(stream);
    TestFindHeaderEnd(stream, findStartSelector, findMaxSelector);
    TestRawHeaderBytes(pool);
    TestHeaderSetters(findMaxSelector);
    ObexHeader populated;
    populated.SetName("copy");
    populated.SetLength(FUZZ_SETTER_COUNT);
    populated.SetCount(FUZZ_SETTER_COUNT);
    TestHeaderCopy(populated);
    return true;
}
}  // namespace bluetooth
}  // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr) {
        return 0;
    }
    /* Run your code on data */
    PermissionManager::SetAllGranted();
    OHOS::bluetooth::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}
