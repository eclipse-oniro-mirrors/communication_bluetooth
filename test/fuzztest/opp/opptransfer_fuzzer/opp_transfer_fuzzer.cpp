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

#include "opp_transfer_fuzzer.h"

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "fuzzer/FuzzedDataProvider.h"
#include "message_parcel.h"
#include "parcel.h"
#include "../../obex/obex_fuzz_utils.h"

#undef private
#define private public

#include "bluetooth_opp_transfer_information.h"
#include "bt_chr_transaction_manager.h"
#include "obex_def.h"
#include "obex_server_session.h"
#include "obex_server_transport.h"
#include "obex_socket_device.h"
#include "opp_def.h"
#include "opp_message.h"
#include "opp_service_impl.h"
#include "opp_transfer.h"
#include "permission_manager.h"
#include "thread_util.h"

namespace OHOS {
namespace bluetooth {
namespace {
constexpr const char *FUZZ_TEST_ADDR = "11:22:33:44:55:66";
constexpr size_t FUZZ_MIN_INPUT_LEN = 4;
constexpr size_t FUZZ_MAX_STRING_LEN = 32;
constexpr int FUZZ_MAX_FILES = 3;
constexpr int64_t FUZZ_MAX_FILE_SIZE = 4096;
constexpr int32_t FUZZ_MAX_FD = 100;
constexpr int32_t FUZZ_INVALID_FD = -1;
constexpr int FUZZ_MAX_DIRECTION = 1;

std::string MakeString(FuzzedDataProvider &provider)
{
    return provider.ConsumeRandomLengthString(FUZZ_MAX_STRING_LEN);
}

std::vector<IOppTransferFileHolder> MakeFileHolders(FuzzedDataProvider &provider)
{
    std::vector<IOppTransferFileHolder> holders;
    int count = provider.ConsumeIntegralInRange<int>(0, FUZZ_MAX_FILES);
    for (int index = 0; index < count; ++index) {
        IOppTransferFileHolder holder;
        holder.SetFilePath(MakeString(provider));
        holder.SetFileSize(provider.ConsumeIntegralInRange<int64_t>(0, FUZZ_MAX_FILE_SIZE));
        holder.SetFileFd(FUZZ_INVALID_FD);
        holders.push_back(holder);
    }
    return holders;
}

IOppTransferInformation MakeTransferInfo(FuzzedDataProvider &provider)
{
    IOppTransferInformation info;
    info.SetFileName(MakeString(provider));
    info.SetFilePath(MakeString(provider));
    info.SetFileType(MakeString(provider));
    info.SetDeviceName(MakeString(provider));
    info.SetDeviceAddress(MakeString(provider));
    info.SetTotalBytes(provider.ConsumeIntegral<uint64_t>());
    info.SetCurrentBytes(provider.ConsumeIntegral<uint64_t>());
    info.SetFileFd(FUZZ_INVALID_FD);
    info.SetDirection(provider.ConsumeIntegralInRange<int>(0, FUZZ_MAX_DIRECTION));
    info.SetStatus(OPP_TRANSFER_STATUS_PENDING);
    info.SetResult(OPP_TRANSFER_RESULT_SUCCESS);
    return info;
}

OppServiceImpl *MakeService(OppServiceImpl &service)
{
    service.isAllowedOppReadFunc_ = [](const std::string &) { return true; };
    service.createOppSdpFunc_ = [](const std::string &) {};
    return &service;
}

void DriveTransferBasics(FuzzedDataProvider &provider)
{
    OppServiceImpl service;
    std::vector<IOppTransferFileHolder> holders = MakeFileHolders(provider);
    OppTransfer transfer(FUZZ_TEST_ADDR, holders, OPP_TRANSFER_DIRECTION_INBOUND, nullptr, MakeService(service));
    (void)transfer.GetFileNumber();
    (void)transfer.GetDeviceAddress();
    (void)transfer.GetDirection();
    (void)transfer.GetFirstTransferFileName();
    (void)transfer.GetCurrentTransferInformation();
    (void)transfer.StartTransfer();
    (void)transfer.CancelTransfer();
    transfer.SetConfirm(OPP_TRANSFER_CONFIRM_ACCEPT);
    (void)transfer.SetIncomingFileConfirmation(false, FUZZ_INVALID_FD);
    transfer.OnObexDisconnected();
    transfer.OnTransferPositionChange(provider.ConsumeIntegral<size_t>());
    transfer.OnTransferStateChange(OPP_TRANSFER_STATUS_RUNNING, OPP_TRANSFER_RESULT_SUCCESS);
    transfer.OnTransferStateChange(provider.ConsumeIntegral<int32_t>(), provider.ConsumeIntegral<int32_t>());
}

void DriveTransferStates(FuzzedDataProvider &provider)
{
    OppServiceImpl service;
    std::vector<IOppTransferFileHolder> holders = MakeFileHolders(provider);
    OppTransfer transfer(FUZZ_TEST_ADDR, holders, OPP_TRANSFER_DIRECTION_INBOUND, nullptr, MakeService(service));
    std::shared_ptr<IOppTransferInformation> file = nullptr;
    if (transfer.fileList_.Front(file)) {
        transfer.curretTransferInfo_ = file;
    }
    transfer.isConnected_ = provider.ConsumeBool();
    transfer.OnTransferStateChange(OPP_TRANSFER_STATUS_RUNNING, OPP_TRANSFER_RESULT_SUCCESS);
    transfer.OnTransferStateChange(OPP_TRANSFER_STATUS_FINISH, OPP_TRANSFER_RESULT_SUCCESS);
    transfer.OnTransferStateChange(OPP_TRANSFER_STATUS_FINISH, OPP_TRANSFER_RESULT_ERROR_TRANSFER_FAILED);
}

void DriveIncomingFile(FuzzedDataProvider &provider)
{
    OppServiceImpl service;
    std::vector<IOppTransferFileHolder> holders = MakeFileHolders(provider);
    OppTransfer inbound(FUZZ_TEST_ADDR, holders, OPP_TRANSFER_DIRECTION_INBOUND, nullptr, MakeService(service));
    inbound.SetConfirm(OPP_TRANSFER_CONFIRM_ACCEPT);
    IOppTransferInformation info = MakeTransferInfo(provider);
    (void)inbound.OnReceiveIncomingFile(info);
    (void)inbound.OnReceiveIncomingFile(info);

    OppTransfer outbound(FUZZ_TEST_ADDR, std::vector<IOppTransferFileHolder> {}, OPP_TRANSFER_DIRECTION_OUTBOUND,
        nullptr, &service);
    (void)outbound.OnReceiveIncomingFile(info);
    (void)outbound.StartTransfer();
    (void)outbound.CancelTransfer();
    (void)outbound.ConnectObex(nullptr);
}

void DriveConfirmWithSession(FuzzedDataProvider &provider)
{
    FuzzObexStream stream(std::vector<uint8_t> {}, SocketType::TYPE_RFCOMM, MAX_PACKET_SIZE);
    std::shared_ptr<ObexSocketDevice> device = stream.MakeSocketDevice();
    if (device == nullptr) {
        return;
    }
    std::shared_ptr<ObexServerTransport> transport = std::make_shared<ObexServerTransport>(device);
    std::shared_ptr<ObexServerSession> session = std::make_shared<ObexServerSession>(transport, nullptr);
    OppServiceImpl service;
    std::vector<IOppTransferFileHolder> holders = MakeFileHolders(provider);
    OppTransfer transfer(FUZZ_TEST_ADDR, holders, OPP_TRANSFER_DIRECTION_INBOUND, session, MakeService(service));
    int32_t fd = provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_MAX_FD);
    (void)transfer.SetIncomingFileConfirmation(true, fd);
}

void DriveStateMachine(FuzzedDataProvider &provider)
{
    FuzzObexStream stream(std::vector<uint8_t> {}, SocketType::TYPE_RFCOMM, MAX_PACKET_SIZE);
    std::shared_ptr<ObexSocketDevice> device = stream.MakeSocketDevice();
    if (device == nullptr) {
        return;
    }
    OppServiceImpl service;
    OppStateMachine machine(FUZZ_TEST_ADDR, device, MakeService(service));
    machine.Init();
    OppMessage sdpEvent(OPP_SDP_CMPL_EVT);
    sdpEvent.dev_ = MakeString(provider);
    (void)machine.ProcessMessage(sdpEvent);
    OppMessage connectEvent(OPP_CONNECT_REQ_EVT);
    (void)machine.ProcessMessage(connectEvent);
    OppMessage connectedEvent(OPP_CONNECTED_EVT);
    connectedEvent.dev_ = FUZZ_TEST_ADDR;
    (void)machine.ProcessMessage(connectedEvent);
    OppMessage disconnectEvent(OPP_DISCONNECT_REQ_EVT);
    (void)machine.ProcessMessage(disconnectEvent);
    OppMessage disconnectedEvent(OPP_DISCONNECTED_EVT);
    (void)machine.ProcessMessage(disconnectedEvent);
    (void)machine.GetDeviceStateInt();
    (void)machine.GetDeviceAdress();
}

void DriveServiceImpl(FuzzedDataProvider &provider)
{
    OppServiceImpl service;
    MakeService(service);
    RawAddress device(MakeString(provider));
    (void)service.GetDeviceState(device);
    (void)service.GetDevicesByStates(
        {OPP_STATE_DISCONNECTED, OPP_STATE_CONNECTING, OPP_STATE_CONNECTED, OPP_STATE_DISCONNECTING});
    (void)service.GetCurrentTransferInformation();
    (void)service.GetFirstTransferFileName(FUZZ_TEST_ADDR);
    service.RemoveTransfer(FUZZ_TEST_ADDR);
    service.RemoveAllDeviceTransfer(FUZZ_TEST_ADDR);
    service.OnObexDisconnected(FUZZ_TEST_ADDR);
    service.OnTransferPositionChange(FUZZ_TEST_ADDR, provider.ConsumeIntegral<size_t>());
    service.OnTransferStateChange(FUZZ_TEST_ADDR, OPP_TRANSFER_STATUS_FINISH, provider.ConsumeIntegral<int32_t>());
}

void FillTransferInfo(FuzzedDataProvider &provider, Bluetooth::BluetoothIOppTransferInformation &info)
{
    info.SetFileName(MakeString(provider));
    info.SetFilePath(MakeString(provider));
    info.SetFileType(MakeString(provider));
    info.SetDeviceName(MakeString(provider));
    info.SetDeviceAddress(MakeString(provider));
    info.SetDirection(provider.ConsumeIntegralInRange<int>(0, FUZZ_MAX_DIRECTION));
    info.SetStatus(provider.ConsumeIntegral<int32_t>());
    info.SetResult(provider.ConsumeIntegral<int32_t>());
    info.SetFileFd(FUZZ_INVALID_FD);
    info.SetTimeStamp(provider.ConsumeIntegral<uint64_t>());
    info.SetCurrentBytes(provider.ConsumeIntegral<uint64_t>());
    info.SetTotalBytes(provider.ConsumeIntegral<uint64_t>());
    info.SetIsAccept(provider.ConsumeIntegral<int32_t>());
    info.SetCurrentCount(provider.ConsumeIntegral<int32_t>());
    info.SetTotalCount(provider.ConsumeIntegral<int32_t>());
}

void FillFileHolder(FuzzedDataProvider &provider, Bluetooth::BluetoothIOppTransferFileHolder &holder)
{
    holder.SetFilePath(MakeString(provider));
    holder.SetFileSize(provider.ConsumeIntegral<int64_t>());
    holder.SetFileFd(FUZZ_INVALID_FD);
}

void DriveTransferParcel(const uint8_t *data, size_t size)
{
    MessageParcel raw;
    if (!raw.WriteBuffer(const_cast<uint8_t *>(data), size)) {
        return;
    }
    raw.RewindRead(0);
    Bluetooth::BluetoothIOppTransferInformation *info = Bluetooth::BluetoothIOppTransferInformation::Unmarshalling(raw);
    Bluetooth::BluetoothIOppTransferFileHolder *holder = nullptr;
    if (raw.RewindRead(0)) {
        holder = Bluetooth::BluetoothIOppTransferFileHolder::Unmarshalling(raw);
    }
    delete holder;
    delete info;

    FuzzedDataProvider provider(data, size);
    Bluetooth::BluetoothIOppTransferInformation writtenInfo;
    FillTransferInfo(provider, writtenInfo);
    MessageParcel infoParcel;
    if (writtenInfo.Marshalling(infoParcel) && infoParcel.RewindRead(0)) {
        Bluetooth::BluetoothIOppTransferInformation *parsedInfo =
            Bluetooth::BluetoothIOppTransferInformation::Unmarshalling(infoParcel);
        delete parsedInfo;
    }
    Bluetooth::BluetoothIOppTransferFileHolder writtenHolder;
    FillFileHolder(provider, writtenHolder);
    MessageParcel holderParcel;
    if (writtenHolder.Marshalling(holderParcel) && holderParcel.RewindRead(0)) {
        Bluetooth::BluetoothIOppTransferFileHolder *parsedHolder =
            Bluetooth::BluetoothIOppTransferFileHolder::Unmarshalling(holderParcel);
        delete parsedHolder;
    }
}
}  // namespace

bool DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < FUZZ_MIN_INPUT_LEN) {
        return false;
    }
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_OPP, ThreadUtil::NOT_SWITCH_THREAD);
    Bluetooth::PermissionManager::SetAllGranted();
    FuzzedDataProvider provider(data, size);
    DriveTransferBasics(provider);
    DriveTransferStates(provider);
    DriveIncomingFile(provider);
    DriveConfirmWithSession(provider);
    DriveStateMachine(provider);
    DriveServiceImpl(provider);
    DriveTransferParcel(data, size);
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
