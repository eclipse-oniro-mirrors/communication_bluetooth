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

#include "recover_obex_residual_fuzzer.h"

#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <future>
#include <array>
#include <cstddef>
#include <cstdint>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "cJSON.h"
#include "bt_def.h"
#include "bt_uuid.h"
#include "bluetooth_socket_coc.h"
#include "class_creator.h"
#include "context.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "hw_bt_hwif.h"
#include "interface_profile.h"
#include "interface_profile_socket.h"
#include "obex_socket_observer.h"
#include "raw_address.h"

#undef private
#define private public

#include "av_sync_config_info.h"
#include "av_sync_manager.h"
#include "bluetooth_hw_interface.h"
#include "obex_server_socket.h"
#include "obex_server_socket_thread.h"
#include "profile_service_manager.h"

namespace OHOS {
namespace bluetooth {
namespace {
constexpr const char *FUZZ_TEST_ADDR = "11:22:33:44:55:66";
constexpr const char *FUZZ_SERVICE_UUID = "00001105-0000-1000-8000-00805F9B34FB";
constexpr size_t FUZZ_MIN_INPUT_LEN = 1;
constexpr int32_t FUZZ_DYNAMIC_PSM = -2;
constexpr int FUZZ_FD_PAIR_LEN = 2;
constexpr int FUZZ_DYNAMIC_PSM_BYTES = 4;
constexpr int FUZZ_SHORT_PSM_BYTES = 2;
constexpr int FUZZ_ERR_TIMES_THRESHOLD = 10;
constexpr int FUZZ_MAX_SOCKET_MODES = 3;
constexpr int32_t FUZZ_MIN_LATENCY = -5;
constexpr int32_t FUZZ_MAX_PSM = 0xFFFF;
constexpr const char *FUZZ_LATENCY_JSON =
    "[{\"latencyBase\":[{\"latencyMs\":10,\"deviceName\":\"dev\"},{\"latencyMs\":20,\"modelId\":\"model\"},"
    "{\"latencyMs\":30,\"newModelId\":\"new\"}]}]";
constexpr int FUZZ_PSM_CASE_STATIC = 1;
constexpr int FUZZ_PSM_CASE_DYNAMIC = 2;
constexpr int32_t FUZZ_STATIC_PSM = 1;
constexpr int32_t FUZZ_MAX_LATENCY = 5000;

struct FuzzListenState {
    bool fail = false;
    int mode = 0;
    int32_t psm = 0;
    std::vector<int> fds;
};

FuzzListenState g_listenState;
bthwif_interface_t g_fakeHwif = {};

void FakeHwUpdateLatency(const STACK::RawAddress &, int)
{
}

void CloseListenFds()
{
    for (int fd : g_listenState.fds) {
        close(fd);
    }
    g_listenState.fds.clear();
}

int MakeListenFd(int channel)
{
    int fds[FUZZ_FD_PAIR_LEN] = {-1, -1};
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, fds) != 0) {
        return -1;
    }
    g_listenState.fds.push_back(fds[0]);
    g_listenState.fds.push_back(fds[1]);
    if (channel != FUZZ_DYNAMIC_PSM) {
        return fds[0];
    }
    if (g_listenState.mode == 0) {
        (void)send(fds[1], &g_listenState.psm, FUZZ_DYNAMIC_PSM_BYTES, MSG_NOSIGNAL);
    } else if (g_listenState.mode == 1) {
        (void)send(fds[1], &g_listenState.psm, FUZZ_SHORT_PSM_BYTES, MSG_NOSIGNAL);
    } else {
        (void)shutdown(fds[1], SHUT_WR);
    }
    return fds[0];
}

class FuzzSocketService : public IProfileSocket {
public:
    int Connect(const RawAddress &) override
    {
        return 0;
    }

    int Disconnect(const RawAddress &) override
    {
        return 0;
    }

    std::list<RawAddress> GetConnectDevices() override
    {
        return std::list<RawAddress> {};
    }

    int GetConnectState() override
    {
        return 0;
    }

    int GetMaxConnectNum() override
    {
        return 0;
    }

    utility::Context *GetContext() override
    {
        return nullptr;
    }

    int Connect(const std::string &, const Uuid &, int, int, int) override
    {
        return -1;
    }

    int RegisterConnectionObserver(const std::string &, const Uuid &,
        std::shared_ptr<IBtClientSocketCallback>) override
    {
        return 0;
    }

    int UnregisterConnectionObserver(const std::string &, const Uuid &,
        std::shared_ptr<IBtClientSocketCallback>) override
    {
        return 0;
    }

    int Listen(const std::string &, const Uuid &, int, int, int channel) override
    {
        if (g_listenState.fail) {
            return -1;
        }
        return MakeListenFd(channel);
    }

    void UpdateCocConnectionParams(const Bluetooth::BluetoothSocketCocInfo &) override
    {
    }

