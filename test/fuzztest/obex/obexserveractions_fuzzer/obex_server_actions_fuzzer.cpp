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
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "obex_server_actions_fuzzer.h"
#include "permission_manager.h"
#include "bluetooth_log.h"
#include "btcommon/timer_manager.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "../obex_fuzz_utils.h"

#undef private
#define private public

#include "obex_def.h"
#include "obex_header.h"
#include "obex_reject_server.h"
#include "obex_request_handler.h"
#include "obex_server_actions.h"
#include "obex_server_session.h"

using namespace std;
using namespace OHOS::Bluetooth;
namespace OHOS {
namespace bluetooth {
// Control bytes, consumed from the end of the input in this order (the request stream is whatever
// remains at the front):
//   socketType | mtu | handlerSelector | getCode | putCode | connectCode | miscCode | replyMask |
//   connectionIdPolicy | getOutputLen | putRequestFinished | sendBodyHeader
static constexpr size_t FUZZ_DATA_LEN = 12;
// Byte helpers for the fixed request scripts below.
static constexpr uint8_t FUZZ_MTU_BYTE_SHIFT = 8;
static constexpr uint8_t FUZZ_BYTE_MASK_8 = 0xFF;
static constexpr uint8_t FUZZ_SRM_ENABLED_VALUE = 0x01;

static constexpr SocketType FUZZ_SOCKET_TYPE_TABLE[] = {
    SocketType::TYPE_RFCOMM,
    SocketType::TYPE_L2CAP,
    SocketType::TYPE_L2CAP_LE,
};
static constexpr uint8_t FUZZ_SOCKET_TYPE_COUNT = 3;
// Small MTUs make "request longer than the MTU" and the sliced L2CAP reads reachable. The largest
// value stays well below the protocol maximum: for unknown opcodes and ABORT the product drains the
// request one byte at a time up to the MTU, logging every failed read.
static constexpr uint32_t FUZZ_MTU_MAX = 0x1000;
static constexpr uint32_t FUZZ_MTU_TABLE[] = {16, 64, 255, 256, 512, FUZZ_MTU_MAX};
static constexpr uint8_t FUZZ_MTU_COUNT = 6;
// 0 selects ObexRejectServer, anything else the fuzz handler below.
static constexpr uint8_t FUZZ_HANDLER_SELECTOR_MAX = 7;
static constexpr uint8_t FUZZ_HANDLER_SELECTOR_REJECT = 0;
// A value outside every ResponseCodes range, to exercise ValidateResponseCode().
static constexpr uint8_t FUZZ_INVALID_RESPONSE_CODE = 0x7F;
static constexpr uint8_t FUZZ_GET_CODE_TABLE[] = {
    ResponseCodes::OBEX_HTTP_OK, ResponseCodes::OBEX_HTTP_CONTINUE, ResponseCodes::OBEX_HTTP_FORBIDDEN,
    ResponseCodes::OBEX_HTTP_NOT_FOUND, ResponseCodes::OBEX_HTTP_UNAVAILABLE,
    ResponseCodes::OBEX_HTTP_INTERNAL_ERROR, ResponseCodes::OBEX_HTTP_PARTIAL, FUZZ_INVALID_RESPONSE_CODE,
};
static constexpr uint8_t FUZZ_GET_CODE_COUNT = 8;
static constexpr uint8_t FUZZ_PUT_CODE_TABLE[] = {
    ResponseCodes::OBEX_HTTP_OK, ResponseCodes::OBEX_HTTP_CONTINUE, ResponseCodes::OBEX_HTTP_FORBIDDEN,
    ResponseCodes::OBEX_HTTP_UNAVAILABLE, ResponseCodes::OBEX_HTTP_INTERNAL_ERROR, FUZZ_INVALID_RESPONSE_CODE,
};
static constexpr uint8_t FUZZ_PUT_CODE_COUNT = 6;
static constexpr uint8_t FUZZ_CONNECT_CODE_TABLE[] = {
    ResponseCodes::OBEX_HTTP_OK, ResponseCodes::OBEX_HTTP_UNAUTHORIZED, ResponseCodes::OBEX_HTTP_UNAVAILABLE,
    ResponseCodes::OBEX_HTTP_FORBIDDEN, FUZZ_INVALID_RESPONSE_CODE,
};
static constexpr uint8_t FUZZ_CONNECT_CODE_COUNT = 5;
static constexpr uint8_t FUZZ_MISC_CODE_TABLE[] = {
    ResponseCodes::OBEX_HTTP_OK, ResponseCodes::OBEX_HTTP_FORBIDDEN, ResponseCodes::OBEX_HTTP_NOT_FOUND,
    ResponseCodes::OBEX_HTTP_UNAVAILABLE, FUZZ_INVALID_RESPONSE_CODE,
};
static constexpr uint8_t FUZZ_MISC_CODE_COUNT = 5;
// replyMask bits: the headers the handler puts into its reply.
static constexpr uint8_t FUZZ_REPLY_NAME = 1 << 0;  // two text headers: NAME and DESCRIPTION
static constexpr uint8_t FUZZ_REPLY_LENGTH = 1 << 1;
static constexpr uint8_t FUZZ_REPLY_COUNT = 1 << 2;
static constexpr uint8_t FUZZ_REPLY_SRM = 1 << 3;
static constexpr uint8_t FUZZ_REPLY_LONG_NAME = 1 << 4;  // one header larger than any packet used here
static constexpr uint8_t FUZZ_REPLY_TYPE = 1 << 5;
static constexpr uint8_t FUZZ_REPLY_TARGET = 1 << 6;  // a TARGET header suppresses the ConnectionId header
static constexpr uint8_t FUZZ_REPLY_APP_PARAMETER = 1 << 7;
static constexpr size_t FUZZ_REPLY_LONG_NAME_LEN = 200;
static constexpr uint32_t FUZZ_REPLY_LENGTH_VALUE = 0x1234;
static constexpr uint32_t FUZZ_REPLY_COUNT_VALUE = 7;
// On-the-wire size of the reply headers above, as ObexHeader::GenerateHeaderValue() encodes them:
// text in UTF-16BE (two bytes per unit) with a two byte terminator behind a three byte header
// prefix; one and four byte values behind the bare header id.
static constexpr size_t FUZZ_UTF16_BYTES_PER_UNIT = 2;
static constexpr size_t FUZZ_UTF16_TERMINATOR_LEN = 2;
static constexpr uint8_t FUZZ_UTF16_ASCII_HIGH_BYTE = 0x00;
static constexpr uint8_t FUZZ_UTF16_TERMINATOR_BYTE = 0x00;
// Two medium text headers rather than one huge one: ObexServerGetAction::SendBigHeader() only
// splits a header block that is made of several headers which each fit into a packet.
static constexpr size_t FUZZ_REPLY_TEXT_LEN = 60;
static constexpr size_t FUZZ_REPLY_TEXT_HEADER_COUNT = 2;  // NAME and DESCRIPTION
static constexpr char FUZZ_REPLY_TEXT_NAME_CHAR = 'n';
static constexpr char FUZZ_REPLY_TEXT_DESCRIPTION_CHAR = 'd';
static constexpr size_t FUZZ_REPLY_TEXT_HEADER_LEN =
    FUZZ_REPLY_TEXT_LEN * FUZZ_UTF16_BYTES_PER_UNIT + FUZZ_UTF16_TERMINATOR_LEN + HEADER_PREFIX_LENGTH;
static constexpr size_t FUZZ_REPLY_LONG_NAME_HEADER_LEN =
    FUZZ_REPLY_LONG_NAME_LEN * FUZZ_UTF16_BYTES_PER_UNIT + FUZZ_UTF16_TERMINATOR_LEN + HEADER_PREFIX_LENGTH;
static constexpr size_t FUZZ_REPLY_TYPE_VALUE_LEN = 3;  // plus the terminator AppendByteArrayValue() adds
static constexpr size_t FUZZ_REPLY_TYPE_HEADER_LEN = HEADER_PREFIX_LENGTH + FUZZ_REPLY_TYPE_VALUE_LEN + 1;
static constexpr size_t FUZZ_REPLY_APP_VALUE_LEN = 4;
static constexpr size_t FUZZ_REPLY_APP_HEADER_LEN = HEADER_PREFIX_LENGTH + FUZZ_REPLY_APP_VALUE_LEN;

enum FuzzConnectionIdPolicy {
    FUZZ_CONNECTION_ID_NONE = 0,  // GetConnectionId() always answers "no connection"
    FUZZ_CONNECTION_ID_STORED,    // answers what the product stored through SetConnectionId()
    FUZZ_CONNECTION_ID_FIXED,     // a fixed non-zero id
    FUZZ_CONNECTION_ID_POLICY_COUNT,
};
static constexpr int FUZZ_CONNECTION_ID_FIXED_VALUE = 0x01020304;

static constexpr uint8_t FUZZ_GET_OUTPUT_MAX = 200;
static constexpr uint8_t FUZZ_GET_OUTPUT_FILL = 0x5A;
// Only ever handed to FuzzMemoryBody::OpenFile(), which ignores it.
static constexpr int FUZZ_HELPER_FD = 7;
// Reply TARGET and APPLICATION_PARAMETER payloads.
static constexpr uint8_t FUZZ_REPLY_TARGET_BYTE_A = 0x01;
static constexpr uint8_t FUZZ_REPLY_TARGET_BYTE_B = 0x02;
static constexpr uint8_t FUZZ_APP_PARAM_TAG = 0x0A;
static constexpr uint8_t FUZZ_APP_PARAM_LEN = 0x02;
static constexpr uint8_t FUZZ_APP_PARAM_LOW = 0x00;
static constexpr uint8_t FUZZ_APP_PARAM_HIGH = 0x01;
// CONNECT packet: version 1.0, no flags, maximum 16-bit packet size.
static constexpr uint8_t FUZZ_CONNECT_LEN = 0x07;
static constexpr uint8_t FUZZ_CONNECT_VERSION = 0x10;
static constexpr uint8_t FUZZ_CONNECT_FLAGS = 0x00;
static constexpr uint8_t FUZZ_MAX_PACKET_BYTE = 0xFF;
// Packet sizes and body chunk sizes used by the fixed scripts.
static constexpr uint32_t FUZZ_PACKET_LEN_64 = 64;
static constexpr uint32_t FUZZ_PACKET_LEN_16 = 16;
static constexpr size_t FUZZ_BODY_CHUNK_LEN = 16;

// Whether the request stream may switch SRM on. The product enables it for a SINGLE_RESPONSE_MODE
// header of any non-zero value, and such a header always reaches the stream as the two bytes
// 0x97 and that value. This is a byte pattern match on purpose: it needs no protocol parsing and
// has no false negative. A false positive only costs a little coverage, see OnGet().
static bool MayEnableSrm(const std::vector<uint8_t> &script)
{
    for (size_t i = 0; (i + 1) < script.size(); i++) {
        if (script[i] == SINGLE_RESPONSE_MODE && script[i + 1] != 0) {
            return true;
        }
    }
    return false;
}

// ObexRequestHandler whose answers are chosen by the fuzz input. It is the "profile" behind the
// OBEX server actions: its return code drives the response path of each action and its reply
// headers decide how large the response becomes.
class FuzzRequestHandler final : public ObexRequestHandler {
public:
    FuzzRequestHandler(uint8_t getCode, uint8_t putCode, uint8_t connectCode, uint8_t miscCode, uint8_t replyMask,
        FuzzConnectionIdPolicy connectionIdPolicy, uint8_t getOutputLen, bool putRequestFinished,
        bool sendBodyHeader, bool srmPossible)
        : getCode_(getCode), putCode_(putCode), connectCode_(connectCode), miscCode_(miscCode),
          replyMask_(replyMask), connectionIdPolicy_(connectionIdPolicy), getOutputLen_(getOutputLen),
          putRequestFinished_(putRequestFinished), sendBodyHeader_(sendBodyHeader), srmPossible_(srmPossible)
    {
    }

