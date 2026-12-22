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

#include "inner_profile_fuzzer.h"

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>

#include "bluetooth_a2dp_snk.h"
#include "bluetooth_a2dp_src.h"
#include "bluetooth_address_info.h"
#include "bluetooth_audio_manager.h"
#include "bluetooth_bas_host.h"
#include "bluetooth_device_class.h"
#include "bluetooth_errorcode.h"
#include "bluetooth_hfp_ag.h"
#include "bluetooth_hfp_hf.h"
#include "bluetooth_hid_device.h"
#include "bluetooth_hid_host.h"
#include "bluetooth_hid_device_info.h"
#include "bluetooth_host.h"
#include "bluetooth_log.h"
#include "bluetooth_map_mse.h"
#include "bluetooth_oob_data.h"
#include "bluetooth_opp.h"
#include "bluetooth_pan.h"
#include "bluetooth_pbap_pse.h"
#include "bluetooth_remote_device.h"
#include "bluetooth_socket.h"
#include "bluetooth_socket_inputstream.h"
#include "bluetooth_socket_outputstream.h"
#include "bluetooth_switch_module.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "inner_api_fuzz_utils.h"
#include "uuid.h"

namespace OHOS {
namespace Bluetooth {
namespace {
using Fuzz::ConsumeAddress;
using Fuzz::ConsumeBytes;
using Fuzz::ConsumeUuidString;
using Fuzz::UseResult;


constexpr int32_t TRANSPORT_MAX = 3;
constexpr int32_t STATE_MAX = 8;
constexpr int32_t CALL_INDEX_MAX = 7;
constexpr int32_t CALL_ID_MAX = 32;
constexpr int32_t SOCKET_TYPE_MAX = 1;
constexpr int32_t SOCKET_BUFFER_MAX = 0x10000;
constexpr int32_t PSM_MAX = 0xFFFF;
constexpr size_t SOCKET_IO_MAX = 64;
constexpr int SOCKET_FD_PAIR = 2;
constexpr int32_t ACCEPT_TIMEOUT_MAX = 100;
constexpr int32_t NUM_CLASS_MAX = 0x1F00;
constexpr const char *OPP_TEST_FILE_PATH = "/data/local/tmp/pr10_fuzz_not_exist";

// 返回非 0：BluetoothSwitchModule 会取消 10s 超时任务，避免每个输入堆积 ffrt 定时器。
class FuzzSwitchAction : public IBluetoothSwitchAction {
public:
    int EnableBluetooth(bool, std::string, bool) override
    {
        return BT_ERR_INTERNAL_ERROR;
    }
    int DisableBluetooth(std::string, bool) override
    {
        return BT_ERR_INTERNAL_ERROR;
    }
    int EnableBluetoothToRestrictMode(std::string, bool) override
    {
        return BT_ERR_INTERNAL_ERROR;
    }
};

BluetoothRemoteDevice MakeDevice(FuzzedDataProvider &provider)
{
    return BluetoothRemoteDevice(ConsumeAddress(provider),
        provider.ConsumeIntegralInRange<int32_t>(0, TRANSPORT_MAX));
}

std::vector<int> MakeStateVector(FuzzedDataProvider &provider)
{
    std::vector<int> states;
    int32_t count = provider.ConsumeIntegralInRange<int32_t>(0, CALL_INDEX_MAX);
    for (int32_t i = 0; i < count; i++) {
        states.push_back(provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX));
    }
    return states;
}

UUID MakeUuid(FuzzedDataProvider &provider)
{
    return UUID::FromString(ConsumeUuidString(provider));
}

int MakeFdPair(int fds[SOCKET_FD_PAIR])
{
    return socketpair(AF_UNIX, SOCK_STREAM, 0, fds);
}

void OpDataClasses(FuzzedDataProvider &provider)
{
    UUID uuid = MakeUuid(provider);
    UseResult(uuid.ToString().size());
    UseResult(uuid.CompareTo(MakeUuid(provider)));
    UseResult(static_cast<int64_t>(uuid == MakeUuid(provider)));
    UseResult(uuid.GetMostSignificantBits());
    UseResult(uuid.GetLeastSignificantBits());
    UseResult(UUID::FromString(ConsumeUuidString(provider)).ToString().size());
    UUID bitsUuid = UUID(provider.ConsumeIntegral<long>(), provider.ConsumeIntegral<long>());
    UseResult(static_cast<int64_t>(bitsUuid.ConvertTo128Bits().size()));
    UseResult(UUID::ConvertFrom128Bits(bitsUuid.ConvertTo128Bits()).ToString().size());
    AddressInfo info;
    info.SetAddress(ConsumeAddress(provider));
    info.SetAddressType(static_cast<uint8_t>(provider.ConsumeIntegralInRange<int32_t>(0, TRANSPORT_MAX)));
    info.SetRawAddressType(static_cast<uint8_t>(provider.ConsumeIntegralInRange<int32_t>(0, TRANSPORT_MAX)));
    UseResult(info.HasAddressType());
    UseResult(info.GetRawAddressType());
    BluetoothDeviceClass deviceClass(provider.ConsumeIntegralInRange<int32_t>(0, NUM_CLASS_MAX));
    UseResult(deviceClass.GetMajorClass());
    UseResult(deviceClass.GetMajorMinorClass());
    UseResult(static_cast<int64_t>(deviceClass.IsProfileSupported(
        provider.ConsumeIntegralInRange<int32_t>(0, NUM_CLASS_MAX))));
    UseResult(static_cast<int64_t>(deviceClass.IsServiceSupported(
        provider.ConsumeIntegralInRange<int32_t>(0, NUM_CLASS_MAX))));
    OobData oob;
    oob.SetAddressWithType(ConsumeBytes(provider));
    oob.SetConfirmationHash(ConsumeBytes(provider));
    oob.SetRandomizerHash(ConsumeBytes(provider));
    oob.SetDeviceName(ConsumeUuidString(provider));
    oob.SetOobDataType(provider.ConsumeIntegral<uint8_t>());
    oob.SetDeviceRole(provider.ConsumeIntegral<uint8_t>());
    UseResult(oob.HasOobData());
    UseResult(oob.HasConfirmHash());
    UseResult(oob.HasRandomHash());
    UseResult(oob.HasDeviceName());
    UseResult(oob.HasAddressWithType());
}

void OpSocketStreams(FuzzedDataProvider &provider)
{
    int fds[SOCKET_FD_PAIR] = {-1, -1};
    if (MakeFdPair(fds) != 0) {
        return;
    }
    InputStream input(fds[0]);
    OutputStream output(fds[1]);
    std::vector<uint8_t> payload = ConsumeBytes(provider);
    UseResult(output.Write(payload.data(), payload.size()));
    if (!payload.empty()) {
        // 空 payload 时 recv 会一直阻塞，只在有数据时读。
        std::vector<uint8_t> buffer(SOCKET_IO_MAX, 0);
        UseResult(input.Read(buffer.data(), buffer.size()));
    }
    close(fds[0]);
    close(fds[1]);
}

void OpSockets(FuzzedDataProvider &provider)
{
    BluetoothRemoteDevice device = MakeDevice(provider);
    UUID uuid = MakeUuid(provider);
    BtSocketType type = static_cast<BtSocketType>(
        provider.ConsumeIntegralInRange<int32_t>(0, SOCKET_TYPE_MAX));
    ClientSocket client(device, uuid, type, provider.ConsumeBool());
    UseResult(client.Connect(provider.ConsumeIntegralInRange<int32_t>(0, PSM_MAX)));
    UseResult(static_cast<int64_t>(client.GetInputStream() != nullptr));
    UseResult(static_cast<int64_t>(client.GetOutputStream() != nullptr));
    UseResult(client.GetRemoteDevice().GetDeviceAddr().size());
    UseResult(client.IsConnected());
    UseResult(client.SetBufferSize(provider.ConsumeIntegralInRange<int32_t>(0, SOCKET_BUFFER_MAX)));
    UseResult(client.GetSocketFd());
    UseResult(client.GetL2capPsm());
    UseResult(client.GetRfcommScn());
    client.SetMaxTransmitPacketSize(static_cast<uint32_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, SOCKET_BUFFER_MAX)));
    client.SetMaxReceivePacketSize(static_cast<uint32_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, SOCKET_BUFFER_MAX)));
    UseResult(client.IsAllowSocketConnect(type));
    client.Close();
}

