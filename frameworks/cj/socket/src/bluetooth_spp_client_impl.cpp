/*
 * Copyright (C) 2025 Huawei Device Co., Ltd.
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
#ifndef LOG_TAG
#define LOG_TAG "bt_cj_socket_spp_client"
#endif

#include <vector>

#include "bluetooth_spp_client_impl.h"

#include "bluetooth_errorcode.h"
#include "bluetooth_host.h"
#include "cj_lambda.h"
#include "datetime_ex.h"
#include "napi_bluetooth_utils.h"
#include "securec.h"

namespace OHOS {
namespace Bluetooth {
std::map<int, std::shared_ptr<SppClientImpl>> SppClientImpl::clientMap;
std::mutex SppClientImpl::clientMapMutex_;
int SppClientImpl::count = 0;
const int SOCKET_BUFFER_SIZE = 1024;
constexpr uint32_t L2CAP_SOCKET_BUFFER_SIZE = 65535;

int32_t SppClientImpl::SppConnect(std::string deviceId, SppOption sppOption, int32_t* errCode)
{
    HILOGD("enter");
    std::shared_ptr<BluetoothRemoteDevice> device_ = std::make_shared<BluetoothRemoteDevice>(deviceId, 0);
    std::shared_ptr<ClientSocket> client_ =
        std::make_shared<ClientSocket>(*device_, UUID::FromString(sppOption.uuid_), sppOption.type_, sppOption.secure_);
    int errorCode = client_->Connect(SPP_SOCKET_PSM_VALUE);
    if (errorCode != BtStatus::BT_SUCCESS) {
        HILOGE("SppConnect failed");
        *errCode = errorCode;
        return -1;
    }
    std::shared_ptr<SppClientImpl> client = std::make_shared<SppClientImpl>();
    std::lock_guard<std::mutex> lock(clientMapMutex_);
    client->device_ = device_;
    client->id_ = SppClientImpl::count++;
    client->client_ = client_;
    clientMap.insert(std::make_pair(client->id_, client));
    HILOGD("SppConnect execute back successfully");
    return client->id_;
}

int32_t SppClientImpl::SppCloseClientSocket(int32_t socket)
{
    HILOGD("enter");
    std::shared_ptr<SppClientImpl> client = nullptr;
    bool isOK = false;

    {
        std::lock_guard<std::mutex> lock(clientMapMutex_);
        auto it = clientMap.find(socket);
        if (it != clientMap.end() && it->second != nullptr) {
            client = it->second;
            clientMap.erase(it);
        }
    }
    if (client == nullptr) {
        HILOGE("invalid socket.");
        return BT_ERR_INVALID_PARAM;
    }

    if (client->client_) {
        client->client_->Close();
        isOK = true;
    }
    return isOK ? 0 : BT_ERR_INVALID_PARAM;
}

int32_t SppClientImpl::SppWrite(int32_t clientSocket, CArrUI8 data)
{
    HILOGD("enter");
    BluetoothHost* host = &BluetoothHost::GetDefaultHost();
    auto prohibitedTime = host->GetRefusePolicyProhibitedTime();
    if (prohibitedTime < 0 || prohibitedTime > GetSecondsSince1970ToNow()) {
        HILOGE("socket refuse because of Refuse Policy");
        return BT_ERR_INVALID_PARAM;
    }
    std::shared_ptr<SppClientImpl> client = nullptr;
    {
        std::lock_guard<std::mutex> lock(clientMapMutex_);
        auto it = clientMap.find(clientSocket);
        if (it != clientMap.end()) {
            client = it->second;
        }
    }
    if (client == nullptr) {
        HILOGE("client is nullptr.");
        return BT_ERR_INVALID_PARAM;
    }
    if (client->client_ == nullptr) {
        HILOGE("client_ is nullptr.");
        return BT_ERR_INVALID_PARAM;
    }
    std::shared_ptr<OutputStream> outputStream = client->client_->GetOutputStream();
    size_t totalSize = static_cast<size_t>(data.size);
    bool isOK = false;
    while (totalSize) {
        int result = outputStream->Write(data.head, totalSize);
        if (result <= 0) {
            HILOGE("outputStream.Write failed, ret = %{public}d", result);
            return BT_ERR_SPP_IO;
        }
        totalSize = totalSize - static_cast<size_t>(result);
        data.head += static_cast<size_t>(result);
        isOK = true;
    }
    return isOK ? 0 : BT_ERR_INVALID_PARAM;
}

int32_t SppClientImpl::On(std::string type, int32_t clientSocket, int64_t cbId)
{
    HILOGD("enter");
    std::shared_ptr<CjBluetoothCallbackInfo> callbackInfo = std::make_shared<BufferCallbackInfo>();
    callbackInfo->callback_ = cbId;
    std::shared_ptr<SppClientImpl> client = nullptr;
    {
        std::lock_guard<std::mutex> lock(SppClientImpl::clientMapMutex_);
        auto it = SppClientImpl::clientMap.find(clientSocket);
        if (it != SppClientImpl::clientMap.end()) {
            client = it->second;
        }
    }
    if (client == nullptr) {
        HILOGE("client is nullptr.");
        return BT_ERR_INVALID_PARAM;
    }
    SppReadState expected = SppReadState::IDLE;
    if (!client->readState_.compare_exchange_strong(expected, SppReadState::SUBSCRIBED)) {
        HILOGE("client read state is %{public}d, please off first or wait for the read to finish.",
            static_cast<int>(expected));
        return BT_ERR_INVALID_PARAM;
    }
    client->SetCallbackInfo(type, callbackInfo);
    client->thread_ = std::make_shared<std::thread>(SppClientImpl::SppRead, clientSocket);
    client->thread_->detach();
    return 0;
}

int32_t SppClientImpl::Off(std::string type, int32_t clientSocket, int64_t cbId)
{
    HILOGD("enter");
    std::shared_ptr<SppClientImpl> client = nullptr;
    {
        std::lock_guard<std::mutex> lock(SppClientImpl::clientMapMutex_);
        auto it = SppClientImpl::clientMap.find(clientSocket);
        if (it != SppClientImpl::clientMap.end()) {
            client = it->second;
        }
    }
    if (client == nullptr) {
        HILOGE("client is nullptr.");
        return BT_ERR_INVALID_PARAM;
    }
    client->SetCallbackInfo(type, nullptr);
    // Only a subscribed reader returns to IDLE here; a one-shot read in flight
    // keeps its critical section until the read finishes.
    SppReadState expected = SppReadState::SUBSCRIBED;
    client->readState_.compare_exchange_strong(expected, SppReadState::IDLE);
    return 0;
}

namespace {
// Releases the ONESHOT read state on scope exit, so every return path of
// SppReadOnce (including exceptions such as bad_alloc) leaves the socket
// readable instead of leaking the state and rejecting further reads.
class SppReadOnceGuard {
public:
    explicit SppReadOnceGuard(std::atomic<SppReadState> &state) : state_(state) {}
    ~SppReadOnceGuard()
    {
        SppReadState expected = SppReadState::ONESHOT;
        state_.compare_exchange_strong(expected, SppReadState::IDLE);
    }
    SppReadOnceGuard(const SppReadOnceGuard&) = delete;
    SppReadOnceGuard& operator=(const SppReadOnceGuard&) = delete;
private:
    std::atomic<SppReadState> &state_;
};

bool AcquireReadClient(int32_t clientSocket, std::shared_ptr<SppClientImpl> &client, int32_t *errCode)
{
    {
        std::lock_guard<std::mutex> lock(SppClientImpl::clientMapMutex_);
        auto it = SppClientImpl::clientMap.find(clientSocket);
        if (it == SppClientImpl::clientMap.end() || it->second == nullptr) {
            HILOGE("client is nullptr.");
            *errCode = BT_ERR_INVALID_PARAM;
            return false;
        }
        client = it->second;
    }
    if (client->client_ == nullptr) {
        HILOGE("client_ is nullptr.");
        *errCode = BT_ERR_INVALID_PARAM;
        return false;
    }
    SppReadState expected = SppReadState::IDLE;
    if (!client->readState_.compare_exchange_strong(expected, SppReadState::ONESHOT)) {
        HILOGE("client read state is %{public}d, wait for the previous read to finish.",
            static_cast<int>(expected));
        *errCode = BT_ERR_INVALID_PARAM;
        return false;
    }
    return true;
}

uint32_t GetSocketBufferSize(const std::shared_ptr<SppClientImpl> &client)
{
    if (client->client_->GetType() == TYPE_RFCOMM) {
        return static_cast<uint32_t>(SOCKET_BUFFER_SIZE);
    }
    uint32_t bufferSize = client->client_->GetMaxReceivePacketSize();
    if (bufferSize == 0 || bufferSize > L2CAP_SOCKET_BUFFER_SIZE) {
        bufferSize = L2CAP_SOCKET_BUFFER_SIZE;
    }
    return bufferSize;
}

uint8_t *CopyReadData(const uint8_t *data, int ret, int32_t *errCode)
{
    uint8_t *out = static_cast<uint8_t*>(malloc(static_cast<size_t>(ret)));
    if (out == nullptr) {
        HILOGE("malloc failed!");
        *errCode = BT_ERR_INTERNAL_ERROR;
        return nullptr;
    }
    if (memcpy_s(out, static_cast<size_t>(ret), data, static_cast<size_t>(ret)) != EOK) {
        HILOGE("memcpy_s failed!");
        free(out);
        *errCode = BT_ERR_INTERNAL_ERROR;
        return nullptr;
    }
    return out;
}

bool DispatchReadCallback(const std::shared_ptr<SppClientImpl> &client, const uint8_t *buf, int ret)
{
    if (ret <= 0 || ret > SOCKET_BUFFER_SIZE) {
        HILOGE("invalid read size, ret = %{public}d", ret);
        return false;
    }
    if (client->readState_.load() != SppReadState::SUBSCRIBED) {
        HILOGE("failed");
        return false;
    }
    std::shared_ptr<CjBluetoothCallbackInfo> info = client->GetCallbackInfo(REGISTER_SPP_READ_TYPE);
    if (info == nullptr) {
        HILOGE("failed");
        return false;
    }
    std::shared_ptr<BufferCallbackInfo> callbackInfo = std::static_pointer_cast<BufferCallbackInfo>(info);
    if (callbackInfo == nullptr) {
        HILOGE("callbackInfo nullptr");
        return false;
    }

    CArrUI8 buffer {};
    buffer.head = static_cast<uint8_t*>(malloc(sizeof(uint8_t) * ret));
    if (buffer.head == nullptr) {
        HILOGE("malloc failed!");
        return false;
    }
    buffer.size = ret;
    if (memcpy_s(buffer.head, ret, buf, ret) != EOK) {
        HILOGE("memcpy_s failed!");
        free(buffer.head);
        return false;
    }

    auto cFunc = reinterpret_cast<void (*)(CArrUI8)>(callbackInfo->callback_);
    std::function<void(CArrUI8)> func = CJLambda::Create(cFunc);
    func(buffer);
    free(buffer.head);
    return true;
}
} // namespace

uint8_t* SppClientImpl::SppReadOnce(int32_t clientSocket, int64_t* size, int32_t* errCode)
{
    if (size == nullptr || errCode == nullptr) {
        return nullptr;
    }
    *size = 0;
    std::shared_ptr<SppClientImpl> client = nullptr;
    if (!AcquireReadClient(clientSocket, client, errCode)) {
        return nullptr;
    }
    SppReadOnceGuard guard(client->readState_);
    std::shared_ptr<InputStream> inputStream = client->client_->GetInputStream();
    if (inputStream == nullptr) {
        HILOGE("inputStream is nullptr.");
        *errCode = BT_ERR_SPP_IO;
        return nullptr;
    }
    std::vector<uint8_t> buf(GetSocketBufferSize(client));
    int ret = inputStream->Read(buf.data(), buf.size());
    if (ret <= 0) {
        HILOGE("inputStream.Read failed, ret = %{public}d", ret);
        *errCode = BT_ERR_SPP_IO;
        return nullptr;
    }
    uint8_t* out = CopyReadData(buf.data(), ret, errCode);
    if (out == nullptr) {
        return nullptr;
    }
    *size = static_cast<int64_t>(ret);
    *errCode = BT_NO_ERROR;
    return out;
}

void SppClientImpl::SppRead(int id)
{
    std::shared_ptr<SppClientImpl> client = nullptr;
    {
        std::lock_guard<std::mutex> lock(clientMapMutex_);
        auto it = clientMap.find(id);
        if (it != clientMap.end()) {
            client = it->second;
        }
    }
    if (client == nullptr || client->readState_.load() != SppReadState::SUBSCRIBED ||
        client->GetCallbackInfo(REGISTER_SPP_READ_TYPE) == nullptr) {
        HILOGE("thread start failed.");
        return;
    }
    std::shared_ptr<InputStream> inputStream = client->client_->GetInputStream();
    uint8_t buf[SOCKET_BUFFER_SIZE];

    while (true) {
        HILOGD("thread start.");
        (void)memset_s(buf, SOCKET_BUFFER_SIZE, 0, SOCKET_BUFFER_SIZE);
        int ret = inputStream->Read(buf, sizeof(buf));
        if (ret <= 0) {
            HILOGE("inputStream.Read failed, ret = %{public}d", ret);
            break;
        }
        if (!DispatchReadCallback(client, buf, ret)) {
            break;
        }
    }
    SppReadState expected = SppReadState::SUBSCRIBED;
    client->readState_.compare_exchange_strong(expected, SppReadState::IDLE);
}

std::string SppClientImpl::GetDeviceId(int32_t clientSocket, int32_t* errCode)
{
    HILOGD("enter");
    std::shared_ptr<SppClientImpl> client = nullptr;
    {
        std::lock_guard<std::mutex> lock(clientMapMutex_);
        auto it = clientMap.find(clientSocket);
        if (it != clientMap.end()) {
            client = it->second;
        }
    }
    if (client == nullptr) {
        *errCode = BT_ERR_INVALID_PARAM;
        return std::string();
    }
    if (client->client_ == nullptr) {
        *errCode = BT_ERR_INVALID_PARAM;
        return std::string();
    }
    BluetoothRemoteDevice remoteDevice = client->client_->GetRemoteDevice();
    std::string addr = remoteDevice.GetDeviceAddr();
    return addr;
}
} // namespace Bluetooth
} // namespace OHOS