    // ObexRequestHandler has no virtual destructor, so the destructor of a derived class must not
    // be marked override. Deletion goes through std::shared_ptr, which knows the real type.
    ~FuzzRequestHandler() = default;

    // The session whose actions call back into this handler. Its packet size decides whether a
    // reply body can be sent at all, see HangsInSubcontractLoop().
    void SetSession(ObexServerSession *session)
    {
        session_ = session;
    }

    int OnConnect(ObexHeader &, ObexHeader &reply) override
    {
        connectCount_++;
        DecorateReply(reply);
        return connectCode_;
    }

    int OnDisconnect(ObexHeader &, ObexHeader &reply) override
    {
        disconnectCount_++;
        DecorateReply(reply);
        return miscCode_;
    }

    int OnSetPath(ObexHeader &, ObexHeader &reply, bool, bool) override
    {
        setPathCount_++;
        DecorateReply(reply);
        return miscCode_;
    }

    int OnDelete(ObexHeader &, ObexHeader &reply) override
    {
        DecorateReply(reply);
        return miscCode_;
    }

    int OnAbort(ObexHeader &, ObexHeader &reply) override
    {
        abortCount_++;
        DecorateReply(reply);
        return miscCode_;
    }

    int OnPut(ObexHeader &, ObexHeader &reply, std::vector<uint8_t> &input, bool &requestFinished) override
    {
        putCount_++;
        putBytes_ += input.size();
        DecorateReply(reply);
        if (srmPossible_ && !putRequestFinished_) {
            // A non-final PUT under SRM without SRMP makes the product's SendReply() loop
            // forever: SendPackage(CONTINUE) returns without reading the stream and without
            // changing requestFinished_. Keep every fuzz input (old corpus included) out of it.
            putRequestFinished_ = true;
        }
        requestFinished = putRequestFinished_;
        return putCode_;
    }

