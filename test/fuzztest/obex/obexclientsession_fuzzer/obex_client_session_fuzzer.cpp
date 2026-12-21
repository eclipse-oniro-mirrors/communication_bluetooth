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

#include <atomic>
#include <cstdint>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "obex_client_session_fuzzer.h"
#include "permission_manager.h"
#include "bluetooth_log.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "../obex_fuzz_utils.h"
#include "obex_def.h"
#include "obex_header.h"
#include "obex_client_session.h"
#include "obex_response_handler.h"

using namespace std;
using namespace OHOS::Bluetooth;
namespace OHOS {
namespace bluetooth {
// Control bytes, consumed from the end of the input in this order (the response stream is whatever
// remains at the front):
//   socketType | mtu | recvTimeout | srmEnabled | opCount |
//   (opKind, requestMask) x 4 | getWithWriter | getMaxIterations | fileLen | nullBodyHeader | sendMtu |
//   shutdownWrite | byteSeed
static constexpr size_t FUZZ_DATA_LEN = 20;
static constexpr int FUZZ_MAX_OPS = 4;
static constexpr int FUZZ_GET_ITERATIONS_MAX = 4;
static constexpr int FUZZ_PATH_MAX_UNITS = 4;
static constexpr size_t FUZZ_PUT_BODY_LEN = 24;
static constexpr size_t FUZZ_EVENT_LEN = 12;
static constexpr int FUZZ_SEND_ROUNDS = 8;
static constexpr size_t FUZZ_SEND_READER_LEN = 300;
static constexpr uint8_t FUZZ_SEND_READER_FILL = 0x5A;
static constexpr size_t FUZZ_SEND_BODY_HEADER_LEN = 4;

static constexpr SocketType FUZZ_SOCKET_TYPE_TABLE[] = {
    SocketType::TYPE_RFCOMM,
    SocketType::TYPE_L2CAP,
    SocketType::TYPE_L2CAP_LE,
};
static constexpr uint8_t FUZZ_SOCKET_TYPE_COUNT = 3;
// Small MTUs make "response longer than the MTU" and the sliced L2CAP reads reachable. The largest
// value stays well below the protocol maximum: it is also the size of the L2CAP receive buffer the
// transport allocates for every session.
static constexpr uint32_t FUZZ_MTU_MAX = 0x1000;
static constexpr uint32_t FUZZ_MTU_TABLE[] = {16, 64, 255, 256, 512, FUZZ_MTU_MAX};
static constexpr uint8_t FUZZ_MTU_COUNT = 6;
// A positive timeout takes the poll() based receive path of the transport.
static constexpr int FUZZ_RECV_TIMEOUT_TABLE[] = {0, 1, 5, 20};
static constexpr uint8_t FUZZ_RECV_TIMEOUT_COUNT = 4;
static constexpr uint64_t FUZZ_FILE_LEN_TABLE[] = {0, 1, 16, 300};
static constexpr uint8_t FUZZ_FILE_LEN_COUNT = 4;
// 3 leaves no room for body data: the read of the body fails. Smaller values are left out on
// purpose: ObexClientSendObject keeps its packet length in a uint64_t, so for an MTU below
// HEADER_PREFIX_LENGTH "mtu - HEADER_PREFIX_LENGTH" turns into a length of about 2^64 bytes.
static constexpr uint32_t FUZZ_SEND_MTU_TABLE[] = {3, 16, 64, 255};
static constexpr uint8_t FUZZ_SEND_MTU_COUNT = 4;

enum FuzzClientOp {
    FUZZ_CLIENT_OP_PUT = 0,
    FUZZ_CLIENT_OP_PUT_FINAL,
    FUZZ_CLIENT_OP_GET,
    FUZZ_CLIENT_OP_SET_PATH,
    FUZZ_CLIENT_OP_ABORT,
    FUZZ_CLIENT_OP_SEND_EVENT,
    FUZZ_CLIENT_OP_COUNT,
};

// requestMask bits: what goes into the request.
static constexpr uint8_t FUZZ_REQUEST_NAME = 1 << 0;
static constexpr uint8_t FUZZ_REQUEST_TYPE = 1 << 1;
static constexpr uint8_t FUZZ_REQUEST_LENGTH = 1 << 2;
static constexpr uint8_t FUZZ_REQUEST_COUNT = 1 << 3;
static constexpr uint8_t FUZZ_REQUEST_CONNECTION_ID = 1 << 4;
static constexpr uint8_t FUZZ_REQUEST_SRM = 1 << 5;
static constexpr uint8_t FUZZ_REQUEST_BODY = 1 << 6;
static constexpr uint8_t FUZZ_REQUEST_LONG_NAME = 1 << 7;  // a longer random NAME instead of a short one
static constexpr uint32_t FUZZ_REQUEST_LENGTH_VALUE = 1024;
static constexpr uint32_t FUZZ_REQUEST_COUNT_VALUE = 1;
static constexpr uint32_t FUZZ_REQUEST_CONNECTION_ID_VALUE = 0x01020304;
static constexpr size_t FUZZ_REQUEST_NAME_LEN = 4;
static constexpr size_t FUZZ_REQUEST_LONG_NAME_LEN = 32;

// Linear congruential generator, so that request payloads need no extra bytes of the input.
static constexpr uint32_t FUZZ_LCG_MULTIPLIER = 1103515245U;
static constexpr uint32_t FUZZ_LCG_INCREMENT = 12345U;
static constexpr uint32_t FUZZ_LCG_SHIFT = 16;
static constexpr uint32_t FUZZ_LCG_SEED_MULTIPLIER = 0x9E3779B9U;
static constexpr uint32_t FUZZ_LCG_SEED_OFFSET = 1U;
static constexpr int FUZZ_BYTE_SHIFT = 8;
static constexpr uint32_t FUZZ_BYTE_MASK = 0xFF;

struct FuzzClientConfig {
    SocketType socketType = SocketType::TYPE_RFCOMM;
    uint32_t maxPacketSize = 0;
    int recvTimeoutMs = 0;
    bool srmEnabled = false;
    int opCount = 0;
    uint8_t opKinds[FUZZ_MAX_OPS] = {0};
    uint8_t requestMasks[FUZZ_MAX_OPS] = {0};
    bool getWithWriter = false;
    uint8_t getMaxIterations = 0;
    uint8_t fileLenIndex = 0;
    bool nullBodyHeader = false;
    uint8_t sendMtuIndex = 0;
    bool shutdownWrite = false;
    uint8_t byteSeed = 0;
};

// ObexResponseHandler that counts what the session reported back.
class FuzzResponseHandler final : public ObexResponseHandler {
public:
    FuzzResponseHandler() = default;
    // ObexResponseHandler has no virtual destructor, so the destructor of a derived class must not
    // be marked override. Deletion goes through std::shared_ptr, which knows the real type.
    ~FuzzResponseHandler() = default;

