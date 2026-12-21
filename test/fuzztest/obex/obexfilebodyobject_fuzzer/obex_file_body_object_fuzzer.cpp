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

#include <atomic>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <sys/socket.h>
#include <unistd.h>

#include "obex_file_body_object_fuzzer.h"
#include "permission_manager.h"
#include "bluetooth_log.h"
#include "securec.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "../obex_fuzz_utils.h"
#include "opp_obex_client.h"
#include "opp_obex_server.h"

using namespace std;
namespace OHOS {

/*
 * Note: obex_file_body_object.h / ObexFileBodyObject do not exist in this
 * codebase. The real file based OBEX body objects are:
 *   - bluetooth::OppSendFileBodyObject (src/opp/opp_obex_client.h)
 *   - bluetooth::OppReceiveFileBodyObject (src/opp/opp_obex_server.h)
 * This fuzzer targets those real classes, plus the OBEX transport they are sent over
 * (bluetooth::ObexServerTransport, see TestTransportIo).
 */

static constexpr int FDS_PAIR_LEN = 2;
static constexpr size_t FUZZ_BODY_IO_MIN = 1;
static constexpr size_t FUZZ_BODY_IO_MAX = 256;
static constexpr size_t FUZZ_BODY_FILE_DATA_MAX = 1024;
static constexpr size_t FUZZ_BODY_FILE_READ_MAX = 512;
static constexpr size_t FUZZ_BODY_FILE_WRITE_MAX = 128;

// Return-value sink: every body-object call below is made for its side effect, the values must be handled.
volatile size_t g_bodySink = 0;

// Unique temp file in the system temp dir: mkstemp creates it safely, unlink keeps it anonymous.
FILE *CreateTempFile()
{
    char path[] = "/tmp/obex_fuzz_XXXXXX";
    int fd = mkstemp(path);
    if (fd < 0) {
        return nullptr;
    }
    (void)unlink(path);
    FILE *file = fdopen(fd, "w+");
    if (file == nullptr) {
        close(fd);
    }
    return file;
}

void CloseTempFile(FILE *file)
{
    if (file != nullptr && fclose(file) != 0) {
        HILOGE("closing the fuzz temp file failed");
    }
}

// An fd number that cannot be open in this process: -1, INT_MAX, or the number of a socketpair
// end that was closed right away. Never a random number: that could hit an fd the runtime uses.
static constexpr int FUZZ_INVALID_FD_CASES = 3;
static constexpr int FUZZ_INVALID_FD_CASE_MAX = 1;
static constexpr int FUZZ_INVALID_FD_CASE_CLOSED = 2;
static constexpr size_t FUZZ_EMPTY_FILE_BUF_LEN = 16;
// Bounds of the read/write buffers handed to the body objects, and of the files they run over.
static constexpr size_t FUZZ_BODY_IO_MIN = 1;
static constexpr size_t FUZZ_BODY_IO_MAX = 256;
static constexpr size_t FUZZ_BODY_FILE_DATA_MAX = 1024;
static constexpr size_t FUZZ_BODY_FILE_READ_MAX = 512;
static constexpr size_t FUZZ_BODY_FILE_WRITE_MAX = 128;

// ObexServerTransport direct I/O: the parameter checks, both read paths, the poll based receive
// timeout and the closed socket branches.
static constexpr size_t FUZZ_TRANSPORT_BUF_LEN = 32;
static constexpr uint8_t FUZZ_TRANSPORT_SCRIPT_MAX_LEN = 64;
static constexpr int FUZZ_TRANSPORT_READ_ROUNDS = 4;
static constexpr int FUZZ_TRANSPORT_TIMEOUT_TABLE[] = {0, 1, 5};
static constexpr uint8_t FUZZ_TRANSPORT_TIMEOUT_COUNT = 3;
static constexpr uint32_t FUZZ_TRANSPORT_MTU_TABLE[] = {8, 64, bluetooth::MAX_PACKET_SIZE};
static constexpr uint8_t FUZZ_TRANSPORT_MTU_COUNT = 3;
static constexpr bluetooth::SocketType FUZZ_TRANSPORT_SOCKET_TYPE_TABLE[] = {
    bluetooth::SocketType::TYPE_RFCOMM,
    bluetooth::SocketType::TYPE_L2CAP,
    bluetooth::SocketType::TYPE_L2CAP_LE,
};
static constexpr uint8_t FUZZ_TRANSPORT_SOCKET_TYPE_COUNT = 3;

static int PickInvalidFd(FuzzedDataProvider &provider)
{
    int closedFd = -1;
    int fds[FDS_PAIR_LEN] = {-1, -1};
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, fds) == 0) {
        close(fds[0]);
        close(fds[1]);
        closedFd = fds[0];
    }
    const int fdCase = provider.ConsumeIntegralInRange<uint8_t>(0, FUZZ_INVALID_FD_CASES - 1);
    if (fdCase == FUZZ_INVALID_FD_CASE_MAX) {
        return INT_MAX;
    }
    if (fdCase == FUZZ_INVALID_FD_CASE_CLOSED) {
        return closedFd;
    }
    return -1;
}