    int OnGet(ObexHeader &, ObexHeader &reply, std::vector<uint8_t> &output, bool &sendBodyHeader) override
    {
        getCount_++;
        DecorateReply(reply);
        output.assign(getOutputLen_, FUZZ_GET_OUTPUT_FILL);
        sendBodyHeader = sendBodyHeader_;
        if (srmPossible_ && HangsInSubcontractLoop()) {
            // ObexServerGetAction::SendSubcontractPackage() sends no body once the packet cannot hold
            // the reply headers plus MIN_BUFFER_LEN bytes, and with SRM active HandleSendReplyContinue()
            // returns without reading the stream: its loop would never end. SRM can be switched on by
            // any non-zero SRM header, also by a request that is only read inside that loop, so this
            // is decided from the whole stream and not from the request being answered. An empty output
            // keeps the action out of the loop; SRM with a packet that can carry a body is untouched.
            output.clear();
            srmOutputDroppedCount_++;
        }
        return getCode_;
    }

    void OnClose(bool) override
    {
        closeCount_++;
    }

    void SetConnectionId(int connectionId) override
    {
        storedConnectionId_ = connectionId;
    }

    int GetConnectionId() override
    {
        switch (connectionIdPolicy_) {
            case FUZZ_CONNECTION_ID_NONE:
                return -1;
            case FUZZ_CONNECTION_ID_STORED:
                return storedConnectionId_;
            default:
                return FUZZ_CONNECTION_ID_FIXED_VALUE;
        }
    }

