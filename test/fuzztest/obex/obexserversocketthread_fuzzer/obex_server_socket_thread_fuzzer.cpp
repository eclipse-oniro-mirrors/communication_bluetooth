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

#undef private
#define private public

#include "obex_server_socket_thread_fuzzer.h"
#include "permission_manager.h"
#include "../../bt_utils/fuzztest_utils.h"
#include "obex_server_socket_thread.h"
#include "obex_server_socket.h"
#include "obex_socket_observer.h"
#include "obex_socket_device.h"
#include "bluetooth_log.h"
#include "bt_sock.h"
#include "securec.h"
#include "fuzzer/FuzzedDataProvider.h"

#include <sys/socket.h>
#include <unistd.h>

using namespace std;
using namespace OHOS::Bluetooth;
namespace OHOS {
namespace bluetooth {

// Fuzz input bounds
static constexpr int FUZZ_SOCKET_TYPE_MIN = static_cast<int>(SocketType::TYPE_RFCOMM);
static constexpr int FUZZ_SOCKET_TYPE_MAX = static_cast<int>(SocketType::TYPE_L2CAP_LE);
static constexpr unsigned int FUZZ_FLAGS_RD = static_cast<unsigned int>(OBEX_SOCK_THREAD_FD_RD);
static constexpr unsigned int FUZZ_FLAGS_WR = static_cast<unsigned int>(OBEX_SOCK_THREAD_FD_WR);
static constexpr unsigned int FUZZ_FLAGS_SYNC = static_cast<unsigned int>(OBEX_SOCK_THREAD_ADD_FD_SYNC);
static constexpr int FUZZ_FD_MIN = -1;
static constexpr int FUZZ_FD_MAX = 20;
static constexpr int FUZZ_POLL_SLOT_MIN = 0;
static constexpr int FUZZ_POLL_SLOT_MAX = MAX_POLL - 1;
static constexpr int FUZZ_ERR_TIMES_MIN = 0;
static constexpr int FUZZ_ERR_TIMES_MAX = 15;
static constexpr int FUZZ_ERR_TIMES_THRESHOLD = 10;
static constexpr int FUZZ_CMD_WAKEUP = 1;
static constexpr int FUZZ_CMD_EXIT = 2;
static constexpr int FUZZ_CMD_ADD_FD = 3;
static constexpr int FUZZ_CMD_REMOVE_FD = 4;
static constexpr int FUZZ_MAC_ADDR_LEN = 6;
static constexpr int FUZZ_FD_VALID_MIN = 0;
static constexpr size_t FUZZ_PREPARE_SIZE_MIN = 1;
static constexpr int FUZZ_UNKNOWN_CMD_MIN = 100;
static constexpr int FUZZ_UNKNOWN_CMD_MAX = 200;
// Half of a SockCmd, to leave a command unfinished on the command socket.
static constexpr int FUZZ_CMD_HALF = 2;
// Selectors of PickClosedFd(): -1, or one end of a socketpair that was closed right away.
static constexpr uint8_t FUZZ_CLOSED_FD_CASES = 2;
static constexpr int FUZZ_SOCKET_TYPE_RFCOMM = static_cast<int>(SocketType::TYPE_RFCOMM);
static constexpr int FUZZ_SOCKET_TYPE_L2CAP = static_cast<int>(SocketType::TYPE_L2CAP);
static constexpr int FUZZ_SOCKET_TYPE_L2CAP_LE = static_cast<int>(SocketType::TYPE_L2CAP_LE);
static constexpr unsigned short FUZZ_DEVICE_PACKET_SIZE = 0x0400;
static constexpr int FUZZ_LISTEN_RFCOMM_CHANNEL = 1;
static constexpr int FUZZ_LISTEN_L2CAP_PSM = 0x1001;
static constexpr int FUZZ_LISTEN_L2CAP_PSM_DYNAMIC = -2;
static constexpr char FUZZ_LISTEN_NAME[] = "fuzz_obex_listen";
static constexpr char FUZZ_LISTEN_SERVICE_UUID[] = "00001105-0000-1000-8000-00805F9B34FB";
// Wait up to 500ms for poll thread to exit after CMD_EXIT
static constexpr int FUZZ_THREAD_EXIT_RETRIES = 500;
static constexpr int FUZZ_THREAD_EXIT_SLEEP_US = 1000;

class FuzzSocketObserver : public IObexSocketObserver {
public:
    void OnConnect(std::shared_ptr<ObexSocketDevice> &device) override
    {
        HILOGI("FuzzSocketObserver::OnConnect called");
    }
};

// Wait for poll thread to exit; cmdFdw_ is the last member set in CloseCmdFd,
// then sleep to allow the thread to fully terminate after CloseCmdFd returns.
static void WaitForThreadExit(ObexServerSocketThread &thread)
{
    for (int i = 0; i < FUZZ_THREAD_EXIT_RETRIES; i++) {
        if (thread.cmdFdw_ == -1) {
            break;
        }
        usleep(FUZZ_THREAD_EXIT_SLEEP_US);
    }
    usleep(FUZZ_THREAD_EXIT_SLEEP_US);
};

// Sends one "connected device" message the way the socket service does: the connection info as
// data and the accepted fd as SCM_RIGHTS control data.
static bool SendSocketDeviceMessage(int sock, int carriedFd, sock_connect_info_t &info)
{
    struct iovec iov = {};
    iov.iov_base = &info;
    iov.iov_len = sizeof(info);
    struct msghdr msg = {};
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;
    char cmsgbuf[CMSG_SPACE(sizeof(int))] = {0};
    msg.msg_control = cmsgbuf;
    msg.msg_controllen = sizeof(cmsgbuf);
    struct cmsghdr *cmsg = CMSG_FIRSTHDR(&msg);
    cmsg->cmsg_level = SOL_SOCKET;
    cmsg->cmsg_type = SCM_RIGHTS;
    cmsg->cmsg_len = CMSG_LEN(sizeof(int));
    (void)memcpy_s(CMSG_DATA(cmsg), sizeof(carriedFd), &carriedFd, sizeof(carriedFd));
    // The peer may already be shut down: report that as EPIPE instead of a SIGPIPE the fuzzer does not handle.
    return sendmsg(sock, &msg, MSG_NOSIGNAL) > 0;
}

// Fills in a connection info the way the socket service reports an accepted socket.
static sock_connect_info_t MakeSocketConnectInfo()
{
    sock_connect_info_t info = {};
    info.status = true;
    info.max_tx_packet_size = FUZZ_DEVICE_PACKET_SIZE;
    info.max_rx_packet_size = FUZZ_DEVICE_PACKET_SIZE;
    for (int i = 0; i < FUZZ_MAC_ADDR_LEN; i++) {
        info.bd_addr.address[i] = static_cast<uint8_t>(i + 1);
    }
    return info;
}

// An fd number that is known to be closed: -1, or one end of a socketpair that was closed right
// away. Never a random small number: that could be one of the live sockets of this process, and a
// blocking recvmsg() on it would never return.
static int PickClosedFd(FuzzedDataProvider &provider)
{
    int closedFd = FUZZ_FD_MIN;
    int fds[2] = {-1, -1};
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, fds) == 0) {
        close(fds[0]);
        close(fds[1]);
        closedFd = fds[0];
    }
    const uint8_t fdCase = provider.ConsumeIntegralInRange<uint8_t>(0, FUZZ_CLOSED_FD_CASES - 1);
    return (fdCase == 0) ? FUZZ_FD_MIN : closedFd;
}