void OpServerSocket(FuzzedDataProvider &provider)
{
    UUID uuid = MakeUuid(provider);
    BtSocketType type = static_cast<BtSocketType>(
        provider.ConsumeIntegralInRange<int32_t>(0, SOCKET_TYPE_MAX));
    std::string name = ConsumeUuidString(provider);
    ServerSocket server(name, uuid, type, provider.ConsumeBool(),
        provider.ConsumeIntegralInRange<int32_t>(0, PSM_MAX));
    UseResult(static_cast<int64_t>(server.GetStringTag().size()));
    UseResult(server.GetL2capPsm());
    UseResult(server.GetRfcommScn());
    UseResult(server.GetSocketFd());
    UseResult(server.Listen());
    UseResult(server.Accept(provider.ConsumeIntegralInRange<int32_t>(0, ACCEPT_TIMEOUT_MAX)) != nullptr);
    server.Close();
    auto securityServer = SocketFactory::DataListenRfcommByServiceRecord(name, uuid);
    auto insecureServer = SocketFactory::DataListenInsecureRfcommByServiceRecord(name, uuid);
    BluetoothRemoteDevice device = MakeDevice(provider);
    auto dataSocket = SocketFactory::BuildRfcommDataSocketByServiceRecord(device, uuid);
    auto insecureDataSocket = SocketFactory::BuildInsecureRfcommDataSocketByServiceRecord(device, uuid);
    UseResult(static_cast<int64_t>(securityServer != nullptr));
    UseResult(static_cast<int64_t>(insecureServer != nullptr));
    UseResult(static_cast<int64_t>(dataSocket != nullptr));
    UseResult(static_cast<int64_t>(insecureDataSocket != nullptr));
}