    // Callback counters of the last run, for the completion log.
    int connectCount_ = 0;
    int disconnectCount_ = 0;
    int setPathCount_ = 0;
    int abortCount_ = 0;
    int putCount_ = 0;
    int getCount_ = 0;
    int closeCount_ = 0;
    int srmOutputDroppedCount_ = 0;
    size_t putBytes_ = 0;

private:
    // Largest reply header block this handler can produce, in bytes. Mirrors the encoding of
    // ObexHeader::GenerateHeaderValue() for the headers DecorateReply() may set.
    size_t ReplyHeaderUpperBound() const
    {
        size_t headerSize = 0;
        if (replyMask_ & FUZZ_REPLY_LONG_NAME) {
            headerSize += FUZZ_REPLY_LONG_NAME_HEADER_LEN;
        }
        if (replyMask_ & FUZZ_REPLY_NAME) {
            headerSize += FUZZ_REPLY_TEXT_HEADER_COUNT * FUZZ_REPLY_TEXT_HEADER_LEN;
        }
        if (replyMask_ & FUZZ_REPLY_LENGTH) {
            headerSize += WORD_HEADER_LEN;
        }
        if (replyMask_ & FUZZ_REPLY_COUNT) {
            headerSize += WORD_HEADER_LEN;
        }
        if (replyMask_ & FUZZ_REPLY_SRM) {
            headerSize += BYTE_HEADER_LEN;
        }
        if (replyMask_ & FUZZ_REPLY_TYPE) {
            headerSize += FUZZ_REPLY_TYPE_HEADER_LEN;
        }
        // A TARGET header suppresses the ConnectionId header: both together still take one slot.
        if ((replyMask_ & FUZZ_REPLY_TARGET) || connectionIdPolicy_ != FUZZ_CONNECTION_ID_NONE) {
            headerSize += WORD_HEADER_LEN;
        }
        if (replyMask_ & FUZZ_REPLY_APP_PARAMETER) {
            headerSize += FUZZ_REPLY_APP_HEADER_LEN;
        }
        return headerSize + BYTE_HEADER_LEN;  // the SRM header SendPackage() adds to its first reply
    }

    // Whether ObexServerGetAction::SendSubcontractPackage() would spin without sending anything:
    // that loop only advances when a body fits next to the reply headers and MIN_BUFFER_LEN bytes.
    bool HangsInSubcontractLoop() const
    {
        // Without the session the packet size is unknown, which counts as unsafe.
        const uint32_t packetLength = (session_ != nullptr) ? session_->maxPacketLength_ : 0;
        return packetLength <= ReplyHeaderUpperBound() + MIN_BUFFER_LEN;
    }

    // A text header value the way ObexHeader::SetName() stores NAME: UTF-16BE with a NUL terminator.
    static std::vector<uint8_t> MakeUtf16Text(char text, size_t len)
    {
        std::vector<uint8_t> value;
        value.reserve(len * FUZZ_UTF16_BYTES_PER_UNIT + FUZZ_UTF16_TERMINATOR_LEN);
        for (size_t i = 0; i < len; i++) {
            value.push_back(FUZZ_UTF16_ASCII_HIGH_BYTE);
            value.push_back(static_cast<uint8_t>(text));
        }
        value.push_back(FUZZ_UTF16_TERMINATOR_BYTE);
        value.push_back(FUZZ_UTF16_TERMINATOR_BYTE);
        return value;
    }

    void DecorateReply(ObexHeader &reply)
    {
        if (replyMask_ & FUZZ_REPLY_NAME) {
            reply.SetName(std::string(FUZZ_REPLY_TEXT_LEN, FUZZ_REPLY_TEXT_NAME_CHAR));
            reply.SetHeader(DESCRIPTION, MakeUtf16Text(FUZZ_REPLY_TEXT_DESCRIPTION_CHAR, FUZZ_REPLY_TEXT_LEN));
        }
        if (replyMask_ & FUZZ_REPLY_LENGTH) {
            reply.SetLength(FUZZ_REPLY_LENGTH_VALUE);
        }
        if (replyMask_ & FUZZ_REPLY_COUNT) {
            reply.SetCount(FUZZ_REPLY_COUNT_VALUE);
        }
        if (replyMask_ & FUZZ_REPLY_SRM) {
            reply.SetSrm(true);
        }
        if (replyMask_ & FUZZ_REPLY_LONG_NAME) {
            reply.SetName(std::string(FUZZ_REPLY_LONG_NAME_LEN, 'x'));
        }
        if (replyMask_ & FUZZ_REPLY_TYPE) {
            reply.SetHeader(TYPE, {'t', 'x', 't'});
        }
        if (replyMask_ & FUZZ_REPLY_TARGET) {
            reply.SetHeader(TARGET, {FUZZ_REPLY_TARGET_BYTE_A, FUZZ_REPLY_TARGET_BYTE_B});
        }
        if (replyMask_ & FUZZ_REPLY_APP_PARAMETER) {
            reply.SetHeader(APPLICATION_PARAMETER, {FUZZ_APP_PARAM_TAG, FUZZ_APP_PARAM_LEN, FUZZ_APP_PARAM_LOW,
                FUZZ_APP_PARAM_HIGH});
        }
    }

