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

#include "profileproxy_fuzzer.h"

#include <cstddef>
#include <fcntl.h>
#include <unistd.h>

#include <cstdint>
#include <string>
#include <vector>

#include "bluetooth_a2dp_a2dpCodecInfo.h"
#include "bluetooth_a2dp_a2dpCodecStatus.h"
#include "bluetooth_a2dp_sink_observer_stub.h"
#include "bluetooth_a2dp_sink_proxy.h"
#include "bluetooth_a2dp_src_observer_stub.h"
#include "bluetooth_a2dp_src_proxy.h"
#include "bluetooth_audio_manager_proxy.h"
#include "bluetooth_hfp_ag_observer_stub.h"
#include "bluetooth_hfp_ag_proxy.h"
#include "bluetooth_hfp_hf_call.h"
#include "bluetooth_hfp_hf_observer_stub.h"
#include "bluetooth_hfp_hf_proxy.h"
#include "bluetooth_hid_device_info.h"
#include "bluetooth_hid_device_observer_stub.h"
#include "bluetooth_hid_device_proxy.h"
#include "bluetooth_hid_device_qos_parcel.h"
#include "bluetooth_hid_device_sdp_parcel.h"
#include "bluetooth_hid_host_observer_stub.h"
#include "bluetooth_hid_host_proxy.h"
#include "bluetooth_map_mse_observer_stub.h"
#include "bluetooth_map_mse_proxy.h"
#include "bluetooth_opp_observer_stub.h"
#include "bluetooth_opp_proxy.h"
#include "bluetooth_opp_transfer_information.h"
#include "bluetooth_pan_observer_stub.h"
#include "bluetooth_pan_proxy.h"
#include "bluetooth_pbap_pse_observer_stub.h"
#include "bluetooth_pbap_pse_proxy.h"
#include "bluetooth_phone_state.h"
#include "bluetooth_raw_address.h"
#include "bluetooth_socket_coc.h"
#include "bluetooth_socket_observer_stub.h"
#include "bluetooth_socket_proxy.h"
#include "bt_uuid.h"
#include "../ipc_proxy_fuzz_utils.h"
#include "../../bt_utils/fuzztest_utils.h"
#include "fuzzer/FuzzedDataProvider.h"