void OpHfpHf(FuzzedDataProvider &provider)
{
    HandsFreeUnit *unit = HandsFreeUnit::GetProfile();
    if (unit == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    UseResult(unit->ConnectSco(device));
    UseResult(unit->DisconnectSco(device));
    UseResult(static_cast<int64_t>(unit->GetDevicesByStates(MakeStateVector(provider)).size()));
    UseResult(unit->GetDeviceState(device));
    UseResult(unit->GetScoState(device));
    UseResult(unit->SendDTMFTone(device, provider.ConsumeIntegral<uint8_t>()));
    UseResult(unit->Connect(device));
    UseResult(unit->Disconnect(device));
    UseResult(unit->OpenVoiceRecognition(device));
    UseResult(unit->CloseVoiceRecognition(device));
    UseResult(static_cast<int64_t>(unit->GetExistingCalls(device).size()));
    UseResult(unit->AcceptIncomingCall(device, provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX)));
    UseResult(unit->HoldActiveCall(device));
    UseResult(unit->RejectIncomingCall(device));
    UseResult(unit->SendKeyPressed(device));
    UseResult(unit->HandleIncomingCall(device, provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX)));
    UseResult(unit->HandleMultiCall(device, provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, CALL_INDEX_MAX)));
    UseResult(unit->DialLastNumber(device));
    UseResult(unit->DialMemory(device, provider.ConsumeIntegralInRange<int32_t>(0, CALL_INDEX_MAX)));
    UseResult(unit->SendVoiceTag(device, provider.ConsumeIntegralInRange<int32_t>(0, CALL_INDEX_MAX)));
    HandsFreeUnitCall call(device.GetDeviceAddr(), provider.ConsumeIntegralInRange<int32_t>(0, CALL_ID_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX), ConsumeUuidString(provider),
        provider.ConsumeBool(), provider.ConsumeBool(), provider.ConsumeBool());
    UseResult(unit->FinishActiveCall(device, call));
    UseResult(static_cast<int64_t>(unit->StartDial(device, ConsumeUuidString(provider)).has_value()));
    UseResult(unit->SetConnectStrategy(device, provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX)));
    int strategy = 0;
    UseResult(unit->GetConnectStrategy(device, strategy));
}

