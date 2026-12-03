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

#ifndef TEST_FUZZTEST_OBEX_OBEX_FUZZ_UTILS_H
#define TEST_FUZZTEST_OBEX_OBEX_FUZZ_UTILS_H

#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <vector>

#include "obex_body.h"
#include "obex_server_transport.h"

namespace OHOS {
namespace bluetooth {
// Device address of the fake transport; it only shows up in logs.
inline constexpr const char *FUZZ_OBEX_DEVICE_ADDRESS = "11:22:33:44:55:66";
inline constexpr int FUZZ_OBEX_FD_NONE = -1;
// Upper bound for the data FuzzMemoryBody keeps, so that it cannot grow without limit.
inline constexpr size_t FUZZ_OBEX_BODY_CAPACITY = 64 * 1024;
inline constexpr int FUZZ_OBEX_BODY_CLOSE_OK = 0;

// Scripted byte stream behind a real ObexServerTransport. The OBEX code under test reads its
// requests (server side) or responses (client side) from this stream instead of from a made-up fd.
//
// The stream is a socketpair whose peer end plays the remote side:
//  - the scripted bytes are written up front, so transport->Read() returns exactly them;
//  - the peer write side is then shut down: once the script is drained Read() sees EOF. Without
//    this, Read() would block forever in recv(), because the server-side OBEX code never passes a
//    receive timeout;
//  - both ends are non-blocking, so neither an oversized script nor a burst of replies that fills
//    the peer buffer can hang the fuzzer;
//  - the peer read side stays open until this object dies, so transport->Write() really succeeds.
//
// Include this header before any "#define private public": it only uses public product APIs.
class FuzzObexStream {
public:
    explicit FuzzObexStream(const std::vector<uint8_t> &script, SocketType socketType, uint32_t maxPacketSize,
        bool shutdownPeerWrite = true)
        : socketType_(socketType), maxPacketSize_(maxPacketSize)
    {
        int fds[2] = {FUZZ_OBEX_FD_NONE, FUZZ_OBEX_FD_NONE};
        if (socketpair(AF_UNIX, SOCK_STREAM, 0, fds) != 0) {
            return;
        }
        fd_ = fds[0];
        peerFd_ = fds[1];
        SetNonBlocking(peerFd_);
        size_t written = 0;
        while (written < script.size()) {
            ssize_t sent = send(peerFd_, script.data() + written, script.size() - written, MSG_NOSIGNAL);
            if (sent <= 0) {
                break;
            }
            written += static_cast<size_t>(sent);
        }
        // Keep the peer write side open to simulate a silent remote: a read with a positive
        // timeout then hits the poll timeout branch instead of an immediate EOF.
        if (shutdownPeerWrite) {
            shutdown(peerFd_, SHUT_WR);
        }
        SetNonBlocking(fd_);
    }

    ~FuzzObexStream()
    {
        if (peerFd_ != FUZZ_OBEX_FD_NONE) {
            close(peerFd_);
            peerFd_ = FUZZ_OBEX_FD_NONE;
        }
        // A device created by MakeSocketDevice() owns fd_ and closes it itself.
        if (fd_ != FUZZ_OBEX_FD_NONE && !fdHandedOff_) {
            close(fd_);
            fd_ = FUZZ_OBEX_FD_NONE;
        }
    }

    FuzzObexStream(const FuzzObexStream &) = delete;
    FuzzObexStream &operator=(const FuzzObexStream &) = delete;

    bool IsValid() const
    {
        return fd_ != FUZZ_OBEX_FD_NONE;
    }

    int GetFd() const
    {
        return fd_;
    }

    // Creates the device the product code reads from and writes to. Can be called once; the
    // returned device owns the transport fd from then on.
    std::shared_ptr<ObexSocketDevice> MakeSocketDevice()
    {
        if (fd_ == FUZZ_OBEX_FD_NONE || fdHandedOff_) {
            return nullptr;
        }
        fdHandedOff_ = true;
        return std::make_shared<ObexSocketDevice>(fd_, maxPacketSize_, maxPacketSize_, socketType_,
            FUZZ_OBEX_DEVICE_ADDRESS);
    }

    std::shared_ptr<ObexServerTransport> MakeTransport()
    {
        std::shared_ptr<ObexSocketDevice> socketDevice = MakeSocketDevice();
        if (socketDevice == nullptr) {
            return nullptr;
        }
        return std::make_shared<ObexServerTransport>(socketDevice);
    }

private:
    static void SetNonBlocking(int fd)
    {
        int flags = fcntl(fd, F_GETFL);
        if (flags < 0) {
            return;
        }
        (void)fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    }

    int fd_ = FUZZ_OBEX_FD_NONE;
    int peerFd_ = FUZZ_OBEX_FD_NONE;
    bool fdHandedOff_ = false;
    SocketType socketType_ = SocketType::TYPE_RFCOMM;
    uint32_t maxPacketSize_ = 0;
};

// In-memory ObexBodyObject: a body reader/writer for the product code that never touches the file
// system. Fill() provides the data returned by later Read() calls, Write() collects what the
// product hands over.
class FuzzMemoryBody : public ObexBodyObject {
public:
    FuzzMemoryBody() = default;
    ~FuzzMemoryBody() override = default;

    void OpenFile(const int) override
    {
    }

    int Close() override
    {
        return FUZZ_OBEX_BODY_CLOSE_OK;
    }

    size_t Read(uint8_t *buf, size_t bufLen) override
    {
        if (buf == nullptr || bufLen == 0 || readPos_ >= data_.size()) {
            return 0;
        }
        size_t readLen = std::min(bufLen, data_.size() - readPos_);
        std::copy(data_.begin() + static_cast<std::ptrdiff_t>(readPos_),
            data_.begin() + static_cast<std::ptrdiff_t>(readPos_ + readLen), buf);
        readPos_ += readLen;
        return readLen;
    }

    size_t Write(const uint8_t *buf, size_t bufLen) override
    {
        if (buf == nullptr || bufLen == 0) {
            return 0;
        }
        size_t freeCapacity = FUZZ_OBEX_BODY_CAPACITY - std::min(data_.size(), FUZZ_OBEX_BODY_CAPACITY);
        data_.insert(data_.end(), buf, buf + std::min(bufLen, freeCapacity));
        return bufLen;
    }

    bool IsReadFinished() override
    {
        return readPos_ >= data_.size();
    }

    void Fill(uint8_t value, size_t count)
    {
        data_.assign(count, value);
        readPos_ = 0;
    }

    const std::vector<uint8_t> &GetData() const
    {
        return data_;
    }

private:
    std::vector<uint8_t> data_ {};
    size_t readPos_ = 0;
};
}  // namespace bluetooth
}  // namespace OHOS

#endif  // TEST_FUZZTEST_OBEX_OBEX_FUZZ_UTILS_H