static PollSlot *FindPollSlot(ObexServerSocketThread &thread, int fd)
{
    for (int i = 0; i < MAX_POLL; i++) {
        if (thread.pollSlotArray_[i].pfd.fd == fd) {
            return &thread.pollSlotArray_[i];
        }
    }
    return nullptr;
}

// ProcessDataSock() with a readable entry whose HandleMsg() fails: the fd comes back through
// ThreadRemoveFdAndClose(). The error counter starts at the threshold, so this costs the one 20ms
// delay that every failed HandleMsg() has. Only for a thread without the poll thread.
static void TestRemoveOnHandleMsgFailure(ObexServerSocketThread &thread, int slotFd,
    const std::shared_ptr<IObexSocketObserver> &observer)
{
    struct pollfd pfds[MAX_POLL] = {};
    thread.PreparePollFds(pfds, MAX_POLL);
    int fds[2] = {-1, -1};
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, fds) != 0) {
        return;
    }
    // The peer end is gone, so recvmsg() on the read end returns EOF at once.
    const int errFd = fds[0];
    close(fds[1]);
    for (int i = 0; i < MAX_POLL; i++) {
        if (pfds[i].fd == slotFd) {
            pfds[i].fd = errFd;
            pfds[i].revents = POLLIN;
        }
    }
    thread.fdErrCountMap_.EnsureInsert(errFd, FUZZ_ERR_TIMES_THRESHOLD);
    thread.onConnectMap_.EnsureInsert(errFd, observer);
    // A count above pollCount_ also takes the warning branch.
    thread.ProcessDataSock(pfds, thread.pollCount_ + 1);
    // ThreadRemoveFdAndClose() queued CMD_REMOVE_FD for errFd. Without the poll thread nothing would
    // run it and close errFd, so run the command here.
    (void)thread.ProcessCmdSock();
}