void OpHfpAg(FuzzedDataProvider &provider)
{
    HandsFreeAudioGateway *gateway = HandsFreeAudioGateway::GetProfile();
    if (gateway == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    std::vector<BluetoothRemoteDevice> devices;
    UseResult(gateway->GetConnectedDevices(devices));
    UseResult(static_cast<int64_t>(gateway->GetDevicesByStates(MakeStateVector(provider)).size()));
    int state = 0;
    UseResult(gateway->GetDeviceState(device, state));
    UseResult(gateway->Connect(device));
    UseResult(gateway->Disconnect(device));
    UseResult(gateway->GetScoState(device));
    UseResult(gateway->ConnectSco(provider.ConsumeIntegral<uint8_t>()));
    UseResult(gateway->DisconnectSco(provider.ConsumeIntegral<uint8_t>()));
    UseResult(gateway->ConnectSco());
    UseResult(gateway->DisconnectSco());
    gateway->PhoneStateChanged(provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX), ConsumeUuidString(provider),
        provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX), ConsumeUuidString(provider));
    gateway->ClccResponse(provider.ConsumeIntegralInRange<int32_t>(0, CALL_ID_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX), provider.ConsumeBool(),
        ConsumeUuidString(provider), provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX));
    UseResult(gateway->OpenVoiceRecognition(device));
    UseResult(gateway->CloseVoiceRecognition(device));
}

void OpHfpAgState(FuzzedDataProvider &provider)
{
    HandsFreeAudioGateway *gateway = HandsFreeAudioGateway::GetProfile();
    if (gateway == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    bool flag = false;
    UseResult(gateway->IsAudioConnected(flag));
    UseResult(gateway->SetActiveDevice(device));
    UseResult(static_cast<int64_t>(gateway->GetActiveDevice().GetDeviceAddr().size()));
    UseResult(gateway->IsInbandRingingEnabled(flag));
    gateway->CallDetailsChanged(provider.ConsumeIntegralInRange<int32_t>(0, CALL_ID_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX));
    gateway->EnableBtCallLog(provider.ConsumeBool());
    UseResult(gateway->IsVgsSupported(device, flag));
    std::vector<std::string> virtualDevices;
    gateway->GetVirtualDeviceList(virtualDevices);
    UseResult(gateway->IsVoiceRecognitionSupported(device, flag));
    int callType = 0;
    UseResult(gateway->GetCurrentCallType(callType));
}

void OpA2dpSrc(FuzzedDataProvider &provider)
{
    A2dpSource *source = A2dpSource::GetProfile();
    if (source == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    std::vector<BluetoothRemoteDevice> devices;
    UseResult(source->GetDevicesByStates(MakeStateVector(provider), devices));
    int state = 0;
    UseResult(source->GetDeviceState(device, state));
    UseResult(source->GetPlayingState(device));
    UseResult(source->Connect(device));
    UseResult(source->Disconnect(device));
    UseResult(source->SetActiveSinkDevice(device));
    UseResult(static_cast<int64_t>(source->GetActiveSinkDevice().GetDeviceAddr().size()));
    UseResult(source->SetConnectStrategy(device, provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX)));
    int strategy = 0;
    UseResult(source->GetConnectStrategy(device, strategy));
    UseResult(static_cast<int64_t>(source->GetCodecStatus(device).codecInfo.sampleRate));
    A2dpCodecInfo codecInfo;
    UseResult(source->GetCodecPreference(device, codecInfo));
    UseResult(source->SetCodecPreference(device, codecInfo));
    source->SwitchOptionalCodecs(device, provider.ConsumeBool());
    UseResult(source->GetOptionalCodecsSupportState(device));
}

void OpA2dpPlay(FuzzedDataProvider &provider)
{
    A2dpSource *source = A2dpSource::GetProfile();
    if (source == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    UseResult(source->StartPlaying(device));
    UseResult(source->SuspendPlaying(device));
    UseResult(source->StopPlaying(device));
    std::vector<uint8_t> frame = ConsumeBytes(provider);
    UseResult(source->WriteFrame(frame.data(), static_cast<uint32_t>(frame.size())));
    uint32_t delayValue = 0;
    uint64_t sendDataSize = 0;
    uint32_t timeStamp = 0;
    UseResult(source->GetRenderPosition(device, delayValue, sendDataSize, timeStamp));
    std::vector<int32_t> sessions = {provider.ConsumeIntegral<int32_t>()};
    UseResult(source->OffloadStartPlaying(device, sessions));
    UseResult(source->OffloadStopPlaying(device, sessions));
    std::vector<A2dpStreamInfo> streamInfo = {{0, 0, 0, false}};
    UseResult(source->A2dpOffloadSessionRequest(device, streamInfo));
    UseResult(static_cast<int64_t>(source->GetOffloadCodecStatus(device).offloadInfo.codecType));
    UseResult(source->EnableAutoPlay(device));
    UseResult(source->DisableAutoPlay(device, provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX)));
    int duration = 0;
    UseResult(source->GetAutoPlayDisabledDuration(device, duration));
    std::vector<std::string> virtualDevices;
    source->GetVirtualDeviceList(virtualDevices);
}

void OpA2dpSnk(FuzzedDataProvider &provider)
{
    A2dpSink *sink = A2dpSink::GetProfile();
    if (sink == nullptr) {
        return;
    }
    BluetoothRemoteDevice device = MakeDevice(provider);
    UseResult(static_cast<int64_t>(sink->GetDevicesByStates(MakeStateVector(provider)).size()));
    UseResult(sink->GetDeviceState(device));
    UseResult(sink->GetPlayingState(device));
    UseResult(sink->Connect(device));
    UseResult(sink->Disconnect(device));
    UseResult(sink->SetConnectStrategy(device, provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX)));
    UseResult(sink->GetConnectStrategy(device));
    UseResult(sink->SendDelay(device, static_cast<uint16_t>(
        provider.ConsumeIntegralInRange<int32_t>(0, PSM_MAX))));
}