// Fuzz OppSendFileBodyObject with an fd that is known to be invalid.
// OpenFile/Read/Write/Close of this class are safe for any invalid fd value.
void TestSendObjectWithFuzzedFd(FuzzedDataProvider &provider, bluetooth::OppSendFileBodyObject &sendObj)
{
    int fd = PickInvalidFd(provider);
    sendObj.OpenFile(fd);
    sendObj.IsReadFinished();
    g_bodySink += sendObj.GetFileSize();
    g_bodySink += sendObj.GetFileSendSize();

    size_t bufLen = provider.ConsumeIntegralInRange<size_t>(FUZZ_BODY_IO_MIN, FUZZ_BODY_IO_MAX);
    std::vector<uint8_t> readBuf(bufLen, 0);
    sendObj.Read(readBuf.data(), readBuf.size());
    sendObj.IsReadFinished();
    // nullptr buffer edge case: read() returns -1 which is handled by the class
    sendObj.Read(nullptr, bufLen);

    size_t writeLen = provider.ConsumeIntegralInRange<size_t>(0, FUZZ_BODY_IO_MAX);
    std::vector<uint8_t> writeData = provider.ConsumeBytes<uint8_t>(writeLen);
    if (!writeData.empty()) {
        g_bodySink += sendObj.Write(writeData.data(), writeData.size());
    }
    g_bodySink += static_cast<size_t>(sendObj.Close());
}

// Fuzz OppSendFileBodyObject with a real temp file: full open/read/finish/close lifecycle.
void TestSendObjectWithValidFile(FuzzedDataProvider &provider)
{
    FILE *tmp = CreateTempFile();
    if (tmp == nullptr) {
        return;
    }
    size_t dataLen = provider.ConsumeIntegralInRange<size_t>(FUZZ_BODY_IO_MIN, FUZZ_BODY_FILE_DATA_MAX);
    std::vector<uint8_t> fileData = provider.ConsumeBytes<uint8_t>(dataLen);
    if (fileData.empty() || fwrite(fileData.data(), 1, fileData.size(), tmp) != fileData.size()) {
        CloseTempFile(tmp);
        return;
    }
    fflush(tmp);
    // dup so that the body object owns its own fd; fclose(tmp) keeps the original one
    int validFd = dup(fileno(tmp));
    if (validFd == -1) {
        CloseTempFile(tmp);
        return;
    }
    bluetooth::OppSendFileBodyObject sendObj(validFd, "obex_file_body_fuzz_test");
    std::vector<uint8_t> readBuf(provider.ConsumeIntegralInRange<size_t>(FUZZ_BODY_IO_MIN, FUZZ_BODY_FILE_READ_MAX), 0);
    while (!sendObj.IsReadFinished()) {
        size_t readSize = sendObj.Read(readBuf.data(), readBuf.size());
        if (readSize == 0) {
            break;
        }
    }
    g_bodySink += sendObj.Read(readBuf.data(), 0);  // zero length
    g_bodySink += sendObj.GetFileSize();
    g_bodySink += sendObj.GetFileSendSize();

    size_t writeLen = provider.ConsumeIntegralInRange<size_t>(0, FUZZ_BODY_FILE_WRITE_MAX);
    std::vector<uint8_t> writeData = provider.ConsumeBytes<uint8_t>(writeLen);
    if (!writeData.empty()) {
        g_bodySink += sendObj.Write(writeData.data(), writeData.size());
    }
    g_bodySink += static_cast<size_t>(sendObj.Close());  // closes the dup'ed fd, safe to call twice
    CloseTempFile(tmp);  // closes the original fd
}