// ProcessCmdSock() with half a command followed by EOF: the short read branch. Must be the last
// use of the command socket of this thread.
static void TestCmdSockShortRead(ObexServerSocketThread &thread)
{
    if (thread.cmdFdw_ == -1) {
        return;
    }
    SockCmd cmd = {FUZZ_CMD_WAKEUP, 0, 0, 0};
    (void)send(thread.cmdFdw_, &cmd, sizeof(cmd) / FUZZ_CMD_HALF, 0);
    shutdown(thread.cmdFdw_, SHUT_WR);  // the second half never arrives
    (void)thread.ProcessCmdSock();
}

// RecvSocketDevice() with data that carries no fd: received, but there is no device to build.
static void TestRecvSocketDeviceWithoutFd()
{
    ObexServerSocketThread thread;
    int sv[2] = {-1, -1};
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
        return;
    }
    const uint8_t plainData[sizeof(sock_connect_info_t)] = {0};
    (void)send(sv[0], plainData, sizeof(plainData), MSG_NOSIGNAL);
    const bool noDevice = thread.RecvSocketDevice(sv[1], SocketType::TYPE_L2CAP) == nullptr;
    HILOGI("device message: noDevice=%{public}d", noDevice);
    close(sv[0]);
    close(sv[1]);
}

// HandleMsg() with one well-formed device message: the success path for one socket type. The fd
// carried in the message belongs to a socketpair of its own, because the device built from it is
// destroyed when HandleMsg() returns, and that shuts the carried socket down.
static void TestHandleMsgSuccess(int socketType)
{
    ObexServerSocketThread thread;
    auto observer = std::make_shared<FuzzSocketObserver>();
    int sv[2] = {-1, -1};
    int carried[2] = {-1, -1};
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
        return;
    }
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, carried) != 0) {
        close(sv[0]);
        close(sv[1]);
        return;
    }
    sock_connect_info_t info = MakeSocketConnectInfo();
    thread.fdErrCountMap_.EnsureInsert(sv[1], FUZZ_ERR_TIMES_MIN);
    thread.onConnectMap_.EnsureInsert(sv[1], observer);
    bool accepted = false;
    if (SendSocketDeviceMessage(sv[0], carried[0], info)) {
        accepted = thread.HandleMsg(sv[1], socketType);
    }
    HILOGI("device message: type=%{public}d accepted=%{public}d", socketType, accepted);
    close(sv[0]);
    close(sv[1]);
    close(carried[0]);  // the device closed the copy it received; this is the original
    close(carried[1]);
}

// ObexServerSocket without Startup(): constructor, PSM accessors and Shutdown(). Nothing was
// started, so Shutdown() only tells the shared poll thread to stop, which is a no-op for it.
static void TestServerSocketWithoutThread()
{
    auto observer = std::make_shared<FuzzSocketObserver>();
    ObexServerSocket serverSocket(FUZZ_LISTEN_NAME, FUZZ_LISTEN_RFCOMM_CHANNEL, FUZZ_LISTEN_L2CAP_PSM,
        FUZZ_LISTEN_SERVICE_UUID, observer);
    serverSocket.SetL2capPsm(FUZZ_LISTEN_L2CAP_PSM_DYNAMIC);
    HILOGI("server socket: psm=%{public}d", serverSocket.GetL2capPsm());
    serverSocket.Shutdown();
}