void OpHid(FuzzedDataProvider &provider)
{
    BluetoothRemoteDevice device = MakeDevice(provider);
    AddressInfo info;
    info.SetAddress(device.GetDeviceAddr());
    info.SetAddressType(BT_TRANSPORT_BREDR);
    HidDevice *hidDevice = HidDevice::GetProfile();
    if (hidDevice != nullptr) {
        std::vector<BluetoothRemoteDevice> connected;
        UseResult(hidDevice->GetConnectedDevices(connected));
        int32_t state = 0;
        UseResult(hidDevice->GetConnectionState(device, state));
        UseResult(hidDevice->Connect(info));
        UseResult(hidDevice->Disconnect());
        UseResult(hidDevice->SendReport(provider.ConsumeIntegralInRange<int32_t>(0, CALL_ID_MAX),
            ConsumeBytes(provider)));
        UseResult(hidDevice->ReplyReport(REPORT_TYPE_INPUT,
            provider.ConsumeIntegralInRange<int32_t>(0, CALL_ID_MAX), ConsumeBytes(provider)));
        UseResult(hidDevice->ReportError(RSP_SUCCESS));
        UseResult(hidDevice->SetConnectStrategy(device, provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX)));
        int32_t strategy = 0;
        UseResult(hidDevice->GetConnectStrategy(device, strategy));
    }
    HidHost *hidHost = HidHost::GetProfile();
    if (hidHost == nullptr) {
        return;
    }
    std::vector<BluetoothRemoteDevice> hosts;
    UseResult(hidHost->GetDevicesByStates(MakeStateVector(provider), hosts));
    int32_t state = 0;
    UseResult(hidHost->GetDeviceState(device, state));
    UseResult(hidHost->Connect(device));
    UseResult(hidHost->Disconnect(device));
    UseResult(hidHost->SetConnectStrategy(device, provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX)));
    int32_t strategy = 0;
    UseResult(hidHost->GetConnectStrategy(device, strategy));
    std::string deviceId = device.GetDeviceAddr();
    uint16_t size = static_cast<uint16_t>(provider.ConsumeIntegralInRange<int32_t>(0, PSM_MAX));
    hidHost->HidHostVCUnplug(deviceId, provider.ConsumeIntegral<uint8_t>(), size,
        provider.ConsumeIntegral<uint8_t>());
    hidHost->HidHostSendData(deviceId, provider.ConsumeIntegral<uint8_t>(), size,
        provider.ConsumeIntegral<uint8_t>());
    std::string report = ConsumeUuidString(provider);
    hidHost->HidHostSetReport(deviceId, provider.ConsumeIntegral<uint8_t>(), report);
    hidHost->HidHostGetReport(deviceId, provider.ConsumeIntegral<uint8_t>(), size,
        provider.ConsumeIntegral<uint8_t>());
}