    void OnConnectResp(ObexHeader &, uint8_t) override
    {
        connectCount_++;
    }

    void OnPutDateAvailableResp(ObexHeader &, uint8_t) override
    {
        putCount_++;
    }

    void OnGetDateAvailableResp(ObexHeader &, uint8_t) override
    {
        getCount_++;
    }

    void OnDisConnectResp(ObexHeader &, uint8_t) override
    {
        disconnectCount_++;
    }

    void OnAbortResp() override
    {
        abortCount_++;
    }

    int connectCount_ = 0;
    int putCount_ = 0;
    int getCount_ = 0;
    int disconnectCount_ = 0;
    int abortCount_ = 0;
};

static FuzzClientConfig ReadConfig(FuzzedDataProvider &provider)
{
    FuzzClientConfig config;
    config.socketType =
        FUZZ_SOCKET_TYPE_TABLE[provider.ConsumeIntegralInRange<uint8_t>(0, FUZZ_SOCKET_TYPE_COUNT - 1)];
    config.maxPacketSize = FUZZ_MTU_TABLE[provider.ConsumeIntegral<uint8_t>() % FUZZ_MTU_COUNT];
    config.recvTimeoutMs =
        FUZZ_RECV_TIMEOUT_TABLE[provider.ConsumeIntegralInRange<uint8_t>(0, FUZZ_RECV_TIMEOUT_COUNT - 1)];
    config.srmEnabled = provider.ConsumeBool();
    config.opCount = provider.ConsumeIntegralInRange<uint8_t>(1, FUZZ_MAX_OPS);
    for (int i = 0; i < FUZZ_MAX_OPS; i++) {
        config.opKinds[i] = provider.ConsumeIntegral<uint8_t>() % FUZZ_CLIENT_OP_COUNT;
        config.requestMasks[i] = provider.ConsumeIntegral<uint8_t>();
    }
    config.getWithWriter = provider.ConsumeBool();
    config.getMaxIterations = provider.ConsumeIntegralInRange<uint8_t>(0, FUZZ_GET_ITERATIONS_MAX);
    config.fileLenIndex = provider.ConsumeIntegralInRange<uint8_t>(0, FUZZ_FILE_LEN_COUNT - 1);
    config.nullBodyHeader = provider.ConsumeBool();
    config.sendMtuIndex = provider.ConsumeIntegralInRange<uint8_t>(0, FUZZ_SEND_MTU_COUNT - 1);
    config.shutdownWrite = provider.ConsumeBool();
    config.byteSeed = provider.ConsumeIntegral<uint8_t>();
    return config;
}

static uint8_t NextFuzzByte(uint32_t &state)
{
    state = state * FUZZ_LCG_MULTIPLIER + FUZZ_LCG_INCREMENT;
    return static_cast<uint8_t>((state >> FUZZ_LCG_SHIFT) & FUZZ_BYTE_MASK);
}

static std::vector<uint8_t> MakeFuzzBytes(uint32_t &state, size_t len)
{
    std::vector<uint8_t> bytes;
    bytes.reserve(len);
    for (size_t i = 0; i < len; i++) {
        bytes.push_back(NextFuzzByte(state));
    }
    return bytes;
}

static void DecorateRequest(ObexHeader &request, uint8_t mask, uint32_t &state)
{
    if (mask & FUZZ_REQUEST_NAME) {
        // Arbitrary bytes: the product converts the name from UTF-8 to UTF-16, malformed input included.
        const size_t nameLen = (mask & FUZZ_REQUEST_LONG_NAME) ? FUZZ_REQUEST_LONG_NAME_LEN
                                                               : FUZZ_REQUEST_NAME_LEN;
        const std::vector<uint8_t> nameBytes = MakeFuzzBytes(state, nameLen);
        request.SetName(std::string(nameBytes.begin(), nameBytes.end()));
    }
    if (mask & FUZZ_REQUEST_TYPE) {
        request.SetHeader(TYPE, {'x', '-', 'f', 'u', 'z', 'z'});
    }
    if (mask & FUZZ_REQUEST_LENGTH) {
        request.SetLength(FUZZ_REQUEST_LENGTH_VALUE);
    }
    if (mask & FUZZ_REQUEST_COUNT) {
        request.SetCount(FUZZ_REQUEST_COUNT_VALUE);
    }
    if (mask & FUZZ_REQUEST_CONNECTION_ID) {
        request.SetConnectionId(FUZZ_REQUEST_CONNECTION_ID_VALUE);
    }
    if (mask & FUZZ_REQUEST_SRM) {
        request.SetSrm(true);
    }
}

static void RunClientConnect(const FuzzClientConfig &config, const std::shared_ptr<ObexClientSession> &session,
    uint32_t &state)
{
    ObexHeader request;
    ObexHeader response;
    response.SetRecvTimeoutMs(config.recvTimeoutMs);
    DecorateRequest(request, config.requestMasks[0], state);
    session->isSupportSrm_ = false;
    session->Connect(request, response);
}

static void RunClientDisconnect(const FuzzClientConfig &config, const std::shared_ptr<ObexClientSession> &session,
    uint32_t &state)
{
    ObexHeader request;
    ObexHeader response;
    response.SetRecvTimeoutMs(config.recvTimeoutMs);
    DecorateRequest(request, config.requestMasks[0], state);
    session->DisConnect(request, response);
}

static void RunClientOp(const FuzzClientConfig &config, int index, const std::shared_ptr<ObexClientSession> &session,
    uint32_t &state)
{
    const uint8_t mask = config.requestMasks[index];
    ObexHeader request;
    ObexHeader response;
    response.SetRecvTimeoutMs(config.recvTimeoutMs);
    DecorateRequest(request, mask, state);
    // With SRM announced, SendRequest() returns right after writing a PUT, before reading a response.
    session->isSupportSrm_ = (mask & FUZZ_REQUEST_SRM) != 0;
    switch (config.opKinds[index]) {
        case FUZZ_CLIENT_OP_PUT:
        case FUZZ_CLIENT_OP_PUT_FINAL: {
            std::vector<uint8_t> body = MakeFuzzBytes(state, FUZZ_PUT_BODY_LEN);
            if ((mask & FUZZ_REQUEST_BODY) == 0) {
                body.clear();  // empty body: the Put() branch without body data
            }
            session->Put(request, response, config.opKinds[index] == FUZZ_CLIENT_OP_PUT_FINAL, body);
            break;
        }
        case FUZZ_CLIENT_OP_GET: {
            // Without a writer Get() only receives the first response.
            std::shared_ptr<ObexBodyObject> writer;
            if (config.getWithWriter) {
                writer = std::make_shared<FuzzMemoryBody>();
            }
            (void)session->Get(request, response, writer, config.getMaxIterations);
            break;
        }
        case FUZZ_CLIENT_OP_SET_PATH: {
            // Zero units give the empty path branch of SetPath().
            const int pathUnits = mask % (FUZZ_PATH_MAX_UNITS + 1);
            std::u16string path;
            for (int i = 0; i < pathUnits; i++) {
                const uint8_t high = NextFuzzByte(state);
                const uint8_t low = NextFuzzByte(state);
                path.push_back(static_cast<char16_t>((high << FUZZ_BYTE_SHIFT) | low));
            }
            const uint8_t flags = NextFuzzByte(state);
            session->SetPath(flags, path, response);
            break;
        }
        case FUZZ_CLIENT_OP_ABORT:
            session->Abort(request, response);
            break;
        case FUZZ_CLIENT_OP_SEND_EVENT: {
            const std::vector<uint8_t> eventBytes = MakeFuzzBytes(state, FUZZ_EVENT_LEN);
            session->SendEvent(request, std::string(eventBytes.begin(), eventBytes.end()));
            break;
        }
        default:
            break;
    }
}

// ObexClientSendObject over the in-memory body reader: the done, empty header and failed read
// branches.
static void TestSendObject(const FuzzClientConfig &config, const std::shared_ptr<ObexClientSession> &session)
{
    auto reader = std::make_shared<FuzzMemoryBody>();
    reader->Fill(FUZZ_SEND_READER_FILL, FUZZ_SEND_READER_LEN);
    std::shared_ptr<ObexHeader> bodyHeader;
    if (!config.nullBodyHeader) {
        bodyHeader = std::make_shared<ObexHeader>();
        bodyHeader->SetBody(std::vector<uint8_t>(FUZZ_SEND_BODY_HEADER_LEN, FUZZ_SEND_READER_FILL), 0);
    }
    std::shared_ptr<ObexClientSendObject> sendObject =
        session->CreateSendObject(bodyHeader, reader, FUZZ_SEND_MTU_TABLE[config.sendMtuIndex],
            FUZZ_FILE_LEN_TABLE[config.fileLenIndex]);
    if (sendObject == nullptr) {
        return;
    }
    sendObject->SetBusy(true);
    (void)sendObject->IsBusy();
    (void)session->GetSendObject();
    (void)sendObject->GetBodyHeaderReq();
    size_t bodyBytes = 0;
    for (int i = 0; i < FUZZ_SEND_ROUNDS && !sendObject->IsDone(); i++) {
        const std::vector<uint8_t> bodyData = sendObject->GetSendFileBodyData();
        bodyBytes += bodyData.size();
    }
    sendObject->SetBusy(false);
    HILOGI("send object: done=%{public}d busy=%{public}d bodyBytes=%{public}zu", sendObject->IsDone() != 0,
        sendObject->IsBusy() != 0, bodyBytes);
    session->FreeSendObject();
    (void)session->GetSendObject();
}

static void TestSessionAccessors(const std::shared_ptr<ObexClientSession> &session)
{
    session->SetBusy(true);
    (void)session->IsBusy();
    session->SetBusy(false);
    session->SetLastOpeId(OBEX_OPCODE_GET_FINAL);
    (void)session->GetLastOpeId();
    session->SetLastRespCd(ResponseCodes::OBEX_HTTP_OK);
    (void)session->GetLastRespCd();
    (void)session->GetRemoteAddress();
    (void)session->GetMaxTxPackageSize();
    (void)session->GetTransportMaxTxPackageSize();
    session->SetSrmEnabled(false);
    (void)session->IsSrmEnabled();
}

// A session without a transport: CloseTransport() and SetPath() must take their nullptr branches.
static void TestNullTransportSession()
{
    std::shared_ptr<FuzzResponseHandler> handler = std::make_shared<FuzzResponseHandler>();
    ObexClientSession session(nullptr, handler);
    session.CloseTransport();
    ObexHeader response;
    session.SetPath(0, u"", response);
}

// A send object that is already done: the second read takes the early return branch.
static void TestSendObjectDoneBranch()
{
    std::shared_ptr<FuzzResponseHandler> handler = std::make_shared<FuzzResponseHandler>();
    ObexClientSession session(nullptr, handler);
    std::shared_ptr<ObexHeader> bodyHeader = std::make_shared<ObexHeader>();
    bodyHeader->SetBody(std::vector<uint8_t>(FUZZ_SEND_BODY_HEADER_LEN, FUZZ_SEND_READER_FILL), 0);
    std::shared_ptr<ObexClientSendObject> sendObject =
        session.CreateSendObject(bodyHeader, std::make_shared<FuzzMemoryBody>(), FUZZ_SEND_MTU_TABLE[1], 0);
    if (sendObject == nullptr) {
        return;
    }
    (void)sendObject->GetSendFileBodyData();  // fileLen == 0: sets isDone_
    (void)sendObject->GetSendFileBodyData();  // early return on isDone_
}

bool DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    HILOGI("start");
    if ((data == nullptr) || (size < FUZZ_DATA_LEN)) {
        return false;
    }
    FuzzedDataProvider provider(data, size);
    const FuzzClientConfig config = ReadConfig(provider);
    const std::vector<uint8_t> script = provider.ConsumeRemainingBytes<uint8_t>();