// Thread lifecycle + InitCmdFd + AddPoll + SetPoll + Flags2Pevents
static void TestThreadLifecycle(FuzzedDataProvider &provider, ObexServerSocketThread &thread)
{
    thread.InitThread();
    thread.InitThread();  // double init, exercises usedIndex_ check
    thread.InitCmdFd();   // double init, exercises early-return

    thread.AddPoll(FUZZ_FD_MIN, provider.ConsumeIntegralInRange<int>(FUZZ_POLL_SLOT_MIN, FUZZ_POLL_SLOT_MAX),
        FUZZ_FLAGS_RD);

    unsigned int flags1 = provider.ConsumeIntegral<unsigned int>();
    thread.Flags2Pevents(flags1);
    unsigned int flags2 = FUZZ_FLAGS_RD | FUZZ_FLAGS_WR;
    thread.Flags2Pevents(flags2);

    thread.SetPoll(nullptr, provider.ConsumeIntegralInRange<int>(FUZZ_FD_MIN, FUZZ_FD_MAX),
        provider.ConsumeIntegralInRange<int>(FUZZ_POLL_SLOT_MIN, FUZZ_POLL_SLOT_MAX),
        provider.ConsumeIntegral<unsigned int>());

    thread.DeInitThread();  // 2->1, early return
    thread.DeInitThread();  // 1->0, sends CMD_EXIT
    WaitForThreadExit(thread);
}

// ThreadAddFd + ThreadRemoveFdAndClose
static void TestThreadAddRemoveFd(FuzzedDataProvider &provider, ObexServerSocketThread &thread)
{
    auto observer = std::make_shared<FuzzSocketObserver>();
    thread.ThreadAddFd(provider.ConsumeIntegralInRange<int>(FUZZ_FD_MIN, FUZZ_FD_MAX),
        provider.ConsumeIntegralInRange<int>(FUZZ_SOCKET_TYPE_MIN, FUZZ_SOCKET_TYPE_MAX),
        FUZZ_FLAGS_RD, observer);  // cmdFdw_ == -1, early return

    thread.ThreadRemoveFdAndClose(FUZZ_FD_MIN);  // invalid fd, early return

    thread.InitThread();

    thread.ThreadAddFd(provider.ConsumeIntegralInRange<int>(FUZZ_FD_VALID_MIN, FUZZ_FD_MAX),
        provider.ConsumeIntegralInRange<int>(FUZZ_SOCKET_TYPE_MIN, FUZZ_SOCKET_TYPE_MAX),
        FUZZ_FLAGS_RD, nullptr);  // null callback, early return

    int syncFd[2] = {-1, -1};
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, syncFd) == 0) {
        thread.ThreadAddFd(syncFd[0],
            provider.ConsumeIntegralInRange<int>(FUZZ_SOCKET_TYPE_MIN, FUZZ_SOCKET_TYPE_MAX),
            FUZZ_FLAGS_SYNC | FUZZ_FLAGS_RD, observer);
        close(syncFd[0]);
        close(syncFd[1]);
    }

    int asyncFd[2] = {-1, -1};
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, asyncFd) == 0) {
        thread.ThreadAddFd(asyncFd[0],
            provider.ConsumeIntegralInRange<int>(FUZZ_SOCKET_TYPE_MIN, FUZZ_SOCKET_TYPE_MAX),
            FUZZ_FLAGS_RD, observer);
        // The poll thread owns asyncFd[0] from here on: it closes it while handling CMD_REMOVE_FD.
        thread.ThreadRemoveFdAndClose(asyncFd[0]);
        close(asyncFd[1]);
    }

    thread.DeInitThread();
    WaitForThreadExit(thread);
}