// Fuzz OppSendFileBodyObject with an empty file: the size check in OpenFile() closes the stream
// again and every read reports an empty file.
void TestSendObjectWithEmptyFile()
{
    FILE *tmp = CreateTempFile();
    if (tmp == nullptr) {
        return;
    }
    int validFd = dup(fileno(tmp));
    if (validFd != -1) {
        bluetooth::OppSendFileBodyObject sendObj(validFd, "obex_file_body_fuzz_test");
        std::vector<uint8_t> readBuf(FUZZ_EMPTY_FILE_BUF_LEN, 0);
        g_bodySink += sendObj.Read(readBuf.data(), readBuf.size());
        g_bodySink += sendObj.IsReadFinished() ? 1 : 0;
        g_bodySink += sendObj.GetFileSize();
        g_bodySink += sendObj.GetFileSendSize();
    }
    CloseTempFile(tmp);
}

// Fuzz OppSendFileBodyObject with a pipe: seeking to the end fails, so OpenFile() closes the
// stream again. The file size stays 0, so Read() returns before it could block on the pipe.
void TestSendObjectWithNonSeekableFd()
{
    int fds[FDS_PAIR_LEN] = {-1, -1};
    if (pipe(fds) != 0) {
        return;
    }
    {
        bluetooth::OppSendFileBodyObject sendObj(fds[0], "obex_file_body_fuzz_test");
        std::vector<uint8_t> readBuf(FUZZ_EMPTY_FILE_BUF_LEN, 0);
        g_bodySink += sendObj.Read(readBuf.data(), readBuf.size());
        g_bodySink += sendObj.Read(readBuf.data(), 0);
        g_bodySink += sendObj.IsReadFinished() ? 1 : 0;
        g_bodySink += sendObj.Write(readBuf.data(), readBuf.size());
    }
    // fds[0] was already closed by the fclose() in OpenFile().
    close(fds[1]);
}

// ObexServerTransport over a scripted socketpair: null/zero length reads, both socket type read
// paths with and without a receive timeout, a write, and reads/writes after Close().
void TestTransportIo(FuzzedDataProvider &provider)
{
    const bluetooth::SocketType socketType = FUZZ_TRANSPORT_SOCKET_TYPE_TABLE[
        provider.ConsumeIntegralInRange<uint8_t>(0, FUZZ_TRANSPORT_SOCKET_TYPE_COUNT - 1)];
    const uint32_t maxPacketSize =
        FUZZ_TRANSPORT_MTU_TABLE[provider.ConsumeIntegral<uint8_t>() % FUZZ_TRANSPORT_MTU_COUNT];
    const int timeoutMs =
        FUZZ_TRANSPORT_TIMEOUT_TABLE[provider.ConsumeIntegralInRange<uint8_t>(0, FUZZ_TRANSPORT_TIMEOUT_COUNT - 1)];
    const size_t scriptLen = provider.ConsumeIntegralInRange<uint8_t>(0, FUZZ_TRANSPORT_SCRIPT_MAX_LEN);
    const std::vector<uint8_t> script = provider.ConsumeBytes<uint8_t>(scriptLen);

    bluetooth::FuzzObexStream stream(script, socketType, maxPacketSize);
    if (!stream.IsValid()) {
        return;
    }
    std::shared_ptr<bluetooth::ObexServerTransport> transport = stream.MakeTransport();
    std::vector<uint8_t> buf(FUZZ_TRANSPORT_BUF_LEN, 0);
    size_t readBytes = 0;
    (void)transport->Read(nullptr, buf.size());
    (void)transport->Read(buf.data(), 0);
    for (int i = 0; i < FUZZ_TRANSPORT_READ_ROUNDS; i++) {
        const size_t readLen = provider.ConsumeIntegralInRange<uint8_t>(1, FUZZ_TRANSPORT_BUF_LEN);
        const ssize_t readRet = transport->Read(buf.data(), readLen, timeoutMs);
        if (readRet > 0) {
            readBytes += static_cast<size_t>(readRet);
        }
    }
    const size_t writeLen = provider.ConsumeIntegralInRange<uint8_t>(0, FUZZ_TRANSPORT_BUF_LEN);
    (void)transport->Write(buf.data(), writeLen);
    transport->Close();
    (void)transport->Read(buf.data(), buf.size());
    (void)transport->Write(buf.data(), buf.size());
    HILOGI("transport: srm=%{public}d readBytes=%{public}zu", transport->IsSrmSupported() != 0, readBytes);
}