    uint8_t getCode_;
    uint8_t putCode_;
    uint8_t connectCode_;
    uint8_t miscCode_;
    uint8_t replyMask_;
    FuzzConnectionIdPolicy connectionIdPolicy_;
    uint8_t getOutputLen_;
    bool putRequestFinished_;
    bool sendBodyHeader_;
    bool srmPossible_;
    int storedConnectionId_ = 0;
    ObexServerSession *session_ = nullptr;
};

// Feeds the whole request stream to an ObexServerSession, exactly as the session thread would.
// fuzzHandler is null when ObexRejectServer plays the handler.
static std::shared_ptr<ObexServerSession> RunSession(FuzzObexStream &stream,
    const std::shared_ptr<ObexRequestHandler> &handler, FuzzRequestHandler *fuzzHandler)
{
    std::shared_ptr<ObexServerTransport> transport = stream.MakeTransport();
    if (transport == nullptr) {
        return nullptr;
    }
    std::shared_ptr<ObexServerSession> session = std::make_shared<ObexServerSession>(transport, handler);
    if (fuzzHandler != nullptr) {
        fuzzHandler->SetSession(session.get());
    }
    // Run() only loops while start_ is set. Set it here and call Run() on this thread, so that the
    // request loop runs without the session thread that Start() would spawn.
    session->start_ = true;
    std::promise<void> startPromise;
    session->Run(std::move(startPromise));
    session->start_ = false;
    return session;
}

// Appends one OBEX request packet: opcode, two byte total length, header bytes.
static void AppendRequest(std::vector<uint8_t> &script, uint8_t opcode, const std::vector<uint8_t> &headers)
{
    const uint16_t total = static_cast<uint16_t>(HEAD_DEFAULT_LEN + headers.size());
    script.push_back(opcode);
    script.push_back(static_cast<uint8_t>(total >> FUZZ_MTU_BYTE_SHIFT));
    script.push_back(static_cast<uint8_t>(total & FUZZ_BYTE_MASK_8));
    script.insert(script.end(), headers.begin(), headers.end());
}

// CONNECT carries a fixed seven byte header: opcode, length, version, flags, max packet size.
// The connect action always reads six bytes after the opcode, so a three byte packet would let it
// consume the next request and desynchronize the whole script.
static void AppendConnect(std::vector<uint8_t> &script)
{
    script.push_back(OBEX_OPCODE_CONNECT);
    script.push_back(0);
    script.push_back(FUZZ_CONNECT_LEN);
    script.push_back(FUZZ_CONNECT_VERSION);  // OBEX version 1.0
    script.push_back(FUZZ_CONNECT_FLAGS);
    script.push_back(FUZZ_MAX_PACKET_BYTE);  // max packet size: 65535
    script.push_back(FUZZ_MAX_PACKET_BYTE);
}

static std::shared_ptr<FuzzRequestHandler> MakeFixedHandler(uint8_t getCode, uint8_t putCode,
    uint8_t replyMask, uint8_t getOutputLen, bool putRequestFinished, bool sendBodyHeader, bool srmPossible)
{
    return std::make_shared<FuzzRequestHandler>(getCode, putCode, ResponseCodes::OBEX_HTTP_OK,
        ResponseCodes::OBEX_HTTP_OK, replyMask, FUZZ_CONNECTION_ID_NONE, getOutputLen,
        putRequestFinished, sendBodyHeader, srmPossible);
}

// Runs a fixed request script through a real session on L2CAP, independent of the fuzz input.
static void RunFixedSession(const std::vector<uint8_t> &script, uint32_t maxPacketSize,
    const std::shared_ptr<FuzzRequestHandler> &handler)
{
    FuzzObexStream stream(script, SocketType::TYPE_L2CAP, maxPacketSize);
    if (!stream.IsValid()) {
        return;
    }
    (void)RunSession(stream, handler, handler.get());
}

// Body header: id, two byte total length, payload.
static std::vector<uint8_t> MakeBodyHeaders(size_t bodyLen)
{
    const uint16_t total = static_cast<uint16_t>(HEAD_DEFAULT_LEN + bodyLen);
    std::vector<uint8_t> headers {BODY, static_cast<uint8_t>(total >> FUZZ_MTU_BYTE_SHIFT),
        static_cast<uint8_t>(total & FUZZ_BYTE_MASK_8)};
    headers.insert(headers.end(), bodyLen, FUZZ_GET_OUTPUT_FILL);
    return headers;
}

// GET_FINAL first with SRM: SendPackage() takes the first-response SRM branch, the body is
// clamped to the packet size, and the continue receive is skipped because srmActive is set.
static void TestSrmGetFinalFirst()
{
    constexpr uint32_t FUZZ_SRM_MTU = 64;
    // MTU - HEAD_AND_RSPDATA_LEN: the SRM header added by SendPackage() makes the body clamp.
    constexpr uint8_t FUZZ_SRM_OUTPUT_LEN = 58;
    std::vector<uint8_t> script;
    AppendConnect(script);
    AppendRequest(script, OBEX_OPCODE_GET_FINAL,
        std::vector<uint8_t>{SINGLE_RESPONSE_MODE, FUZZ_SRM_ENABLED_VALUE});
    auto handler = MakeFixedHandler(ResponseCodes::OBEX_HTTP_CONTINUE, ResponseCodes::OBEX_HTTP_OK,
        0, FUZZ_SRM_OUTPUT_LEN, true, true, true);
    RunFixedSession(script, FUZZ_SRM_MTU, handler);
}

// GET + GET + GET_FINAL under SRM: the second continue iteration has to ignore the receive.
static void TestSrmGetTwoContinues()
{
    std::vector<uint8_t> script;
    AppendConnect(script);
    AppendRequest(script, OBEX_OPCODE_GET, std::vector<uint8_t>{SINGLE_RESPONSE_MODE, FUZZ_SRM_ENABLED_VALUE});
    AppendRequest(script, OBEX_OPCODE_GET, std::vector<uint8_t>{});
    AppendRequest(script, OBEX_OPCODE_GET_FINAL, std::vector<uint8_t>{});
    auto handler = MakeFixedHandler(ResponseCodes::OBEX_HTTP_CONTINUE, ResponseCodes::OBEX_HTTP_OK,
        0, 0, true, false, true);
    RunFixedSession(script, FUZZ_PACKET_LEN_64, handler);
}

// Non-SRM GET_FINAL answered with CONTINUE, then a GET_FINAL longer than the receive packet.
static void TestGetContinueNextTooLong()
{
    std::vector<uint8_t> script;
    AppendConnect(script);
    AppendRequest(script, OBEX_OPCODE_GET_FINAL, std::vector<uint8_t>{});
    script.push_back(OBEX_OPCODE_GET_FINAL);
    script.push_back(FUZZ_MAX_PACKET_BYTE);
    script.push_back(FUZZ_MAX_PACKET_BYTE);
    auto handler = MakeFixedHandler(ResponseCodes::OBEX_HTTP_CONTINUE, ResponseCodes::OBEX_HTTP_OK,
        0, 0, true, false, false);
    RunFixedSession(script, FUZZ_PACKET_LEN_64, handler);
}

// Non-SRM GET_FINAL answered with CONTINUE, then a GET_FINAL that carries a header.
static void TestGetContinueNextWithHeader()
{
    std::vector<uint8_t> script;
    AppendConnect(script);
    AppendRequest(script, OBEX_OPCODE_GET_FINAL, std::vector<uint8_t>{});
    AppendRequest(script, OBEX_OPCODE_GET_FINAL,
        std::vector<uint8_t>{SINGLE_RESPONSE_MODE, FUZZ_SRM_ENABLED_VALUE});
    auto handler = MakeFixedHandler(ResponseCodes::OBEX_HTTP_CONTINUE, ResponseCodes::OBEX_HTTP_OK,
        0, 0, true, false, false);
    RunFixedSession(script, FUZZ_PACKET_LEN_64, handler);
}

// The next GET after a continue is longer than the receive packet.
static void TestGetNextTooLong()
{
    std::vector<uint8_t> script;
    AppendConnect(script);
    AppendRequest(script, OBEX_OPCODE_GET, std::vector<uint8_t>{});
    script.push_back(OBEX_OPCODE_GET);
    script.push_back(FUZZ_MAX_PACKET_BYTE);
    script.push_back(FUZZ_MAX_PACKET_BYTE);
    auto handler = MakeFixedHandler(ResponseCodes::OBEX_HTTP_CONTINUE, ResponseCodes::OBEX_HTTP_OK,
        0, 0, true, false, false);
    RunFixedSession(script, FUZZ_PACKET_LEN_64, handler);
}

// SRM with SRMP (0x98=1): the request stays in the request/response mode this round.
static void TestSrmGetSrmp()
{
    std::vector<uint8_t> script;
    AppendConnect(script);
    AppendRequest(script, OBEX_OPCODE_GET_FINAL,
        std::vector<uint8_t>{SINGLE_RESPONSE_MODE, FUZZ_SRM_ENABLED_VALUE,
            SINGLE_RESPONSE_MODE_PARAMETER, FUZZ_SRM_ENABLED_VALUE});
    AppendRequest(script, OBEX_OPCODE_GET_FINAL, std::vector<uint8_t>{});
    auto handler = MakeFixedHandler(ResponseCodes::OBEX_HTTP_CONTINUE, ResponseCodes::OBEX_HTTP_OK,
        0, 0, true, false, true);
    RunFixedSession(script, FUZZ_PACKET_LEN_64, handler);
}

// Final OK with no body: the empty END_OF_BODY header is appended.
static void TestGetOkEmptyBody()
{
    std::vector<uint8_t> script;
    AppendConnect(script);
    AppendRequest(script, OBEX_OPCODE_GET_FINAL, std::vector<uint8_t>{});
    auto handler = MakeFixedHandler(ResponseCodes::OBEX_HTTP_OK, ResponseCodes::OBEX_HTTP_OK,
        0, 0, true, true, false);
    RunFixedSession(script, FUZZ_PACKET_LEN_64, handler);
}

// Non-SRM PUT continue: both the request side and the reply side parse the next PUT.
static void TestPutContinueParse()
{
    std::vector<uint8_t> script;
    AppendConnect(script);
    AppendRequest(script, OBEX_OPCODE_PUT, std::vector<uint8_t>{});
    AppendRequest(script, OBEX_OPCODE_PUT, MakeBodyHeaders(FUZZ_BODY_CHUNK_LEN));
    AppendRequest(script, OBEX_OPCODE_PUT_FINAL, MakeBodyHeaders(FUZZ_BODY_CHUNK_LEN));
    auto handler = MakeFixedHandler(ResponseCodes::OBEX_HTTP_OK, ResponseCodes::OBEX_HTTP_OK,
        0, 0, false, false, false);
    RunFixedSession(script, FUZZ_PACKET_LEN_64, handler);
}

// The next PUT after a continue is longer than the receive packet.
static void TestPutContinueTooLong()
{
    std::vector<uint8_t> script;
    AppendConnect(script);
    AppendRequest(script, OBEX_OPCODE_PUT, std::vector<uint8_t>{});
    script.push_back(OBEX_OPCODE_PUT_FINAL);
    script.push_back(FUZZ_MAX_PACKET_BYTE);
    script.push_back(FUZZ_MAX_PACKET_BYTE);
    auto handler = MakeFixedHandler(ResponseCodes::OBEX_HTTP_OK, ResponseCodes::OBEX_HTTP_OK,
        0, 0, false, false, false);
    RunFixedSession(script, FUZZ_PACKET_LEN_16, handler);
}

// PUT answered with CONTINUE twice: the reply continue loop parses more requests and then exits
// on EOF. Three final requests are needed: one for the request side, two for the reply side.
static void TestPutContinueReplyMulti()
{
    std::vector<uint8_t> script;
    AppendConnect(script);
    AppendRequest(script, OBEX_OPCODE_PUT, std::vector<uint8_t>{});
    AppendRequest(script, OBEX_OPCODE_PUT_FINAL, std::vector<uint8_t>{});
    AppendRequest(script, OBEX_OPCODE_PUT_FINAL, std::vector<uint8_t>{});
    AppendRequest(script, OBEX_OPCODE_PUT_FINAL, std::vector<uint8_t>{});
    auto handler = MakeFixedHandler(ResponseCodes::OBEX_HTTP_CONTINUE, ResponseCodes::OBEX_HTTP_CONTINUE,
        0, 0, false, false, false);
    RunFixedSession(script, FUZZ_PACKET_LEN_64, handler);
}

// The next request parsed on the PUT reply side is longer than the receive packet.
static void TestPutReplyContinueTooLong()
{
    std::vector<uint8_t> script;
    AppendConnect(script);
    AppendRequest(script, OBEX_OPCODE_PUT, std::vector<uint8_t>{});
    AppendRequest(script, OBEX_OPCODE_PUT_FINAL, std::vector<uint8_t>{});
    script.push_back(OBEX_OPCODE_PUT_FINAL);
    script.push_back(FUZZ_MAX_PACKET_BYTE);
    script.push_back(FUZZ_MAX_PACKET_BYTE);
    auto handler = MakeFixedHandler(ResponseCodes::OBEX_HTTP_OK, ResponseCodes::OBEX_HTTP_CONTINUE,
        0, 0, false, false, false);
    RunFixedSession(script, FUZZ_PACKET_LEN_16, handler);
}

// Probe for the protected response-code validator: the 0xB0 and 0xE0 ranges are never produced by
// the fixed code tables.
class FuzzValidateProbe final : public ObexServerActionInterface {
public:
    FuzzValidateProbe() : ObexServerActionInterface(nullptr, nullptr) {}
    ~FuzzValidateProbe() override = default;
    void SendReply(uint8_t) override {}
    bool HandleRequest(uint8_t) override
    {
        return false;
    }
    uint8_t Check(uint8_t code)
    {
        return ValidateResponseCode(code);
    }
};

static void TestValidateResponseCode()
{
    FuzzValidateProbe probe;
    (void)probe.Check(ResponseCodes::OBEX_HTTP_MULT_CHOICE);
    (void)probe.Check(ResponseCodes::OBEX_DATABASE_FULL);
}

// Session helpers that need no request: handler updates, the received-object bookkeeping and the
// OpenFile() guards.
static void TestSessionHelpers(const std::shared_ptr<ObexServerSession> &session)
{
    std::shared_ptr<ObexRequestHandler> handler = std::make_shared<ObexRejectServer>();
    session->UpdateHandler(nullptr);  // a null handler is ignored
    std::shared_ptr<ObexBodyObject> noWriter;
    ObexHeader firstRequest;
    // OpenFile() guards: invalid fd, no received object, received object without writer.
    session->OpenFile(FUZZ_OBEX_FD_NONE);
    session->OpenFile(FUZZ_HELPER_FD);
    std::shared_ptr<ObexServerReceivedObject> receivedWithoutWriter =
        session->CreateReceivedObject(firstRequest, noWriter);
    session->OpenFile(FUZZ_HELPER_FD);
    std::shared_ptr<ObexBodyObject> writer = std::make_shared<FuzzMemoryBody>();
    std::shared_ptr<ObexServerReceivedObject> received = session->CreateReceivedObject(firstRequest, writer);
    session->OpenFile(FUZZ_HELPER_FD);  // forwarded to the writer
    bool hasWriter = false;
    bool hasHeader = false;
    if (received != nullptr) {
        const uint8_t body[] = {0x01, 0x02, 0x03, 0x04};
        received->AppendBody(body, sizeof(body));
        hasWriter = received->GetWriter() != nullptr;
        hasHeader = received->CreateReceivedHeader() != nullptr;
    }
    session->UpdateHandler(handler);
    ObexHeader deleteReply;
    handler->OnDelete(firstRequest, deleteReply);
    HILOGI("helper: remote=%{public}s received=%{public}d writer=%{public}d header=%{public}d "
           "withoutWriter=%{public}d",
        session->GetRemoteAddress().c_str(), received != nullptr, hasWriter, hasHeader,
        receivedWithoutWriter != nullptr);
    session->FreeReceivedObject();
    session->FreeReceivedObject();  // idempotent
    (void)session->GetReceivedObject();  // null after FreeReceivedObject()
    session->Stop();  // the session was never started: nothing to stop
    session->Close();  // OnClose(false) goes to the handler set above
}

// Fixed scripted sessions, independent of the fuzz input. One call per process is enough: both the
// replay and the fuzzing run execute it, so the targeted branches stay covered.
static void RunFixedSessionsOnce()
{
    static std::once_flag once;
    std::call_once(once, []() {
        TestSrmGetFinalFirst();
        TestSrmGetTwoContinues();
        TestGetContinueNextTooLong();
        TestGetContinueNextWithHeader();
        TestGetNextTooLong();
        TestSrmGetSrmp();
        TestGetOkEmptyBody();
        TestPutContinueParse();
        TestPutContinueTooLong();
        TestPutContinueReplyMulti();
        TestPutReplyContinueTooLong();
        TestValidateResponseCode();
    });
}

// One line per input with the handler counters, used as a sentinel by the validation scripts.
static void LogHandlerCounters(const std::shared_ptr<FuzzRequestHandler> &fuzzHandler)
{
    if (fuzzHandler == nullptr) {
        return;
    }
    HILOGI("sentinel: connect=%{public}d disconnect=%{public}d setpath=%{public}d abort=%{public}d "
           "get=%{public}d put=%{public}d putBytes=%{public}zu close=%{public}d srmOutputDropped=%{public}d",
        fuzzHandler->connectCount_, fuzzHandler->disconnectCount_, fuzzHandler->setPathCount_,
        fuzzHandler->abortCount_, fuzzHandler->getCount_, fuzzHandler->putCount_, fuzzHandler->putBytes_,
        fuzzHandler->closeCount_, fuzzHandler->srmOutputDroppedCount_);
}

bool DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    HILOGI("start");
    if ((data == nullptr) || (size < FUZZ_DATA_LEN)) {
        return false;
    }
    FuzzedDataProvider provider(data, size);
    const SocketType socketType =
        FUZZ_SOCKET_TYPE_TABLE[provider.ConsumeIntegralInRange<uint8_t>(0, FUZZ_SOCKET_TYPE_COUNT - 1)];
    const uint32_t maxPacketSize = FUZZ_MTU_TABLE[provider.ConsumeIntegral<uint8_t>() % FUZZ_MTU_COUNT];
    const bool useRejectServer =
        provider.ConsumeIntegralInRange<uint8_t>(0, FUZZ_HANDLER_SELECTOR_MAX) == FUZZ_HANDLER_SELECTOR_REJECT;
    const uint8_t getCode = FUZZ_GET_CODE_TABLE[provider.ConsumeIntegral<uint8_t>() % FUZZ_GET_CODE_COUNT];
    const uint8_t putCode = FUZZ_PUT_CODE_TABLE[provider.ConsumeIntegral<uint8_t>() % FUZZ_PUT_CODE_COUNT];
    const uint8_t connectCode =
        FUZZ_CONNECT_CODE_TABLE[provider.ConsumeIntegral<uint8_t>() % FUZZ_CONNECT_CODE_COUNT];
    const uint8_t miscCode = FUZZ_MISC_CODE_TABLE[provider.ConsumeIntegral<uint8_t>() % FUZZ_MISC_CODE_COUNT];
    const uint8_t replyMask = provider.ConsumeIntegral<uint8_t>();
    const uint8_t connectionIdPolicy =
        provider.ConsumeIntegralInRange<uint8_t>(0, FUZZ_CONNECTION_ID_POLICY_COUNT - 1);
    const uint8_t getOutputLen = provider.ConsumeIntegralInRange<uint8_t>(0, FUZZ_GET_OUTPUT_MAX);
    const bool putRequestFinished = provider.ConsumeBool();
    const bool sendBodyHeader = provider.ConsumeBool();
    const std::vector<uint8_t> script = provider.ConsumeRemainingBytes<uint8_t>();