void OpOpp(FuzzedDataProvider &provider)
{
    Opp *opp = Opp::GetProfile();
    if (opp == nullptr) {
        return;
    }
    std::vector<BluetoothOppFileHolder> holders;
    BluetoothOppFileHolder holder(OPP_TEST_FILE_PATH, provider.ConsumeIntegral<int64_t>(),
        provider.ConsumeIntegral<int32_t>());
    holders.push_back(holder);
    bool result = false;
    UseResult(opp->SendFile(ConsumeAddress(provider), holders, result));
    UseResult(opp->SetIncomingFileConfirmation(provider.ConsumeBool(), provider.ConsumeIntegral<int32_t>()));
    BluetoothOppTransferInformation information;
    UseResult(opp->GetCurrentTransferInformation(information));
    UseResult(opp->CancelTransfer(result));
    UseResult(opp->SetLastReceivedFileUri(ConsumeUuidString(provider)));
    std::vector<BluetoothRemoteDevice> devices;
    UseResult(opp->GetDevicesByStates(MakeStateVector(provider), devices));
    int32_t state = 0;
    UseResult(opp->GetDeviceState(MakeDevice(provider), state));
}

void OpPan(FuzzedDataProvider &provider)
{
    Pan *pan = Pan::GetProfile();
    if (pan == nullptr) {
        return;
    }
    std::vector<BluetoothRemoteDevice> devices;
    UseResult(pan->GetDevicesByStates(MakeStateVector(provider), devices));
    int32_t state = 0;
    BluetoothRemoteDevice device = MakeDevice(provider);
    UseResult(pan->GetDeviceState(device, state));
    UseResult(pan->Disconnect(device));
    UseResult(pan->Connect(device));
    UseResult(pan->SetTethering(provider.ConsumeBool()));
    bool value = false;
    UseResult(pan->IsTetheringOn(value));
    UseResult(pan->IsPanSupported(value));
    UseResult(pan->SetConnectStrategy(device, provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX)));
    int32_t strategy = 0;
    UseResult(pan->GetConnectStrategy(device, strategy));
}

void OpPbapMap(FuzzedDataProvider &provider)
{
    PbapPse *pse = PbapPse::GetProfile();
    BluetoothRemoteDevice device = MakeDevice(provider);
    std::vector<BluetoothRemoteDevice> pseDevices;
    if (pse != nullptr) {
        UseResult(pse->GetDevicesByStates(MakeStateVector(provider), pseDevices));
        int32_t pseState = 0;
        UseResult(pse->GetDeviceState(device, pseState));
        UseResult(pse->Disconnect(device));
        UseResult(pse->SetConnectionStrategy(device, provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX)));
        int32_t strategy = 0;
        UseResult(pse->GetConnectionStrategy(device, strategy));
        UseResult(pse->SetShareType(device, provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX)));
        UseResult(pse->GetShareType(device, strategy));
    }
    MapMse *mse = MapMse::GetProfile();
    if (mse == nullptr) {
        return;
    }
    std::vector<BluetoothRemoteDevice> mseDevices;
    UseResult(mse->GetDevicesByStates(MakeStateVector(provider), mseDevices));
    int32_t mseState = 0;
    UseResult(mse->GetDeviceState(device, mseState));
    UseResult(mse->Disconnect(device));
    UseResult(mse->SetConnectionStrategy(device, provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX)));
    int32_t strategy = 0;
    UseResult(mse->GetConnectionStrategy(device, strategy));
    UseResult(mse->SetMessageAccessAuthorization(device,
        provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX)));
    UseResult(mse->GetMessageAccessAuthorization(device, strategy));
}