    bool IsAllowSocketConnect(int32_t, const std::string &) override
    {
        return true;
    }
};

class FuzzSocketObserver : public IObexSocketObserver {
public:
    void OnConnect(std::shared_ptr<ObexSocketDevice> &) override
    {
    }
};

void EnsureFakeSocketService()
{
    static bool registered = false;
    if (registered) {
        return;
    }
    ClassFactory::RegisterClass(PROFILE_NAME_SPP, []() -> void * { return new FuzzSocketService(); });
    ProfileServiceManager::GetInstance()->SetProfileService(ADAPTER_BREDR, PROFILE_NAME_SPP);
    registered = true;
}

void EnsureFakeHwInterface()
{
    static bool registered = false;
    if (registered) {
        return;
    }
    g_fakeHwif.hwUpdateBtAudioLatency = FakeHwUpdateLatency;
    BluetoothHwInterface::GetInstance()->SetBtHwInterface(&g_fakeHwif);
    registered = true;
}

void DriveCreateSocket(FuzzedDataProvider &provider)
{
    EnsureFakeSocketService();
    g_listenState.fail = provider.ConsumeBool();
    g_listenState.mode = provider.ConsumeIntegralInRange<int>(0, FUZZ_MAX_SOCKET_MODES - 1);
    g_listenState.psm = provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_MAX_PSM);
    int32_t rfcommChannel = provider.ConsumeBool() ? 1 : 0;
    int32_t psm = 0;
    int psmCase = provider.ConsumeIntegralInRange<int>(0, FUZZ_PSM_CASE_DYNAMIC);
    if (psmCase == FUZZ_PSM_CASE_STATIC) {
        psm = FUZZ_STATIC_PSM;
    } else if (psmCase == FUZZ_PSM_CASE_DYNAMIC) {
        psm = FUZZ_DYNAMIC_PSM;
    }
    if (rfcommChannel == 0 && psm == 0) {
        psm = FUZZ_STATIC_PSM;
    }
    ObexServerSocket socket("FuzzOpp", rfcommChannel, psm, FUZZ_SERVICE_UUID, nullptr);
    (void)socket.CreateSocket(0);
    (void)socket.GetL2capPsm();
    socket.SetL2capPsm(provider.ConsumeIntegral<int32_t>());
    CloseListenFds();
}

void ResetPollState(ObexServerSocketThread &thread)
{
    thread.cmdFdr_ = -1;
    thread.cmdFdw_ = -1;
    thread.pollCount_ = 0;
    for (int index = 0; index < MAX_POLL; index++) {
        thread.pollSlotArray_[index].pfd.fd = -1;
        thread.pollSlotIndex_[index] = index;
    }
}

void DriveThreadPoll(FuzzedDataProvider &provider)
{
    ObexServerSocketThread thread;
    ResetPollState(thread);
    int fds[FUZZ_FD_PAIR_LEN] = {-1, -1};
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, fds) != 0) {
        return;
    }
    close(fds[1]);
    thread.AddPoll(fds[0], static_cast<int>(SocketType::TYPE_RFCOMM),
        static_cast<int>(OBEX_SOCK_THREAD_FD_RD));
    struct pollfd pfds[MAX_POLL] = {};
    thread.PreparePollFds(pfds, MAX_POLL);
    short revents = static_cast<short>(provider.ConsumeBool() ? POLLOUT : (POLLERR | POLLHUP));
    for (int index = 0; index < MAX_POLL; index++) {
        if (pfds[index].fd == fds[0]) {
            pfds[index].revents = revents;
        }
    }
    thread.fdErrCountMap_.EnsureInsert(fds[0], FUZZ_ERR_TIMES_THRESHOLD);
    thread.onConnectMap_.EnsureInsert(fds[0], std::make_shared<FuzzSocketObserver>());
    thread.ProcessDataSock(pfds, thread.pollCount_);
    (void)thread.ProcessCmdSock();
    if (fcntl(fds[0], F_GETFD) != -1) {
        close(fds[0]);
    }
}

void DriveParseLatencyConfig(FuzzedDataProvider &provider)
{
    AvSyncManager manager;
    (void)manager.ParseLatencyConfig(nullptr);

    cJSON *number = cJSON_CreateNumber(provider.ConsumeIntegral<int32_t>());
    if (number != nullptr) {
        (void)manager.ParseLatencyConfig(number);
        cJSON_Delete(number);
    }
    cJSON *array = cJSON_CreateArray();
    if (array == nullptr) {
        return;
    }
    (void)cJSON_AddItemToArray(array, cJSON_CreateNumber(provider.ConsumeIntegral<int32_t>()));
    (void)cJSON_AddItemToArray(array, cJSON_CreateObject());
    cJSON *emptyBase = cJSON_CreateObject();
    (void)cJSON_AddItemToObject(emptyBase, "latencyBase", cJSON_CreateArray());
    cJSON_AddItemToArray(array, emptyBase);
    (void)manager.ParseLatencyConfig(array);
    cJSON_Delete(array);

    cJSON *valid = cJSON_Parse(FUZZ_LATENCY_JSON);
    if (valid != nullptr) {
        (void)manager.ParseLatencyConfig(valid);
        cJSON_Delete(valid);
    }
}

void DriveAvSync(FuzzedDataProvider &provider)
{
    EnsureFakeHwInterface();
    AvSyncManager manager;
    RawAddress addr(FUZZ_TEST_ADDR);
    manager.SaveHiechoAvLatency(addr, provider.ConsumeIntegralInRange<int32_t>(FUZZ_MIN_LATENCY, FUZZ_MAX_LATENCY));
    manager.UpdateBtAudioLatency(addr);
    manager.ClearLatencyInfoByAddr(addr);
    manager.ClearLatencyInfo();

    AvSyncConfigInfo configInfo;
    configInfo.AddLatencyBaseByDeviceName("dev", provider.ConsumeIntegral<int32_t>());
    configInfo.AddLatencyBaseByModelId("model", provider.ConsumeIntegral<int32_t>());
    configInfo.AddLatencyBaseByNewModelId("new", provider.ConsumeIntegral<int32_t>());
    configInfo.ClearLatencyInfo();
    DriveParseLatencyConfig(provider);
}
}  // namespace

bool DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < FUZZ_MIN_INPUT_LEN) {
        return false;
    }
    FuzzedDataProvider provider(data, size);
    DriveCreateSocket(provider);
    DriveThreadPoll(provider);
    DriveAvSync(provider);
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
    OHOS::bluetooth::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}