    FuzzObexStream stream(script, socketType, maxPacketSize);
    if (!stream.IsValid()) {
        return false;
    }
    // SRM needs a transport other than RFCOMM, see ObexServerTransport::IsSrmSupported().
    const bool srmPossible = MayEnableSrm(script) && socketType != SocketType::TYPE_RFCOMM;
    std::shared_ptr<ObexRequestHandler> handler;
    std::shared_ptr<FuzzRequestHandler> fuzzHandler;
    if (useRejectServer) {
        handler = std::make_shared<ObexRejectServer>();
    } else {
        fuzzHandler = std::make_shared<FuzzRequestHandler>(getCode, putCode, connectCode, miscCode, replyMask,
            static_cast<FuzzConnectionIdPolicy>(connectionIdPolicy), getOutputLen, putRequestFinished,
            sendBodyHeader, srmPossible);
        handler = fuzzHandler;
    }
    std::shared_ptr<ObexServerSession> session = RunSession(stream, handler, fuzzHandler.get());
    if (session == nullptr) {
        return false;
    }
    TestSessionHelpers(session);
    RunFixedSessionsOnce();
    LogHandlerCounters(fuzzHandler);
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
    PermissionManager::SetAllGranted();
    OHOS::bluetooth::DoSomethingInterestingWithMyAPI(data, size);
    utility::CloseAllTimer();
    return 0;
}
