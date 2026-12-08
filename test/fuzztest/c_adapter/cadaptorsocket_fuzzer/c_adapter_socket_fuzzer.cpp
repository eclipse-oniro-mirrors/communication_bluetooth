/**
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

#ifndef LOG_TAG
#define LOG_TAG "bt_fuzz_c_adapter_socket"
#endif

#include "c_adapter_socket_fuzzer.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

#include "c_adapter_fuzz_utils.h"
#include "bluetooth_log.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "ohos_bt_socket.h"
#include "ohos_bt_spp.h"

namespace OHOS {
namespace Bluetooth {
namespace CAdapterFuzz {
namespace {

constexpr int OP_COUNT = 10;
constexpr int OPS_PER_INPUT = 4;
constexpr int INVALID_ID = -1;
constexpr int SOCKET_TYPE_MAX = 2;
constexpr int PSM_MAX = 0xFFFF;
constexpr int BUFFER_SIZE_MAX = 0x10000;
constexpr int COC_INTERVAL_MAX = 0xFFFF;
constexpr int COC_LATENCY_MAX = 0xFFFF;
constexpr int COC_TIMEOUT_MAX = 0xFFFF;
constexpr int COC_EVENT_LEN_MAX = 0xFFFF;
constexpr int SOCKET_PRIORITY_COUNT = 3;
constexpr int IO_DATA_MAX = 64;

const char SOCKET_NAME[] = "fuzzSocket";
const char SPP_SERVICE_NAME[] = "fuzzSppService";

struct SocketParaStorage {
    std::string uuidText;
    BluetoothCreateSocketPara para {};
};

void FillSocketPara(FuzzedDataProvider &provider, SocketParaStorage &storage, bool forceType)
{
    storage.uuidText = MakeUuidString(provider);
    storage.para.uuid = MakeBtUuid(storage.uuidText);
    int type = provider.ConsumeIntegralInRange<int>(0, SOCKET_TYPE_MAX);
    if (forceType) {
        type = OHOS_SOCKET_L2CAP_LE;
    }
    storage.para.socketType = static_cast<BluetoothSocketType>(type);
    storage.para.isEncrypt = provider.ConsumeBool();
}

void OpServerCreate(FuzzedDataProvider &provider)
{
    SocketParaStorage storage;
    FillSocketPara(provider, storage, false);
    int serverId = SocketServerCreate(&storage.para, SOCKET_NAME);
    HILOGI("SocketServerCreate serverId: %{public}d type: %{public}d",
        serverId, static_cast<int>(storage.para.socketType));
    if (serverId >= 0) {
        int psm = SocketGetPsm(serverId);
        int scn = SocketGetScn(serverId);
        int closeRet = SocketServerClose(serverId);
        HILOGI("socket server psm: %{public}d scn: %{public}d close: %{public}d", psm, scn, closeRet);
    }
    int acceptRet = SocketServerAccept(INVALID_ID);
    int invalidCloseRet = SocketServerClose(INVALID_ID);
    HILOGI("SocketServerAccept invalid: %{public}d close invalid: %{public}d", acceptRet, invalidCloseRet);
}

void OpServerCreateL2cap(FuzzedDataProvider &provider)
{
    SocketParaStorage storage;
    FillSocketPara(provider, storage, true);
    int serverId = SocketServerCreate(&storage.para, SOCKET_NAME);
    HILOGI("SocketServerCreate l2cap serverId: %{public}d", serverId);
    if (serverId >= 0) {
        int closeRet = SocketServerClose(serverId);
        HILOGI("socket l2cap close: %{public}d", closeRet);
    }
    int nullRet = SocketServerCreate(nullptr, SOCKET_NAME);
    HILOGI("SocketServerCreate null: %{public}d", nullRet);
}

int SocketServerConnect(SocketParaStorage &storage, const BdAddr &addr, int psm, bool radioOff)
{
    if (!radioOff) {
        return INVALID_ID;
    }
    return SocketConnect(&storage.para, &addr, psm);
}

int SocketServerConnectEx(SocketParaStorage &storage, const BdAddr &addr, int psm, bool radioOff)
{
    if (!radioOff) {
        return INVALID_ID;
    }
    return SocketConnectEx(&storage.para, &addr, psm, &SocketCallbacks());
}

void OpConnect(FuzzedDataProvider &provider)
{
    SocketParaStorage storage;
    FillSocketPara(provider, storage, false);
    BdAddr addr = MakeBdAddr(provider);
    int psm = provider.ConsumeIntegralInRange<int>(0, PSM_MAX);
    // While the radio is on a real connect would page a peer and may block on the handshake.
    bool radioOff = (GetBtState() == OHOS_GAP_STATE_TURN_OFF) && !IsBleEnabled();
    int clientId = SocketServerConnect(storage, addr, psm, radioOff);
    if (clientId >= 0) {
        int disconnectRet = SocketDisconnect(clientId);
        HILOGI("socket immediate disconnect: %{public}d", disconnectRet);
    }
    int invalidRet = SocketDisconnect(INVALID_ID);
    HILOGI("SocketDisconnect invalid: %{public}d", invalidRet);
}

void OpConnectEx(FuzzedDataProvider &provider)
{
    SocketParaStorage storage;
    FillSocketPara(provider, storage, false);
    BdAddr addr = MakeBdAddr(provider);
    int psm = provider.ConsumeIntegralInRange<int>(0, PSM_MAX);
    bool radioOff = (GetBtState() == OHOS_GAP_STATE_TURN_OFF) && !IsBleEnabled();
    int clientId = SocketServerConnectEx(storage, addr, psm, radioOff);
    if (clientId >= 0) {
        int disconnectRet = SocketDisconnect(clientId);
        HILOGI("socket ex immediate disconnect: %{public}d", disconnectRet);
    }
    int nullRet = SocketConnectEx(nullptr, &addr, psm, &SocketCallbacks());
    HILOGI("SocketConnectEx null: %{public}d", nullRet);
}

void OpSocketQueries(FuzzedDataProvider &provider)
{
    BdAddr addr = MakeBdAddr(provider);
    BdAddr remote {};
    bool connected = IsSocketConnected(INVALID_ID);
    int remoteRet = SocketGetRemoteAddr(INVALID_ID, &remote);
    int nullRemoteRet = SocketGetRemoteAddr(INVALID_ID, nullptr);
    int randomRet = GetRandomAddress(&addr, &remote, provider.ConsumeIntegral<uint64_t>());
    int priorityRet = SetConnectionPriority(&addr, static_cast<BtSocketPriority>(
        provider.ConsumeIntegralInRange<int>(0, SOCKET_PRIORITY_COUNT - 1)));
    HILOGI("socket queries connected: %{public}d remote: %{public}d nullRemote: %{public}d", connected,
        remoteRet, nullRemoteRet);
    HILOGI("socket random: %{public}d priority: %{public}d", randomRet, priorityRet);
}

void OpSocketIo(FuzzedDataProvider &provider)
{
    std::array<uint8_t, IO_DATA_MAX> buffer {};
    auto bytes = provider.ConsumeBytes<uint8_t>(IO_DATA_MAX);
    for (size_t i = 0; i < bytes.size(); i++) {
        buffer[i] = bytes[i];
    }
    int readRet = SocketRead(INVALID_ID, buffer.data(), static_cast<uint32_t>(bytes.size()));
    int nullReadRet = SocketRead(INVALID_ID, nullptr, 0);
    int writeRet = SocketWrite(INVALID_ID, buffer.data(), static_cast<uint32_t>(bytes.size()));
    int nullWriteRet = SocketWrite(INVALID_ID, nullptr, 0);
    int bufferRet = SetSocketBufferSize(INVALID_ID, provider.ConsumeIntegralInRange<uint32_t>(0, BUFFER_SIZE_MAX));
    HILOGI("socket io read: %{public}d nullRead: %{public}d write: %{public}d nullWrite: %{public}d", readRet,
        nullReadRet, writeRet, nullWriteRet);
    HILOGI("socket buffer ret: %{public}d", bufferRet);
}

void OpCocAndFastConnection(FuzzedDataProvider &provider)
{
    BluetoothCocUpdateSocketParam param {};
    param.minInterval = provider.ConsumeIntegralInRange<int>(0, COC_INTERVAL_MAX);
    param.maxInterval = provider.ConsumeIntegralInRange<int>(0, COC_INTERVAL_MAX);
    param.peripheralLatency = provider.ConsumeIntegralInRange<int>(0, COC_LATENCY_MAX);
    param.supervisionTimeout = provider.ConsumeIntegralInRange<int>(0, COC_TIMEOUT_MAX);
    param.minConnEventLen = provider.ConsumeIntegralInRange<int>(0, COC_EVENT_LEN_MAX);
    param.maxConnEventLen = provider.ConsumeIntegralInRange<int>(0, COC_EVENT_LEN_MAX);
    BdAddr addr = MakeBdAddr(provider);
    int cocRet = SocketUpdateCocConnectionParams(&param, &addr);
    int nullRet = SocketUpdateCocConnectionParams(nullptr, &addr);
    int fastRet = SocketSetFastConnection(&addr);
    HILOGI("socket coc: %{public}d null: %{public}d fast: %{public}d", cocRet, nullRet, fastRet);
}

void OpSppServer(FuzzedDataProvider &provider)
{
    std::string text = MakeUuidString(provider);
    BtCreateSocketPara para {};
    para.uuid = MakeBtUuid(text);
    para.socketType = OHOS_SPP_SOCKET_RFCOMM;
    para.isEncrypt = provider.ConsumeBool();
    int serverId = SppServerCreate(&para, SPP_SERVICE_NAME, static_cast<unsigned int>(sizeof(SPP_SERVICE_NAME)));
    HILOGI("SppServerCreate serverId: %{public}d", serverId);
    if (serverId >= 0) {
        int closeRet = SppServerClose(serverId);
        HILOGI("SppServerClose ret: %{public}d", closeRet);
    }
    int acceptRet = SppServerAccept(INVALID_ID);
    int nullRet = SppServerCreate(nullptr, SPP_SERVICE_NAME, 0);
    HILOGI("SppServerAccept invalid: %{public}d null: %{public}d", acceptRet, nullRet);
}

void OpSppConnect(FuzzedDataProvider &provider)
{
    std::string text = MakeUuidString(provider);
    BtCreateSocketPara para {};
    para.uuid = MakeBtUuid(text);
    para.socketType = OHOS_SPP_SOCKET_RFCOMM;
    para.isEncrypt = provider.ConsumeBool();
    BdAddr addr = MakeBdAddr(provider);
    bool radioOff = (GetBtState() == OHOS_GAP_STATE_TURN_OFF) && !IsBleEnabled();
    int clientId = INVALID_ID;
    if (radioOff) {
        clientId = SppConnect(&para, &addr);
    }
    HILOGI("SppConnect clientId: %{public}d", clientId);
    if (clientId >= 0) {
        int disconnectRet = SppDisconnect(clientId);
        HILOGI("spp immediate disconnect: %{public}d", disconnectRet);
    }
    int nullRet = SppConnect(nullptr, &addr);
    HILOGI("SppConnect null: %{public}d", nullRet);
}

void OpSppQueries(FuzzedDataProvider &provider)
{
    BdAddr remote {};
    std::array<char, IO_DATA_MAX> buffer {};
    auto bytes = provider.ConsumeBytes<char>(IO_DATA_MAX);
    for (size_t i = 0; i < bytes.size(); i++) {
        buffer[i] = bytes[i];
    }
    bool connected = IsSppConnected(INVALID_ID);
    int remoteRet = SppGetRemoteAddr(INVALID_ID, &remote);
    int readRet = SppRead(INVALID_ID, buffer.data(), static_cast<unsigned int>(bytes.size()));
    int writeRet = SppWrite(INVALID_ID, buffer.data(), static_cast<unsigned int>(bytes.size()));
    int bufferRet = SppSetSocketBufferSize(INVALID_ID, provider.ConsumeIntegral<int>());
    int disconnectRet = SppDisconnect(INVALID_ID);
    HILOGI("spp queries connected: %{public}d remote: %{public}d read: %{public}d write: %{public}d", connected,
        remoteRet, readRet, writeRet);
    HILOGI("spp buffer: %{public}d disconnect invalid: %{public}d", bufferRet, disconnectRet);
}

}  // namespace

void RunSocketOps(FuzzedDataProvider &provider)
{
    using OpHandler = std::function<void(FuzzedDataProvider &)>;
    const std::array<OpHandler, OP_COUNT> ops = {
        [](FuzzedDataProvider &p) { OpServerCreate(p); },
        [](FuzzedDataProvider &p) { OpServerCreateL2cap(p); },
        [](FuzzedDataProvider &p) { OpConnect(p); },
        [](FuzzedDataProvider &p) { OpConnectEx(p); },
        [](FuzzedDataProvider &p) { OpSocketQueries(p); },
        [](FuzzedDataProvider &p) { OpSocketIo(p); },
        [](FuzzedDataProvider &p) { OpCocAndFastConnection(p); },
        [](FuzzedDataProvider &p) { OpSppServer(p); },
        [](FuzzedDataProvider &p) { OpSppConnect(p); },
        [](FuzzedDataProvider &p) { OpSppQueries(p); },
    };
    int first = provider.ConsumeIntegralInRange<int>(0, OP_COUNT - 1);
    for (int i = 0; i < OPS_PER_INPUT; i++) {
        ops[(first + i) % OP_COUNT](provider);
    }
}

bool FuzzCAdapterSocket(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < MIN_INPUT_LEN) {
        return false;
    }
    FuzzedDataProvider provider(data, size);
    RegisterAllCallbacks();
    RunSocketOps(provider);
    UnregisterAllCallbacks();
    return true;
}

}  // namespace CAdapterFuzz
}  // namespace Bluetooth
}  // namespace OHOS

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    OHOS::Bluetooth::CAdapterFuzz::Initialize(true);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    OHOS::Bluetooth::CAdapterFuzz::FuzzCAdapterSocket(data, size);
    return 0;
}