// Poll internals — no poll thread running (InitCmdFd, not InitThread)
static void TestPollInternals(FuzzedDataProvider &provider, ObexServerSocketThread &thread)
{
    thread.InitCmdFd();

    thread.RemovePoll(nullptr);  // null check

    thread.AddPoll(FUZZ_FD_MIN, provider.ConsumeIntegralInRange<int>(FUZZ_POLL_SLOT_MIN, FUZZ_POLL_SLOT_MAX),
        FUZZ_FLAGS_RD);

    int sv[2] = {-1, -1};
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0) {
        thread.AddPoll(sv[0],
            provider.ConsumeIntegralInRange<int>(FUZZ_POLL_SLOT_MIN, FUZZ_POLL_SLOT_MAX),
            FUZZ_FLAGS_RD);
        auto observer = std::make_shared<FuzzSocketObserver>();
        TestRemoveOnHandleMsgFailure(thread, sv[0], observer);
        // Same fd with another socket type: SetPoll() reports the type change.
        PollSlot *svSlot = FindPollSlot(thread, sv[0]);
        if (svSlot != nullptr) {
            thread.SetPoll(svSlot, sv[0], FUZZ_SOCKET_TYPE_L2CAP_LE, FUZZ_FLAGS_RD);
            thread.SetPoll(svSlot, sv[0], FUZZ_SOCKET_TYPE_L2CAP, FUZZ_FLAGS_RD | FUZZ_FLAGS_WR);
        }
        thread.AddPoll(sv[0],  // same fd again, exercises "fd already exists"
            provider.ConsumeIntegralInRange<int>(FUZZ_POLL_SLOT_MIN, FUZZ_POLL_SLOT_MAX),
            FUZZ_FLAGS_WR);

        for (int i = 0; i < MAX_POLL; i++) {
            if (thread.pollSlotArray_[i].pfd.fd == sv[0]) {
                thread.RemovePoll(&thread.pollSlotArray_[i]);
                break;
            }
        }
        close(sv[0]);
        close(sv[1]);
    }

    constexpr int FUZZ_EXTRA_FD_COUNT = MAX_POLL + 1;
    int extraFds[FUZZ_EXTRA_FD_COUNT] = {-1};
    for (int i = 0; i < FUZZ_EXTRA_FD_COUNT; i++) {
        int pair[2] = {-1, -1};
        if (socketpair(AF_UNIX, SOCK_STREAM, 0, pair) == 0) {
            extraFds[i] = pair[0];
            thread.AddPoll(pair[0], i % (FUZZ_POLL_SLOT_MAX + 1), FUZZ_FLAGS_RD | FUZZ_FLAGS_WR);
            close(pair[1]);
        } else {
            break;
        }
    }
    // All slots are taken now: adding an fd that already has one reports "no enough poll".
    thread.AddPoll(extraFds[0], FUZZ_SOCKET_TYPE_RFCOMM, FUZZ_FLAGS_RD);
    for (int i = 0; i < FUZZ_EXTRA_FD_COUNT; i++) {
        if (extraFds[i] > 0) {
            close(extraFds[i]);
        }
    }

    struct pollfd pfds[MAX_POLL];
    if (memset_s(pfds, sizeof(pfds), 0, sizeof(pfds)) == 0) {
        size_t prepareSize = provider.ConsumeIntegralInRange<size_t>(FUZZ_PREPARE_SIZE_MIN, MAX_POLL);
        thread.PreparePollFds(pfds, prepareSize);
    }

    if (thread.cmdFdw_ != -1) {
        int addFd[2] = {-1, -1};
        if (socketpair(AF_UNIX, SOCK_STREAM, 0, addFd) == 0) {
            SockCmd addCmd = {FUZZ_CMD_ADD_FD, addFd[0],
                provider.ConsumeIntegralInRange<int>(FUZZ_POLL_SLOT_MIN, FUZZ_POLL_SLOT_MAX),
                static_cast<int>(FUZZ_FLAGS_RD)};
            ssize_t ret = send(thread.cmdFdw_, &addCmd, sizeof(addCmd), 0);
            if (ret > 0) {
                thread.ProcessCmdSock();
            }
            SockCmd removeCmd = {FUZZ_CMD_REMOVE_FD, addFd[0], 0, 0};
            ret = send(thread.cmdFdw_, &removeCmd, sizeof(removeCmd), 0);
            if (ret > 0) {
                thread.ProcessCmdSock();
            }
            close(addFd[1]);
        }
        SockCmd wakeupCmd = {FUZZ_CMD_WAKEUP, 0, 0, 0};
        ssize_t ret = send(thread.cmdFdw_, &wakeupCmd, sizeof(wakeupCmd), 0);
        if (ret > 0) {
            thread.ProcessCmdSock();
        }
        SockCmd exitCmd = {FUZZ_CMD_EXIT, 0, 0, 0};
        ret = send(thread.cmdFdw_, &exitCmd, sizeof(exitCmd), 0);
        if (ret > 0) {
            thread.ProcessCmdSock();
        }
        SockCmd unknownCmd = {provider.ConsumeIntegralInRange<int>(FUZZ_UNKNOWN_CMD_MIN, FUZZ_UNKNOWN_CMD_MAX),
            0, 0, 0};
        ret = send(thread.cmdFdw_, &unknownCmd, sizeof(unknownCmd), 0);
        if (ret > 0) {
            thread.ProcessCmdSock();
        }
    }

    struct pollfd dataPfds[MAX_POLL] = {};
    int dataCount = provider.ConsumeIntegralInRange<int>(FUZZ_FD_VALID_MIN, MAX_POLL);
    for (int i = 0; i < MAX_POLL; i++) {
        dataPfds[i].fd = PickClosedFd(provider);
        dataPfds[i].revents = provider.ConsumeIntegral<short>();
    }
    thread.ProcessDataSock(dataPfds, dataCount);
    // Last, as its comment requires: ProcessDataSock() may still send on the command socket through
    // ThreadRemoveFdAndClose().
    TestCmdSockShortRead(thread);

    thread.CloseCmdFd();
}