void OpAudioBas(FuzzedDataProvider &provider)
{
    BluetoothAudioManager &manager = BluetoothAudioManager::GetInstance();
    std::string address = ConsumeAddress(provider);
    UseResult(manager.EnableWearDetection(address));
    UseResult(manager.DisableWearDetection(address));
    int32_t state = 0;
    UseResult(manager.GetWearDetectionState(address, state));
    UseResult(manager.IsDeviceWearing(address));
    bool supported = false;
    UseResult(manager.IsWearDetectionSupported(address, supported));
    BluetoothRemoteDevice device = MakeDevice(provider);
    UseResult(manager.SendDeviceSelection(device, provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX),
        provider.ConsumeIntegralInRange<int32_t>(0, STATE_MAX)));
    uint8_t profile = 0;
    uint8_t status = 0;
    UseResult(manager.GetProfileStatus(device, profile, status));
    BluetoothBasHost *bas = BluetoothBasHost::GetProfile();
    if (bas == nullptr) {
        return;
    }
    bool basSupported = false;
    UseResult(bas->IsBasSupported(basSupported));
    UseResult(bas->GetBatteryLevel(ConsumeAddress(provider)));
    std::map<std::string, int32_t> batteryInfos;
    UseResult(bas->GetConnectedDeviceBatteryInfos(batteryInfos));
}

void OpSwitchModule(FuzzedDataProvider &provider)
{
    auto action = std::make_unique<FuzzSwitchAction>();
    BluetoothSwitchModule module(std::move(action));
    module.SetNoAutoConnect(provider.ConsumeBool());
    UseResult(module.ProcessBluetoothSwitchEvent(BluetoothSwitchEvent::ENABLE_BLUETOOTH,
        ConsumeUuidString(provider), provider.ConsumeBool()));
    UseResult(module.ProcessBluetoothSwitchEvent(BluetoothSwitchEvent::DISABLE_BLUETOOTH,
        ConsumeUuidString(provider), provider.ConsumeBool()));
    UseResult(module.ProcessBluetoothSwitchEvent(
        BluetoothSwitchEvent::ENABLE_BLUETOOTH_TO_RESTRICE_MODE, ConsumeUuidString(provider),
        provider.ConsumeBool()));
    UseResult(module.ProcessBluetoothSwitchEvent(BluetoothSwitchEvent::BLUETOOTH_ON));
    UseResult(module.ProcessBluetoothSwitchEvent(BluetoothSwitchEvent::BLUETOOTH_OFF));
    UseResult(module.ProcessBluetoothSwitchEvent(BluetoothSwitchEvent::BLUETOOTH_HALF));
    UseResult(module.ProcessBluetoothSwitchEvent(BluetoothSwitchEvent::NONE));
}

using OpFunc = void (*)(FuzzedDataProvider &);

constexpr OpFunc MAIN_OPS[] = {
    OpDataClasses, OpSocketStreams, OpSockets, OpServerSocket, OpHfpHf, OpHfpAg, OpHfpAgState,
    OpA2dpSrc, OpA2dpPlay, OpA2dpSnk, OpHid, OpOpp,
};
constexpr OpFunc EXTRA_OPS[] = {
    OpPan, OpPbapMap, OpAudioBas, OpSwitchModule,
};
constexpr uint32_t MAIN_OP_COUNT = sizeof(MAIN_OPS) / sizeof(MAIN_OPS[0]);
constexpr uint32_t OP_TOTAL = MAIN_OP_COUNT + sizeof(EXTRA_OPS) / sizeof(EXTRA_OPS[0]);
} // namespace

bool InnerProfileFuzzTest(const uint8_t *data, size_t size)
{
    if (data == nullptr || size == 0) {
        return false;
    }
    Fuzz::SeedFakeRemotes();
    FuzzedDataProvider provider(data, size);
    Fuzz::SetFakeBtState(Fuzz::FUZZ_BT_STATE_ON);
    uint32_t op = provider.ConsumeIntegralInRange<uint32_t>(0, OP_TOTAL - 1);
    if (op < MAIN_OP_COUNT) {
        MAIN_OPS[op](provider);
    } else {
        EXTRA_OPS[op - MAIN_OP_COUNT](provider);
    }
    Fuzz::ResetFakeRemotes();
    return true;
}
} // namespace Bluetooth
} // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr || size == 0) {
        return 0;
    }
    OHOS::Bluetooth::InnerProfileFuzzTest(data, size);
    return 0;
}