    FuzzObexStream stream(script, config.socketType, config.maxPacketSize);
    if (!stream.IsValid()) {
        return false;
    }
    if (config.shutdownWrite) {
        // Requests can no longer be written: SendRequest() reports that through OnAbortResp().
        shutdown(stream.GetFd(), SHUT_WR);
    }
    std::shared_ptr<ObexServerTransport> transport = stream.MakeTransport();
    if (transport == nullptr) {
        return false;
    }
    std::shared_ptr<FuzzResponseHandler> responseHandler = std::make_shared<FuzzResponseHandler>();
    std::shared_ptr<ObexClientSession> session = std::make_shared<ObexClientSession>(transport, responseHandler);
    session->SetSrmEnabled(config.srmEnabled);
    uint32_t state = static_cast<uint32_t>(config.byteSeed) * FUZZ_LCG_SEED_MULTIPLIER + FUZZ_LCG_SEED_OFFSET;
    RunClientConnect(config, session, state);
    for (int i = 0; i < config.opCount; i++) {
        RunClientOp(config, i, session, state);
    }
    RunClientDisconnect(config, session, state);
    TestSendObject(config, session);
    TestSendObjectDoneBranch();
    TestSessionAccessors(session);
    session->CloseTransport();
    TestNullTransportSession();
    HILOGI("sentinel: connect=%{public}d put=%{public}d get=%{public}d disconnect=%{public}d abort=%{public}d",
        responseHandler->connectCount_, responseHandler->putCount_, responseHandler->getCount_,
        responseHandler->disconnectCount_, responseHandler->abortCount_);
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
    return 0;
}