// HandleMsg + RecvSocketDevice
static void TestHandleMsgAndRecv(FuzzedDataProvider &provider, ObexServerSocketThread &thread)
{
    thread.InitThread();

    int recvType = provider.ConsumeIntegralInRange<int>(FUZZ_SOCKET_TYPE_MIN, FUZZ_SOCKET_TYPE_MAX);
    const int recvFd = PickClosedFd(provider);
    thread.RecvSocketDevice(recvFd, static_cast<SocketType>(recvType));  // closed fd, recvmsg error

    int sv[2] = {-1, -1};
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0) {
        sock_connect_info_t info = {};
        info.status = provider.ConsumeBool();
        info.max_tx_packet_size = provider.ConsumeIntegral<unsigned short>();
        info.max_rx_packet_size = provider.ConsumeIntegral<unsigned short>();

        for (int i = 0; i < FUZZ_MAC_ADDR_LEN; i++) {
            info.bd_addr.address[i] = provider.ConsumeIntegral<uint8_t>();
        }

        if (SendSocketDeviceMessage(sv[0], sv[1], info)) {
            int recvType2 = provider.ConsumeIntegralInRange<int>(FUZZ_SOCKET_TYPE_MIN, FUZZ_SOCKET_TYPE_MAX);
            thread.RecvSocketDevice(sv[1], static_cast<SocketType>(recvType2));
        }
        close(sv[0]);
        close(sv[1]);
    }

    const int handleFd = PickClosedFd(provider);
    thread.fdErrCountMap_.EnsureInsert(handleFd,
        provider.ConsumeIntegralInRange<int>(FUZZ_ERR_TIMES_MIN, FUZZ_ERR_TIMES_MAX));
    auto observer = std::make_shared<FuzzSocketObserver>();
    thread.onConnectMap_.EnsureInsert(handleFd, observer);
    int handleType = provider.ConsumeIntegralInRange<int>(FUZZ_SOCKET_TYPE_MIN, FUZZ_SOCKET_TYPE_MAX);
    thread.HandleMsg(handleFd, handleType);
    // The "error times >= threshold" restart branch is exercised in TestRemoveOnHandleMsgFailure().

    thread.DeInitThread();
    WaitForThreadExit(thread);
}

bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
{
    HILOGI("ObexServerSocketThreadFuzzTest start");
    FuzzedDataProvider provider(data, size);

    {
        ObexServerSocketThread thread1;
        TestThreadLifecycle(provider, thread1);
    }

    {
        ObexServerSocketThread thread2;
        TestThreadAddRemoveFd(provider, thread2);
    }

    {
        ObexServerSocketThread thread3;
        TestPollInternals(provider, thread3);
    }

    {
        ObexServerSocketThread thread4;
        TestHandleMsgAndRecv(provider, thread4);
    }

    TestRecvSocketDeviceWithoutFd();
    TestHandleMsgSuccess(FUZZ_SOCKET_TYPE_L2CAP);
    TestHandleMsgSuccess(FUZZ_SOCKET_TYPE_RFCOMM);
    TestServerSocketWithoutThread();

    HILOGI("ObexServerSocketThreadFuzzTest success");
    return true;
}

}  // namespace bluetooth
}  // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < OHOS::FUZZ_DATA_LEN) {
        return 0;
    }

    PermissionManager::SetAllGranted();
    OHOS::bluetooth::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}