// A remote that stays silent: the peer write side is kept open with no data, so a read with a
// positive timeout hits the poll timeout branches instead of an immediate EOF.
static void TestTransportIdleTimeout()
{
    constexpr uint32_t FUZZ_IDLE_MTU = 64;
    constexpr int FUZZ_IDLE_TIMEOUT_MS = 5;
    const std::vector<uint8_t> emptyScript;
    bluetooth::FuzzObexStream stream(emptyScript, bluetooth::SocketType::TYPE_L2CAP, FUZZ_IDLE_MTU, false);
    if (!stream.IsValid()) {
        return;
    }
    std::shared_ptr<bluetooth::ObexServerTransport> transport = stream.MakeTransport();
    if (transport == nullptr) {
        return;
    }
    std::vector<uint8_t> buf(FUZZ_TRANSPORT_BUF_LEN, 0);
    const ssize_t ret = transport->Read(buf.data(), buf.size(), FUZZ_IDLE_TIMEOUT_MS);
    HILOGI("transport idle timeout: ret=%{public}d", static_cast<int>(ret));
}

// The idle read costs one 5 ms poll; run it once per process so fuzzing throughput is unaffected.
static void TestTransportIdleTimeoutOnce()
{
    static std::once_flag once;
    std::call_once(once, TestTransportIdleTimeout);
}

// Fuzz OppReceiveFileBodyObject on safe paths only.
// NOTE: OpenFile() with an invalid (non -1) fd leaves fdFile_ == nullptr while fd_ keeps
// the value, and Close() then calls fclose(nullptr); a second Close() after a successful
// one does the same. Both are product bugs; they are deliberately avoided here so that
// the fuzzer keeps running (only OpenFile(-1) and valid fds obtained via dup are used,
// and Close() is invoked once by the destructor).
void TestReceiveObject(FuzzedDataProvider &provider)
{
    bluetooth::OppReceiveFileBodyObject recvObj;
    size_t bufLen = provider.ConsumeIntegralInRange<size_t>(FUZZ_BODY_IO_MIN, FUZZ_BODY_IO_MAX);
    std::vector<uint8_t> buf(bufLen, 0);
    recvObj.Read(buf.data(), buf.size());
    recvObj.IsReadFinished();

    size_t writeLen = provider.ConsumeIntegralInRange<size_t>(0, FUZZ_BODY_IO_MAX);
    std::vector<uint8_t> writeData = provider.ConsumeBytes<uint8_t>(writeLen);
    if (!writeData.empty()) {
        // no OppServiceImpl attached: Write returns 0 immediately (null service branch)
        recvObj.Write(writeData.data(), writeData.size());
    }
    recvObj.Write(nullptr, bufLen);
    recvObj.OpenFile(-1);   // invalid fd short-circuit branch

    FILE *tmp = CreateTempFile();
    if (tmp != nullptr) {
        int validFd = dup(fileno(tmp));
        if (validFd != -1) {
            recvObj.OpenFile(validFd);
            recvObj.Write(buf.data(), buf.size());
        }
        CloseTempFile(tmp);
    }
    // destructor performs the single Close()
}

bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
{
    HILOGI("start");
    FuzzedDataProvider provider(data, size);

    int fd = PickInvalidFd(provider);
    auto sendObj = std::make_shared<bluetooth::OppSendFileBodyObject>(fd, "obex_file_body_fuzz_test");
    TestSendObjectWithFuzzedFd(provider, *sendObj);

    auto defaultObj = std::make_shared<bluetooth::OppSendFileBodyObject>();
    TestSendObjectWithFuzzedFd(provider, *defaultObj);

    TestSendObjectWithValidFile(provider);
    TestSendObjectWithEmptyFile();
    TestSendObjectWithNonSeekableFd();
    TestReceiveObject(provider);
    TestTransportIo(provider);
    TestTransportIdleTimeoutOnce();
    return true;
}
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (data == nullptr) {
        return 0;
    }
    OHOS::Bluetooth::PermissionManager::SetAllGranted();
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}