namespace OHOS {
namespace Bluetooth {
namespace {
constexpr int32_t FUZZ_STUB_OK = 0;
constexpr int IPC_FUZZ_INVALID_FD = -1;
constexpr int IPC_FUZZ_MIN_VALID_FD = 0;

constexpr uint32_t A2DP_SRC_OBSERVER_CODES[] = {
    static_cast<uint32_t>(
        BluetoothA2dpSourceObserverInterfaceCode::BT_A2DP_SRC_OBSERVER_CONNECTION_STATE_CHANGED),
    static_cast<uint32_t>(
        BluetoothA2dpSourceObserverInterfaceCode::BT_A2DP_SRC_OBSERVER_PLAYING_STATUS_CHANGED),
    static_cast<uint32_t>(
        BluetoothA2dpSourceObserverInterfaceCode::BT_A2DP_SRC_OBSERVER_CONFIGURATION_CHANGED),
    static_cast<uint32_t>(
        BluetoothA2dpSourceObserverInterfaceCode::BT_A2DP_SRC_OBSERVER_MEDIASTACK_CHANGED),
    static_cast<uint32_t>(
        BluetoothA2dpSourceObserverInterfaceCode::BT_A2DP_SRC_OBSERVER_VIRTUALDEVICE_CHANGED),
    static_cast<uint32_t>(
        BluetoothA2dpSourceObserverInterfaceCode::BT_A2DP_SRC_OBSERVER_CAPTURE_CONNECTION_STATE_CHANGED),
};
constexpr uint32_t A2DP_SINK_OBSERVER_CODES[] = {
    static_cast<uint32_t>(
        BluetoothA2dpSinkObserverInterfaceCode::BT_A2DP_SINK_OBSERVER_CONNECTION_STATE_CHANGED),
};
constexpr uint32_t HFP_AG_OBSERVER_CODES[] = {
    static_cast<uint32_t>(BluetoothHfpAgObserverInterfaceCode::BT_HFP_AG_OBSERVER_CONNECTION_STATE_CHANGED),
    static_cast<uint32_t>(BluetoothHfpAgObserverInterfaceCode::BT_HFP_AG_OBSERVER_SCO_STATE_CHANGED),
    static_cast<uint32_t>(BluetoothHfpAgObserverInterfaceCode::BT_HFP_AG_OBSERVER_ACTIVE_DEVICE_CHANGED),
    static_cast<uint32_t>(BluetoothHfpAgObserverInterfaceCode::BT_HFP_AG_OBSERVER_HF_ENHANCED_DRIVER_SAFETY_CHANGED),
    static_cast<uint32_t>(BluetoothHfpAgObserverInterfaceCode::BT_HFP_AG_OBSERVER_HFP_STACK_CHANGED),
    static_cast<uint32_t>(BluetoothHfpAgObserverInterfaceCode::BT_HFP_AG_OBSERVER_VIRTUALDEVICE_CHANGED),
};
constexpr uint32_t HFP_HF_OBSERVER_CODES[] = {
    static_cast<uint32_t>(BluetoothHfpHfObserverInterfaceCode::BT_HFP_HF_OBSERVER_CONNECTION_STATE_CHANGED),
    static_cast<uint32_t>(BluetoothHfpHfObserverInterfaceCode::BT_HFP_HF_OBSERVER_SCO_STATE_CHANGED),
    static_cast<uint32_t>(BluetoothHfpHfObserverInterfaceCode::BT_HFP_HF_OBSERVER_CALL_CHANGED),
    static_cast<uint32_t>(BluetoothHfpHfObserverInterfaceCode::BT_HFP_HF_OBSERVER_SIGNAL_STRENGTH_CHANGED),
    static_cast<uint32_t>(BluetoothHfpHfObserverInterfaceCode::BT_HFP_HF_OBSERVER_REGISTRATION_STATUS_CHANGED),
    static_cast<uint32_t>(BluetoothHfpHfObserverInterfaceCode::BT_HFP_HF_OBSERVER_ROAMING_STATUS_CHANGED),
    static_cast<uint32_t>(BluetoothHfpHfObserverInterfaceCode::BT_HFP_HF_OBSERVER_OPERATOR_SELECTION_CHANGED),
    static_cast<uint32_t>(BluetoothHfpHfObserverInterfaceCode::BT_HFP_HF_OBSERVER_SUBSCRIBER_NUMBER_CHANGED),
    static_cast<uint32_t>(
        BluetoothHfpHfObserverInterfaceCode::BT_HFP_HF_OBSERVER_VOICE_RECOGNITION_STATUS_CHANGED),
    static_cast<uint32_t>(BluetoothHfpHfObserverInterfaceCode::BT_HFP_HF_OBSERVER_IN_BAND_RING_TONE_CHANGED),
};
constexpr uint32_t OPP_OBSERVER_CODES[] = {
    static_cast<uint32_t>(BluetoothOppObserverInterfaceCode::OPP_ON_RECEIVE_INCOMING_FILE_CHANGED),
    static_cast<uint32_t>(BluetoothOppObserverInterfaceCode::OPP_ON_TRANSFER_STATE_CHANGED),
};
constexpr uint32_t HID_HOST_OBSERVER_CODES[] = {
    static_cast<uint32_t>(
        BluetoothHidHostObserverInterfaceCode::COMMAND_ON_CONNECTION_STATE_CHANGED),
};
constexpr uint32_t HID_DEVICE_OBSERVER_CODES[] = {
    static_cast<uint32_t>(
        BluetoothHidDeviceObserverInterfaceCode::COMMAND_ON_CONNECTION_STATE_CHANGED),
    static_cast<uint32_t>(
        BluetoothHidDeviceObserverInterfaceCode::COMMAND_ON_APP_STATUS_CHANGED),
    static_cast<uint32_t>(
        BluetoothHidDeviceObserverInterfaceCode::COMMAND_ON_GET_REPORT),
    static_cast<uint32_t>(
        BluetoothHidDeviceObserverInterfaceCode::COMMAND_ON_INTERRUPT_DATA),
    static_cast<uint32_t>(
        BluetoothHidDeviceObserverInterfaceCode::COMMAND_ON_SET_PROTOCOL),
    static_cast<uint32_t>(
        BluetoothHidDeviceObserverInterfaceCode::COMMAND_ON_SET_REPORT),
    static_cast<uint32_t>(
        BluetoothHidDeviceObserverInterfaceCode::COMMAND_ON_VIRTUAL_CABLE_UNPLUG),
};
constexpr uint32_t PAN_OBSERVER_CODES[] = {
    static_cast<uint32_t>(
        BluetoothPanObserverInterfaceCode::COMMAND_ON_CONNECTION_STATE_CHANGED),
};
constexpr uint32_t PBAP_PSE_OBSERVER_CODES[] = {
    static_cast<uint32_t>(
        BluetoothPbapPseObserverInterfaceCode::PBAP_PSE_ON_CONNECTION_STATE_CHANGE),
};
constexpr uint32_t MAP_MSE_OBSERVER_CODES[] = {
    static_cast<uint32_t>(
        BluetoothMapMseObserverInterfaceCode::MSE_ON_CONNECTION_STATE_CHANGED),
};
constexpr uint32_t SOCKET_OBSERVER_CODES[] = {
    static_cast<uint32_t>(
        BluetoothSocketObserverInterfaceCode::BT_SOCKET_OBSERVER_CONNECTION_STATE_CHANGED),
};

// Empty interface implementations: only the local stubs are driven, so callbacks never fire over IPC.
class A2dpSrcObserverNoop : public BluetoothA2dpSrcObserverStub {
public:
    void OnConnectionStateChanged(const bluetooth::RawAddress &, int, int) override {}
    void OnPlayingStatusChanged(const bluetooth::RawAddress &, int, int) override {}
    void OnConfigurationChanged(const bluetooth::RawAddress &, const BluetoothA2dpCodecInfo &, int) override {}
    void OnMediaStackChanged(const bluetooth::RawAddress &, int) override {}
    void OnVirtualDeviceChanged(int32_t, std::string) override {}
    void OnCaptureConnectionStateChanged(const bluetooth::RawAddress &, int,
        const BluetoothA2dpCodecInfo &) override {}
};

class A2dpSinkObserverNoop : public BluetoothA2dpSinkObserverStub {
public:
    void OnConnectionStateChanged(const bluetooth::RawAddress &, int, int) override {}
};

class HfpAgObserverNoop : public BluetoothHfpAgObserverStub {
public:
    void OnConnectionStateChanged(const BluetoothRawAddress &, int, int) override {}
    void OnScoStateChanged(const BluetoothRawAddress &, int, int) override {}
    void OnActiveDeviceChanged(const BluetoothRawAddress &) override {}
    void OnHfEnhancedDriverSafetyChanged(const BluetoothRawAddress &, int) override {}
    void OnHfpStackChanged(const BluetoothRawAddress &, int) override {}
    void OnVirtualDeviceChanged(int32_t, std::string) override {}
};

class HfpHfObserverNoop : public BluetoothHfpHfObserverStub {
public:
    void OnConnectionStateChanged(const BluetoothRawAddress &, int, int) override {}
    void OnScoStateChanged(const BluetoothRawAddress &, int) override {}
    void OnCallChanged(const BluetoothRawAddress &, const BluetoothHfpHfCall &) override {}
    void OnSignalStrengthChanged(const BluetoothRawAddress &, int) override {}
    void OnRegistrationStatusChanged(const BluetoothRawAddress &, int) override {}
    void OnRoamingStatusChanged(const BluetoothRawAddress &, int) override {}
    void OnOperatorSelectionChanged(const BluetoothRawAddress &, const std::string &) override {}
    void OnSubscriberNumberChanged(const BluetoothRawAddress &, const std::string &) override {}
    void OnVoiceRecognitionStatusChanged(const BluetoothRawAddress &, int) override {}
    void OnInBandRingToneChanged(const BluetoothRawAddress &, int) override {}
};

class OppObserverNoop : public BluetoothOppObserverStub {
public:
    void OnReceiveIncomingFileChanged(const BluetoothIOppTransferInformation &) override {}
    void OnTransferStateChanged(const BluetoothIOppTransferInformation &) override {}
};

class HidHostObserverNoop : public BluetoothHidHostObserverStub {
public:
    ErrCode OnConnectionStateChanged(const BluetoothRawAddress &, int, int) override
    {
        return FUZZ_STUB_OK;
    }
};

class HidDeviceObserverNoop : public BluetoothHidDeviceObserverStub {
public:
    ErrCode OnAppStatusChanged(int) override
    {
        return FUZZ_STUB_OK;
    }
    ErrCode OnConnectionStateChanged(const BluetoothRawAddress &, int) override
    {
        return FUZZ_STUB_OK;
    }
    ErrCode OnGetReport(int, int, uint16_t) override
    {
        return FUZZ_STUB_OK;
    }
    ErrCode OnInterruptDataReceived(int, std::vector<uint8_t>) override
    {
        return FUZZ_STUB_OK;
    }
    ErrCode OnSetProtocol(int) override
    {
        return FUZZ_STUB_OK;
    }
    ErrCode OnSetReport(int, int, std::vector<uint8_t>) override
    {
        return FUZZ_STUB_OK;
    }
    ErrCode OnVirtualCableUnplug() override
    {
        return FUZZ_STUB_OK;
    }
};

class PanObserverNoop : public BluetoothPanObserverStub {
public:
    ErrCode OnConnectionStateChanged(const BluetoothRawAddress &, int, int, int) override
    {
        return FUZZ_STUB_OK;
    }
};

class PbapPseObserverNoop : public BluetoothPbapPseObserverStub {
public:
    void OnConnectionStateChanged(const BluetoothRawAddress &, int32_t, int32_t) override {}
};

class MapMseObserverNoop : public BluetoothMapMseObserverStub {
public:
    void OnConnectionStateChanged(const BluetoothRawAddress &, int32_t, int32_t) override {}
};

class ClientSocketObserverNoop : public BluetoothClientSocketObserverStub {
public:
    void OnConnectionStateChanged(const CallbackParam &) override {}
};

class ServerSocketObserverNoop : public BluetoothServerSocketObserverStub {
};

struct ProfileArgs {
    std::string address;
    std::string text;
    std::string text2;
    std::vector<int32_t> states;
    std::vector<int32_t> sessions;
    std::vector<std::string> textList;
    std::vector<uint8_t> bytes;
    std::vector<bluetooth::BluetoothA2dpStreamInfo> streamInfos;
    std::vector<BluetoothRawAddress> addressList;
    std::vector<bluetooth::RawAddress> a2dpAddressList;
    std::vector<BluetoothHfpHfCall> calls;
    std::vector<BluetoothIOppTransferFileHolder> fileHolders;
    bluetooth::RawAddress a2dpAddress;
    BluetoothRawAddress rawAddress;
    BluetoothA2dpCodecInfo codecInfo;
    BluetoothHfpHfCall call;
    BluetoothPhoneState phoneState;
    BluetoothIOppTransferInformation transferInfo;
    BluetoothHidDeviceSdp sdp;
    BluetoothHidDeviceQos inQos;
    BluetoothHidDeviceQos outQos;
    BluetoothSocketCocInfo cocInfo;
    ConnectSocketParam connectParam {};
    ListenSocketParam listenParam {};
    bluetooth::Uuid uuid;
    sptr<IBluetoothA2dpSourceObserver> a2dpSrcObserver;
    sptr<IBluetoothA2dpSinkObserver> a2dpSinkObserver;
    sptr<IBluetoothHfpAgObserver> hfpAgObserver;
    sptr<IBluetoothHfpHfObserver> hfpHfObserver;
    sptr<IBluetoothOppObserver> oppObserver;
    sptr<IBluetoothHidHostObserver> hidHostObserver;
    sptr<IBluetoothHidDeviceObserver> hidDeviceObserver;
    sptr<IBluetoothPanObserver> panObserver;
    sptr<IBluetoothPbapPseObserver> pbapPseObserver;
    sptr<IBluetoothMapMseObserver> mapMseObserver;
    sptr<IBluetoothClientSocketObserver> socketClientObserver;
    sptr<IBluetoothServerSocketObserver> socketServerObserver;
    int32_t value = 0;
    int32_t value2 = 0;
    int32_t value3 = 0;
    int32_t outInt = 0;
    uint32_t u32 = 0;
    uint32_t timeStamp = 0;
    uint64_t u64 = 0;
    uint16_t u16 = 0;
    uint8_t u8 = 0;
    uint8_t u8b = 0;
    uint8_t a2dpState = 0;
    uint8_t hfpState = 0;
    bool flag = false;
    bool outFlag = false;
    ReportType reportType = REPORT_TYPE_INPUT;
    ErrorReason errorReason = RSP_SUCCESS;
};

void FillProfileObservers(ProfileArgs &args)
{
    args.a2dpSrcObserver = new A2dpSrcObserverNoop();
    args.a2dpSinkObserver = new A2dpSinkObserverNoop();
    args.hfpAgObserver = new HfpAgObserverNoop();
    args.hfpHfObserver = new HfpHfObserverNoop();
    args.oppObserver = new OppObserverNoop();
    args.hidHostObserver = new HidHostObserverNoop();
    args.hidDeviceObserver = new HidDeviceObserverNoop();
    args.panObserver = new PanObserverNoop();
    args.pbapPseObserver = new PbapPseObserverNoop();
    args.mapMseObserver = new MapMseObserverNoop();
    args.socketClientObserver = new ClientSocketObserverNoop();
    args.socketServerObserver = new ServerSocketObserverNoop();
}

void FillSocketParams(ProfileArgs &args)
{
    args.connectParam.addr = args.address;
    args.connectParam.uuid = args.uuid;
    args.connectParam.securityFlag = args.value;
    args.connectParam.type = args.value2;
    args.connectParam.psm = args.value3;
    args.listenParam.name = args.text;
    args.listenParam.uuid = args.uuid;
    args.listenParam.securityFlag = args.value;
    args.listenParam.type = args.value2;
    args.listenParam.observer = args.socketServerObserver;
    args.listenParam.psm = args.value3;
}

// Process-lifetime readable fd: the OPP proxies marshal it into the request and never close it.
int FuzzFileFd()
{
    static int fileFd = open("/dev/null", O_RDONLY);
    return fileFd;
}

void FillProfileArgs(ProfileArgs &args, FuzzedDataProvider &provider)
{
    args.address = Fuzz::ConsumeAddress(provider);
    args.text = Fuzz::ConsumeShortString(provider);
    args.text2 = Fuzz::ConsumeShortString(provider);
    args.value = provider.ConsumeIntegral<int32_t>();
    args.value2 = provider.ConsumeIntegral<int32_t>();
    args.value3 = provider.ConsumeIntegral<int32_t>();
    args.u32 = provider.ConsumeIntegral<uint32_t>();
    args.u64 = provider.ConsumeIntegral<uint64_t>();
    args.u16 = provider.ConsumeIntegral<uint16_t>();
    args.u8 = provider.ConsumeIntegral<uint8_t>();
    args.u8b = provider.ConsumeIntegral<uint8_t>();
    args.flag = provider.ConsumeBool();
    args.reportType = provider.ConsumeBool() ? REPORT_TYPE_INPUT : REPORT_TYPE_OUTPUT;
    args.errorReason = provider.ConsumeBool() ? RSP_SUCCESS : RSP_INVALID_REP_ID;
    args.a2dpAddress = bluetooth::RawAddress(args.address);
    args.rawAddress = BluetoothRawAddress(args.address);
    args.uuid = bluetooth::Uuid::ConvertFrom16Bits(args.u16);
    args.states = {args.value, args.value2};
    args.sessions = {args.value, args.value2};
    args.bytes = provider.ConsumeBytes<uint8_t>(Fuzz::IPC_FUZZ_PAYLOAD_MAX_LEN);
    if (args.bytes.empty()) {
        args.bytes.push_back(args.u8);
    }
    args.textList.push_back(args.text);
    args.textList.push_back(args.text2);
    args.addressList.emplace_back(args.address);
    args.a2dpAddressList.emplace_back(args.address);
    args.streamInfos.emplace_back();
    args.calls.emplace_back();
    args.fileHolders.emplace_back(args.text, static_cast<int64_t>(args.value), FuzzFileFd());
    args.cocInfo.addr = args.address;
    args.cocInfo.minInterval = args.value;
    args.cocInfo.maxInterval = args.value2;
    args.cocInfo.peripheralLatency = args.value3;
    args.cocInfo.supervisionTimeout = args.value;
    args.cocInfo.minConnEventLen = args.value2;
    args.cocInfo.maxConnEventLen = args.value3;
    FillProfileObservers(args);
    FillSocketParams(args);
}

void CloseFdIfValid(int &fd)
{
    if (fd >= IPC_FUZZ_MIN_VALID_FD) {
        (void)close(fd);
        fd = IPC_FUZZ_INVALID_FD;
    }
}
} // namespace

void DriveA2dpSrcFirst(BluetoothA2dpSrcProxy &proxy, ProfileArgs &args)
{
    proxy.Connect(args.a2dpAddress);
    proxy.Disconnect(args.a2dpAddress);
    proxy.RegisterObserver(args.a2dpSrcObserver);
    proxy.DeregisterObserver(args.a2dpSrcObserver);
    proxy.GetDevicesByStates(args.states, args.a2dpAddressList);
    proxy.GetDeviceState(args.a2dpAddress, args.outInt);
    proxy.GetPlayingState(args.a2dpAddress, args.outInt);
    proxy.SetConnectStrategy(args.a2dpAddress, args.value);
    proxy.GetConnectStrategy(args.a2dpAddress, args.outInt);
    proxy.SetActiveSinkDevice(args.a2dpAddress);
    proxy.GetActiveSinkDevice();
    proxy.GetCodecStatus(args.a2dpAddress);
    proxy.GetCodecPreference(args.a2dpAddress, args.codecInfo);
    proxy.SetCodecPreference(args.a2dpAddress, args.codecInfo);
    proxy.SwitchOptionalCodecs(args.a2dpAddress, args.flag);
}

void DriveA2dpSrcSecond(BluetoothA2dpSrcProxy &proxy, ProfileArgs &args)
{
    proxy.GetOptionalCodecsSupportState(args.a2dpAddress);
    proxy.StartPlaying(args.a2dpAddress);
    proxy.SuspendPlaying(args.a2dpAddress);
    proxy.StopPlaying(args.a2dpAddress);
    proxy.WriteFrame(args.bytes.data(), static_cast<uint32_t>(args.bytes.size()));
    proxy.GetRenderPosition(args.a2dpAddress, args.u32, args.u64, args.timeStamp);
    proxy.OffloadStartPlaying(args.a2dpAddress, args.sessions);
    proxy.OffloadStopPlaying(args.a2dpAddress, args.sessions);
    proxy.A2dpOffloadSessionPathRequest(args.a2dpAddress, args.streamInfos);
    proxy.GetOffloadCodecStatus(args.a2dpAddress);
    proxy.EnableAutoPlay(args.a2dpAddress);
    proxy.DisableAutoPlay(args.a2dpAddress, args.value);
    proxy.GetAutoPlayDisabledDuration(args.a2dpAddress, args.outInt);
    proxy.GetVirtualDeviceList(args.textList);
    proxy.UpdateVirtualDevice(args.value, args.text);
}

void DriveA2dpSrcProxy(ProfileArgs &args, uint32_t seed)
{
    sptr<Fuzz::FuzzRemoteObject> remote = new Fuzz::FuzzRemoteObject(
        IBluetoothA2dpSrc::GetDescriptor(), Fuzz::IpcDomain::A2DP_SRC, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothA2dpSrcProxy proxy(remoteObject);
    DriveA2dpSrcFirst(proxy, args);
    DriveA2dpSrcSecond(proxy, args);
}

void DriveA2dpSinkProxy(ProfileArgs &args, uint32_t seed)
{
    sptr<Fuzz::FuzzRemoteObject> remote = new Fuzz::FuzzRemoteObject(
        IBluetoothA2dpSink::GetDescriptor(), Fuzz::IpcDomain::A2DP_SINK, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothA2dpSinkProxy proxy(remoteObject);
    proxy.Connect(args.a2dpAddress);
    proxy.Disconnect(args.a2dpAddress);
    proxy.RegisterObserver(args.a2dpSinkObserver);
    proxy.DeregisterObserver(args.a2dpSinkObserver);
    proxy.GetDevicesByStates(args.states);
    proxy.GetDeviceState(args.a2dpAddress);
    proxy.GetPlayingState(args.a2dpAddress, args.outInt);
    proxy.SetConnectStrategy(args.a2dpAddress, args.value);
    proxy.GetConnectStrategy(args.a2dpAddress);
    proxy.SendDelay(args.a2dpAddress, args.value);
}

void DriveHfpAgFirst(BluetoothHfpAgProxy &proxy, ProfileArgs &args)
{
    proxy.GetConnectDevices(args.addressList);
    proxy.GetDevicesByStates(args.states, args.addressList);
    proxy.GetDeviceState(args.rawAddress, args.outInt);
    proxy.Connect(args.rawAddress);
    proxy.Disconnect(args.rawAddress);
    proxy.GetScoState(args.rawAddress);
    proxy.ConnectSco(args.u8);
    proxy.DisconnectSco(args.u8);
    proxy.ConnectSco();
    proxy.DisconnectSco();
    proxy.PhoneStateChanged(args.phoneState);
    proxy.ClccResponse(args.value, args.value2, args.value3, args.value, args.flag, args.text, args.value2);
    proxy.OpenVoiceRecognition(args.rawAddress);
    proxy.CloseVoiceRecognition(args.rawAddress);
    proxy.IsAudioConnected(args.outFlag);
}

void DriveHfpAgSecond(BluetoothHfpAgProxy &proxy, ProfileArgs &args)
{
    proxy.SetActiveDevice(args.rawAddress);
    proxy.IntoMock(args.rawAddress, args.value);
    proxy.SendNoCarrier(args.rawAddress);
    proxy.GetActiveDevice();
    proxy.RegisterObserver(args.hfpAgObserver);
    proxy.DeregisterObserver(args.hfpAgObserver);
    proxy.SetConnectStrategy(args.rawAddress, args.value);
    proxy.GetConnectStrategy(args.rawAddress, args.outInt);
    proxy.IsInbandRingingEnabled(args.outFlag);
    proxy.CallDetailsChanged(args.value, args.value2);
    proxy.IsHfpFeatureSupported(args.rawAddress, args.outFlag, args.value);
    proxy.EnableBtCallLog(args.flag);
    proxy.GetVirtualDeviceList(args.textList);
    proxy.UpdateVirtualDevice(args.value, args.text);
    proxy.GetCurrentCallType(args.outInt);
}

void DriveHfpAgProxy(ProfileArgs &args, uint32_t seed)
{
    sptr<Fuzz::FuzzRemoteObject> remote = new Fuzz::FuzzRemoteObject(
        IBluetoothHfpAg::GetDescriptor(), Fuzz::IpcDomain::HFP_AG, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothHfpAgProxy proxy(remoteObject);
    DriveHfpAgFirst(proxy, args);
    DriveHfpAgSecond(proxy, args);
}

void DriveHfpHfFirst(BluetoothHfpHfProxy &proxy, ProfileArgs &args)
{
    proxy.ConnectSco(args.rawAddress);
    proxy.DisconnectSco(args.rawAddress);
    proxy.GetDevicesByStates(args.states, args.addressList);
    proxy.GetDeviceState(args.rawAddress);
    proxy.GetScoState(args.rawAddress);
    proxy.SendDTMFTone(args.rawAddress, args.u8);
    proxy.Connect(args.rawAddress);
    proxy.Disconnect(args.rawAddress);
    proxy.OpenVoiceRecognition(args.rawAddress);
    proxy.CloseVoiceRecognition(args.rawAddress);
    proxy.GetCurrentCallList(args.rawAddress, args.calls);
    proxy.AcceptIncomingCall(args.rawAddress, args.value);
    proxy.HoldActiveCall(args.rawAddress);
}

void DriveHfpHfSecond(BluetoothHfpHfProxy &proxy, ProfileArgs &args)
{
    proxy.RejectIncomingCall(args.rawAddress);
    proxy.SendKeyPressed(args.rawAddress);
    proxy.HandleIncomingCall(args.rawAddress, args.value);
    proxy.HandleMultiCall(args.rawAddress, args.value, args.value2);
    proxy.DialLastNumber(args.rawAddress);
    proxy.DialMemory(args.rawAddress, args.value);
    proxy.SendVoiceTag(args.rawAddress, args.value);
    proxy.FinishActiveCall(args.rawAddress, args.call);
    proxy.StartDial(args.rawAddress, args.text, args.call);
    proxy.RegisterObserver(args.hfpHfObserver);
    proxy.DeregisterObserver(args.hfpHfObserver);
    proxy.SetConnectStrategy(args.rawAddress, args.value);
    proxy.GetConnectStrategy(args.rawAddress, args.outInt);
}

void DriveHfpHfProxy(ProfileArgs &args, uint32_t seed)
{
    sptr<Fuzz::FuzzRemoteObject> remote = new Fuzz::FuzzRemoteObject(
        IBluetoothHfpHf::GetDescriptor(), Fuzz::IpcDomain::HFP_HF, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothHfpHfProxy proxy(remoteObject);
    DriveHfpHfFirst(proxy, args);
    DriveHfpHfSecond(proxy, args);
}

void DriveOppProxy(ProfileArgs &args, uint32_t seed)
{
    sptr<Fuzz::FuzzRemoteObject> remote = new Fuzz::FuzzRemoteObject(
        IBluetoothOpp::GetDescriptor(), Fuzz::IpcDomain::OPP, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothOppProxy proxy(remoteObject);
    proxy.SendFile(args.text, args.fileHolders, args.outFlag);
    proxy.SetIncomingFileConfirmation(args.flag, FuzzFileFd());
    proxy.GetCurrentTransferInformation(args.transferInfo);
    proxy.CancelTransfer();
    proxy.SetLastReceivedFileUri(args.text);
    proxy.RegisterObserver(args.oppObserver);
    proxy.DeregisterObserver(args.oppObserver);
    proxy.GetDeviceState(args.rawAddress, args.outInt);
    proxy.GetDevicesByStates(args.states, args.addressList);
}

void DriveHidHostProxy(ProfileArgs &args, uint32_t seed)
{
    sptr<Fuzz::FuzzRemoteObject> remote = new Fuzz::FuzzRemoteObject(
        IBluetoothHidHost::GetDescriptor(), Fuzz::IpcDomain::HID_HOST, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothHidHostProxy proxy(remoteObject);
    proxy.Connect(args.rawAddress);
    proxy.Disconnect(args.rawAddress);
    proxy.GetDeviceState(args.rawAddress, args.outInt);
    proxy.GetDevicesByStates(args.states, args.addressList);
    proxy.RegisterObserver(args.hidHostObserver);
    proxy.DeregisterObserver(args.hidHostObserver);
    proxy.HidHostVCUnplug(args.text, args.u8, args.u16, args.u8b, args.outInt);
    proxy.HidHostSendData(args.text, args.u8, args.u16, args.u8b, args.outInt);
    proxy.HidHostSetReport(args.text, args.u8, args.text2, args.outInt);
    proxy.HidHostGetReport(args.text, args.u8, args.u16, args.u8b, args.outInt);
    proxy.SetConnectStrategy(args.rawAddress, args.value);
    proxy.GetConnectStrategy(args.rawAddress, args.outInt);
}

void DriveHidDeviceProxy(ProfileArgs &args, uint32_t seed)
{
    sptr<Fuzz::FuzzRemoteObject> remote = new Fuzz::FuzzRemoteObject(
        IBluetoothHidDevice::GetDescriptor(), Fuzz::IpcDomain::HID_DEVICE, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothHidDeviceProxy proxy(remoteObject);
    proxy.RegisterHidDevice(args.sdp, args.inQos, args.outQos);
    proxy.UnregisterHidDevice();
    proxy.GetConnectionState(args.rawAddress, args.outInt);
    proxy.GetConnectedDevices(args.addressList);
    proxy.Connect(args.rawAddress);
    proxy.Disconnect();
    proxy.RegisterObserver(args.hidDeviceObserver);
    proxy.DeregisterObserver(args.hidDeviceObserver);
    proxy.SendReport(args.value, args.bytes);
    proxy.ReplyReport(args.reportType, args.value, args.bytes);
    proxy.ReportError(args.errorReason);
    proxy.SetConnectStrategy(args.rawAddress, args.value);
    proxy.GetConnectStrategy(args.rawAddress, args.outInt);
}

void DrivePanProxy(ProfileArgs &args, uint32_t seed)
{
    sptr<Fuzz::FuzzRemoteObject> remote = new Fuzz::FuzzRemoteObject(
        IBluetoothPan::GetDescriptor(), Fuzz::IpcDomain::PAN, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothPanProxy proxy(remoteObject);
    proxy.Connect(args.rawAddress);
    proxy.Disconnect(args.rawAddress);
    proxy.GetDeviceState(args.rawAddress, args.outInt);
    proxy.GetDevicesByStates(args.states, args.addressList);
    proxy.RegisterObserver(args.panObserver);
    proxy.DeregisterObserver(args.panObserver);
    proxy.SetTethering(args.flag);
    proxy.IsTetheringOn(args.outFlag);
    proxy.SetConnectStrategy(args.rawAddress, args.value);
    proxy.GetConnectStrategy(args.rawAddress, args.outInt);
}

void DrivePbapPseProxy(ProfileArgs &args, uint32_t seed)
{
    sptr<Fuzz::FuzzRemoteObject> remote = new Fuzz::FuzzRemoteObject(
        IBluetoothPbapPse::GetDescriptor(), Fuzz::IpcDomain::PBAP_PSE, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothPbapPseProxy proxy(remoteObject);
    proxy.GetDeviceState(args.rawAddress, args.outInt);
    proxy.GetDevicesByStates(args.states, args.addressList);
    proxy.Disconnect(args.rawAddress);
    proxy.SetConnectionStrategy(args.rawAddress, args.value);
    proxy.GetConnectionStrategy(args.rawAddress, args.outInt);
    proxy.SetShareType(args.rawAddress, args.value);
    proxy.GetShareType(args.rawAddress, args.outInt);
    proxy.SetPhoneBookAccessAuthorization(args.rawAddress, args.value);
    proxy.GetPhoneBookAccessAuthorization(args.rawAddress, args.outInt);
    proxy.RegisterObserver(args.pbapPseObserver);
    proxy.DeregisterObserver(args.pbapPseObserver);
}

void DriveAudioManagerProxy(ProfileArgs &args, uint32_t seed)
{
    sptr<Fuzz::FuzzRemoteObject> remote = new Fuzz::FuzzRemoteObject(
        IBluetoothAudioManager::GetDescriptor(), Fuzz::IpcDomain::AUDIO_MANAGER, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothAudioManagerProxy proxy(remoteObject);
    proxy.EnableWearDetection(args.text);
    proxy.DisableWearDetection(args.text);
    proxy.GetWearDetectionState(args.text, args.outInt);
    proxy.IsDeviceWearing(args.rawAddress);
    proxy.IsWearDetectionSupported(args.rawAddress, args.outFlag);
    proxy.SendDeviceSelection(args.rawAddress, args.value, args.value2, args.value3);
    proxy.GetProfileStatus(args.rawAddress, args.a2dpState, args.hfpState);
}

void DriveMapMseProxy(ProfileArgs &args, uint32_t seed)
{
    sptr<Fuzz::FuzzRemoteObject> remote = new Fuzz::FuzzRemoteObject(
        IBluetoothMapMse::GetDescriptor(), Fuzz::IpcDomain::MAP_MSE, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothMapMseProxy proxy(remoteObject);
    proxy.GetDeviceState(args.rawAddress, args.outInt);
    proxy.GetDevicesByStates(args.states, args.addressList);
    proxy.Disconnect(args.rawAddress);
    proxy.SetConnectionStrategy(args.rawAddress, args.value);
    proxy.GetConnectionStrategy(args.rawAddress, args.outInt);
    proxy.SetMessageAccessAuthorization(args.rawAddress, args.value);
    proxy.GetMessageAccessAuthorization(args.rawAddress, args.outInt);
    proxy.RegisterObserver(args.mapMseObserver);
    proxy.DeregisterObserver(args.mapMseObserver);
}

void DriveSocketProxy(ProfileArgs &args, uint32_t seed)
{
    sptr<Fuzz::FuzzRemoteObject> remote = new Fuzz::FuzzRemoteObject(
        IBluetoothSocket::GetDescriptor(), Fuzz::IpcDomain::SOCKET, seed);
    sptr<IRemoteObject> remoteObject = remote;
    BluetoothSocketProxy proxy(remoteObject);
    int connectFd = IPC_FUZZ_INVALID_FD;
    int listenFd = IPC_FUZZ_INVALID_FD;
    proxy.Connect(args.connectParam, connectFd);
    CloseFdIfValid(connectFd);
    proxy.Listen(args.listenParam, listenFd);
    CloseFdIfValid(listenFd);
    proxy.DeregisterServerObserver(args.socketServerObserver);
    proxy.RegisterClientObserver(args.rawAddress, args.uuid, args.socketClientObserver);
    proxy.DeregisterClientObserver(args.rawAddress, args.uuid, args.socketClientObserver);
    proxy.UpdateCocConnectionParams(args.cocInfo);
    proxy.IsAllowSocketConnect(args.value, args.text, args.outFlag);
}

void DriveProfileStubs(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    A2dpSrcObserverNoop a2dpSrc;
    A2dpSinkObserverNoop a2dpSink;
    HfpAgObserverNoop hfpAg;
    HfpHfObserverNoop hfpHf;
    OppObserverNoop opp;
    HidHostObserverNoop hidHost;
    HidDeviceObserverNoop hidDevice;
    PanObserverNoop pan;
    PbapPseObserverNoop pbapPse;
    MapMseObserverNoop mapMse;
    ClientSocketObserverNoop clientSocket;
    ServerSocketObserverNoop serverSocket;
    Fuzz::DriveStubCodes(a2dpSrc, A2DP_SRC_OBSERVER_CODES,
        sizeof(A2DP_SRC_OBSERVER_CODES) / sizeof(A2DP_SRC_OBSERVER_CODES[0]), provider);
    Fuzz::DriveStubCodes(a2dpSink, A2DP_SINK_OBSERVER_CODES,
        sizeof(A2DP_SINK_OBSERVER_CODES) / sizeof(A2DP_SINK_OBSERVER_CODES[0]), provider);
    Fuzz::DriveStubCodes(hfpAg, HFP_AG_OBSERVER_CODES,
        sizeof(HFP_AG_OBSERVER_CODES) / sizeof(HFP_AG_OBSERVER_CODES[0]), provider);
    Fuzz::DriveStubCodes(hfpHf, HFP_HF_OBSERVER_CODES,
        sizeof(HFP_HF_OBSERVER_CODES) / sizeof(HFP_HF_OBSERVER_CODES[0]), provider);
    Fuzz::DriveStubCodes(opp, OPP_OBSERVER_CODES,
        sizeof(OPP_OBSERVER_CODES) / sizeof(OPP_OBSERVER_CODES[0]), provider);
    Fuzz::DriveStubCodes(hidHost, HID_HOST_OBSERVER_CODES,
        sizeof(HID_HOST_OBSERVER_CODES) / sizeof(HID_HOST_OBSERVER_CODES[0]), provider);
    Fuzz::DriveStubCodes(hidDevice, HID_DEVICE_OBSERVER_CODES,
        sizeof(HID_DEVICE_OBSERVER_CODES) / sizeof(HID_DEVICE_OBSERVER_CODES[0]), provider);
    Fuzz::DriveStubCodes(pan, PAN_OBSERVER_CODES,
        sizeof(PAN_OBSERVER_CODES) / sizeof(PAN_OBSERVER_CODES[0]), provider);
    Fuzz::DriveStubCodes(pbapPse, PBAP_PSE_OBSERVER_CODES,
        sizeof(PBAP_PSE_OBSERVER_CODES) / sizeof(PBAP_PSE_OBSERVER_CODES[0]), provider);
    Fuzz::DriveStubCodes(mapMse, MAP_MSE_OBSERVER_CODES,
        sizeof(MAP_MSE_OBSERVER_CODES) / sizeof(MAP_MSE_OBSERVER_CODES[0]), provider);
    Fuzz::DriveStubCodes(clientSocket, SOCKET_OBSERVER_CODES,
        sizeof(SOCKET_OBSERVER_CODES) / sizeof(SOCKET_OBSERVER_CODES[0]), provider);
    // The server socket stub registers no dispatch code; drive its default branch with the socket code.
    Fuzz::DriveStubCodes(serverSocket, SOCKET_OBSERVER_CODES,
        sizeof(SOCKET_OBSERVER_CODES) / sizeof(SOCKET_OBSERVER_CODES[0]), provider);
}

void FuzzProfileProxy(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    uint32_t seed = provider.ConsumeIntegral<uint32_t>();
    ProfileArgs args;
    FillProfileArgs(args, provider);
    DriveA2dpSrcProxy(args, seed);
    DriveA2dpSinkProxy(args, seed);
    DriveHfpAgProxy(args, seed);
    DriveHfpHfProxy(args, seed);
    DriveOppProxy(args, seed);
    DriveHidHostProxy(args, seed);
    DriveHidDeviceProxy(args, seed);
    DrivePanProxy(args, seed);
    DrivePbapPseProxy(args, seed);
    DriveAudioManagerProxy(args, seed);
    DriveMapMseProxy(args, seed);
    DriveSocketProxy(args, seed);
    DriveProfileStubs(data, size);
}
} // namespace Bluetooth
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < OHOS::FUZZ_DATA_LEN) {
        return 0;
    }
    OHOS::Bluetooth::FuzzProfileProxy(data, size);
    return 0;
}
