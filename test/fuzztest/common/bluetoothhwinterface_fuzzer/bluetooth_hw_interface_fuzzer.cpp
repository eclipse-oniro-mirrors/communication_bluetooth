/*
 * Copyright (c) 2024 Huawei Device Co., Ltd. All rights reserved.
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

#include "bluetooth_hw_interface_fuzzer.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "permission_manager.h"
#include "bluetooth_hw_interface.h"
#include "common/bluetooth_hw_interface_hook.h"
#include "vendor_interface.h"
#include "bluetooth_log.h"
#include "securec.h"
#include "hiecho.h"

#include <cstdint>
#include <string>
#include <vector>

using namespace std;
using namespace OHOS::Bluetooth;

namespace OHOS {

    static constexpr uint8_t QUERY_BUSINESS_LEN = 2;

    // PR-4 CAV-003: hiecho message ids (defined in bluetooth_hw_interface.cpp, not exported by any header).
    static constexpr uint8_t HIECHO_DTS_CAP = 0x05;          // echo4,1
    static constexpr uint8_t HIECHO_WEAR_STATUS = 0x06;     // echo4,2
    static constexpr uint8_t HIECHO_DTS_REPORT = 0x07;       // echo4,3
    static constexpr uint8_t HIECHO_NOTIFY_OUTPUT_PATH = 0x22; // echo8,9
    static constexpr uint8_t HIECHO_DEVICE_DESCRIP = 0x23;   // echo9,1
    static constexpr uint8_t HIECHO_DEVICE_CONN = 0x24;      // echo9,2
    static constexpr uint8_t HIECHO_DEVICE_CTRL = 0x25;      // echo9,3 (no case in DispatchHiechoMessage)
    static constexpr uint8_t HIECHO_DEVICE_STATE = 0x26;     // echo9,4
    static constexpr uint8_t HIECHO_AUDIO_CAP_QUERY = 0x2D;  // echo8,A
    static constexpr uint8_t HIECHO_QUERY_BUSINESS = 0x10;   // echo5,A
    static constexpr uint8_t HIECHO_AUTO_CONN_SWITCH = 0x2E; // echo5,E
    static constexpr uint8_t HIECHO_FRAME_HEADER_LEN = 3;
    static constexpr uint8_t HIECHO_ARGS_LEN = 8;
    static constexpr uint8_t HIECHO_ADDR_LEN = 6;
    static constexpr uint8_t HIECHO_REQ = 0x01;
    static constexpr uint8_t HIECHO_RSP = 0x02;
    static constexpr uint8_t WEAR_STATUS_LEN = 3;
    static constexpr uint8_t AUDIO_CAP_QUERY_LEN = 13;
    static constexpr uint8_t DEVICE_FOUND_LEN = 2;
    static constexpr uint8_t DEVICE_FOUND_DESCRIPTION_LEN = 21;
    static constexpr uint16_t DTS_HEADER_LEN = 3;
    static constexpr uint8_t WEAR_STATUS_INVALID = 0xFF;
    // fixed address handed to the handlers that store per-address state in singletons
    static const uint8_t HIECHO_FIXED_ADDR[HIECHO_ADDR_LEN] = { 0x11, 0x22, 0x33, 0x44, 0x55, 0x66 };
    static const char * const KEEP_BLE_SCAN_CALLERS[] = { "softbus_server", "com.test.pkgname", "" };
    volatile int32_t g_hwSink = 0;

    // Fills args[0..5] with the fixed address for message types that remember the address.
    void FillFrameArgs(uint8_t msgType, uint8_t *args, FuzzedDataProvider &provider)
    {
        for (uint8_t i = 0; i < HIECHO_ARGS_LEN; i++) {
            bool fixed = (i < HIECHO_ADDR_LEN) && (msgType == HIECHO_AUDIO_CAP_QUERY);
            args[i] = fixed ? HIECHO_FIXED_ADDR[i] : provider.ConsumeIntegral<uint8_t>();
        }
    }

    void TestHiechoHookCallbacks(FuzzedDataProvider &provider)
    {
        bluetooth::HfpAgServiceFuncs hfpFuncs {};
        bluetooth::GetHfpAgServiceFuncs(hfpFuncs);
        bluetooth::A2dpServiceFuncs a2dpFuncs {};
        bluetooth::GetA2dpServiceFuncs(a2dpFuncs);
        // every callback stops at the "service not running" check in the fuzz process
        if (hfpFuncs.sendAtCmdFunc != nullptr) {
            hfpFuncs.sendAtCmdFunc(provider.ConsumeIntegral<int>());
        }
        if (hfpFuncs.hasHfpConnectedDevicesForCurrentMobilefunc != nullptr) {
            g_hwSink = g_hwSink + (hfpFuncs.hasHfpConnectedDevicesForCurrentMobilefunc() ? 1 : 0);
        }
        if (a2dpFuncs.isA2dpPlayingCb != nullptr) {
            g_hwSink = g_hwSink + (a2dpFuncs.isA2dpPlayingCb() ? 1 : 0);
        }
        if (a2dpFuncs.setA2dpPlayingCb != nullptr) {
            a2dpFuncs.setA2dpPlayingCb([](int) {});
        }
        if (a2dpFuncs.hasA2dpConnectedDevicesForCurrentMobilefunc != nullptr) {
            g_hwSink = g_hwSink + (a2dpFuncs.hasA2dpConnectedDevicesForCurrentMobilefunc() ? 1 : 0);
        }
    }

    // A well formed frame: [msgType][dataLength lo][dataLength hi][data...], args = 6 byte address + 2 bytes.
    // WEAR_STATUS / QUERY_BUSINESS / AUTO_CONN_SWITCH are never dispatched: the first two reach
    // BluetoothAudioManager code that writes real preference files, the third is the known preference write.
    void TestHiechoFrameDispatch(FuzzedDataProvider &provider)
    {
        static const uint8_t dispatchable[] = {
            HIECHO_DTS_CAP, HIECHO_DTS_REPORT, HIECHO_AUDIO_CAP_QUERY, HIECHO_DEVICE_DESCRIP,
            HIECHO_DEVICE_CONN, HIECHO_DEVICE_STATE, HIECHO_NOTIFY_OUTPUT_PATH,
        };
        constexpr uint8_t dispatchableCount = sizeof(dispatchable) / sizeof(dispatchable[0]);
        uint8_t index = provider.ConsumeIntegralInRange<uint8_t>(0, dispatchableCount);
        uint8_t msgType = (index < dispatchableCount) ? dispatchable[index] : provider.ConsumeIntegral<uint8_t>();
        if (msgType == HIECHO_WEAR_STATUS || msgType == HIECHO_QUERY_BUSINESS ||
            msgType == HIECHO_AUTO_CONN_SWITCH) {
            msgType = HIECHO_DEVICE_CTRL;
        }
        uint8_t echoType = provider.ConsumeBool() ? HIECHO_REQ : HIECHO_RSP;
        static const uint8_t lengths[] = { DEVICE_FOUND_LEN, AUDIO_CAP_QUERY_LEN, DEVICE_FOUND_DESCRIPTION_LEN, 5 };
        constexpr uint8_t lengthCount = sizeof(lengths) / sizeof(lengths[0]);
        uint8_t lengthIndex = provider.ConsumeIntegralInRange<uint8_t>(0, lengthCount);
        uint8_t dataLength = (lengthIndex < lengthCount) ? lengths[lengthIndex] :
            provider.ConsumeIntegralInRange<uint8_t>(0, 64);
        uint8_t payload[256] = {0};
        payload[0] = msgType;
        payload[1] = dataLength; // STREAM_TO_UINT16 reads little endian
        payload[2] = 0;
        for (uint8_t i = 0; i < dataLength; i++) {
            payload[HIECHO_FRAME_HEADER_LEN + i] = provider.ConsumeIntegral<uint8_t>();
        }
        if (msgType == HIECHO_DTS_REPORT && dataLength > DTS_HEADER_LEN && provider.ConsumeBool()) {
            // carry a vendor battery AT command so HwHiechoDtsReport reaches the battery manager branch
            std::string command = bluetooth::VendorInterface::GetVendorCommandType(
                bluetooth::VendorCommandType::VENDOR_BATTERY) + "=7,1,100,2,100,3,1,4,100,5,1,6,100,7,0";
            uint8_t usable = dataLength - DTS_HEADER_LEN;
            for (uint8_t i = 0; i < usable; i++) {
                payload[HIECHO_FRAME_HEADER_LEN + i] = (static_cast<size_t>(i) < command.size()) ?
                    static_cast<uint8_t>(command[i]) : static_cast<uint8_t>('\r');
            }
        }
        if (msgType == HIECHO_NOTIFY_OUTPUT_PATH && dataLength >= 4) {
            payload[HIECHO_FRAME_HEADER_LEN + 2] = provider.ConsumeBool() ? 2 : 1; // a2dpOperation
        }
        uint8_t args[HIECHO_ARGS_LEN] = {0};
        FillFrameArgs(msgType, args, provider);
        bluetooth::HwHiechoIndCallCb(echoType, payload, static_cast<uint16_t>(HIECHO_FRAME_HEADER_LEN + dataLength),
            args, HIECHO_ARGS_LEN);
    }

    void BluetoothHwInterfaceTest(const uint8_t* data, size_t size)
    {
        FuzzedDataProvider provider(data, size);
        int rawStatus = provider.ConsumeIntegralInRange<int>(0, 14);
        bt_status_t status = static_cast<bt_status_t>(rawStatus);
        std::string addr = "11:22:33:44:55:66";
        bluetooth::RawAddress rawAddr(addr);
        STACK::RawAddress address = bluetooth::ServiceUtil::AddrToStack(rawAddr);
        int btStackErrno = provider.ConsumeIntegralInRange<int>(0, 701);
        BtStackErrno state = static_cast<BtStackErrno>(btStackErrno);
        bluetooth::StackErrnoCallback(status, &address, state);
        bool isConnected = provider.ConsumeBool();
        uint8_t featureBit = provider.ConsumeIntegral<uint8_t>();
        HdapConfigCallback config {};
        bluetooth::HwHdapConnectCallback(&address, isConnected, featureBit, config);
        uint8_t a2dpState = provider.ConsumeIntegralInRange<uint8_t>(0, 3);
        uint8_t hfpState = provider.ConsumeIntegralInRange<uint8_t>(0, 3);
        uint8_t a2dpServiceType = provider.ConsumeIntegralInRange<uint8_t>(0, 3);
        bluetooth::HwProfileStateCallback(&address, a2dpState, hfpState, addr, a2dpServiceType);
        int reason = provider.ConsumeIntegral<int>();
        bluetooth::HwAclDisconnReasonCb(&address, reason);
        uint8_t sensorhubBuffer[256] = {0};
        for (size_t i = 0; i < 16; i++) { // HwGetSensorhubDevInfoCb hands the buffer to registered observers only
            sensorhubBuffer[i] = provider.ConsumeIntegral<uint8_t>();
        }
        int length = provider.ConsumeIntegralInRange<int>(0, static_cast<int>(sizeof(sensorhubBuffer)));
        bluetooth::HwGetSensorhubDevInfoCb(sensorhubBuffer, length);
        uint32_t sensorhubStatetate = provider.ConsumeIntegral<uint32_t>();
        bluetooth::HwSensorhubResetCb(sensorhubStatetate);
        uint8_t echoType = provider.ConsumeIntegralInRange<uint8_t>(1, 2);
        uint8_t payload[256] = {0};
        uint16_t len = provider.ConsumeIntegralInRange<uint16_t>(0, sizeof(payload) - 1);
        uint8_t args[256] = {0};
        uint16_t argsLen = provider.ConsumeIntegralInRange<uint16_t>(0, sizeof(args) - 1);
        bluetooth::HwHiechoIndCallCb(echoType, payload, len, args, argsLen);
        StackCallbackParam param {};
        bluetooth::HwBluetoothConnCb(param);
        int deviceType = provider.ConsumeIntegralInRange<int>(-1, 3);
        bluetooth::HwDeviceCallback(&address, deviceType);
        A2dpOffloadConfigCallback a2dpOffloadConfig {};
        bluetooth::HwA2dpOffloadCodecConfigCallback(&address, a2dpOffloadConfig);
        bluetooth::HwHiechoDeviceAclEncryptionChangedCb(address);
        int32_t errCode = provider.ConsumeIntegral<int32_t>();
        bluetooth::HwReportA2dpAbnormalStatusCb(address, errCode);

        bluetooth::ProcessA2dpProfileState(rawAddr, a2dpState);
        bluetooth::ProcessHfpProfileState(rawAddr, hfpState);
        bluetooth::CapsuleParam capsuleParam {};
        capsuleParam.device = rawAddr;
        capsuleParam.targetBtDevice = addr;
        capsuleParam.isAudioOutputToA2dp = provider.ConsumeBool();
        capsuleParam.isAudioOutputToSco = provider.ConsumeBool();
        capsuleParam.isMusicActive = provider.ConsumeBool();
        capsuleParam.isA2dpPlaying = provider.ConsumeBool();
        capsuleParam.isInActualcall = provider.ConsumeBool();
        capsuleParam.isAudioConnected = provider.ConsumeBool();
        capsuleParam.isA2dpActiveDeviceEqual = provider.ConsumeBool();
        capsuleParam.isHfpActiveDeviceEqual = provider.ConsumeBool();
        capsuleParam.isStreamEmptyAduio = provider.ConsumeBool();
        bluetooth::IsOtherA2dpDeviceInPlayingMusic(capsuleParam);
        bluetooth::IsOtherScoDeviceInCalling(capsuleParam);
        uint8_t profileState = provider.ConsumeIntegralInRange<uint8_t>(0, 3);
        bluetooth::ReportCapsuleInfo(rawAddr, profileState, addr);
        bluetooth::NotifyAudioManagerShowEnableCapsule(capsuleParam);
        bluetooth::NotifyAudioManagerShowDisableCapsule(capsuleParam);
        bluetooth::PrintCapsuleParam(capsuleParam);
        bluetooth::NotifyAudioManagerShowCapsule(rawAddr, a2dpState, hfpState, addr, capsuleParam.isStreamEmptyAduio);
        uint8_t cap = provider.ConsumeIntegral<uint8_t>();
        bluetooth::HwHiechoSendPerServiceCapReqData(cap, address);
        bluetooth::HwIsSupportMlinkDevice();
        bluetooth::HwHiechoSendHwAccountHashToTwsCb(address);
        bluetooth::HwHiechoDtsCap(echoType, args);

        // Every direct call below keeps payload.size() >= the declared length: the handlers index the
        // vector by the declared length without checking its size.
        std::vector<uint8_t> payloads = {0x01, 0x02, 0x03};
        bluetooth::HwHiechoAudioCapReq(payloads, len, args);
        std::vector<uint8_t> audioCapPayload(AUDIO_CAP_QUERY_LEN);
        for (uint8_t i = 0; i < AUDIO_CAP_QUERY_LEN; i++) {
            audioCapPayload[i] = provider.ConsumeIntegral<uint8_t>();
        }
        std::vector<uint8_t> fixedArgs(HIECHO_FIXED_ADDR, HIECHO_FIXED_ADDR + HIECHO_ADDR_LEN);
        bluetooth::HwHiechoAudioCapReq(audioCapPayload, AUDIO_CAP_QUERY_LEN, fixedArgs.data());
        // both sides unknown: WearStateHiechoProcess returns before touching the audio manager preferences
        std::vector<uint8_t> wearPayload = { WEAR_STATUS_INVALID, WEAR_STATUS_INVALID,
            provider.ConsumeIntegral<uint8_t>() };
        bluetooth::HwHiechoWearState(rawAddr, wearPayload, WEAR_STATUS_LEN, args);
        // type != 0x02: OnGetConnReasonEchoRsp only logs, it never writes the virtual auto-connect preference
        std::vector<uint8_t> queryPayload = { static_cast<uint8_t>(provider.ConsumeBool() ? 0x01 : 0x03),
            provider.ConsumeIntegral<uint8_t>() };
        bluetooth::HwHiechoQueryConn(echoType, queryPayload, QUERY_BUSINESS_LEN, args);
        // length != 1 keeps HwHiechoAutoConnSwitch on its early-return lines (length == 1 writes a preference)
        uint16_t autoConnLen = (len == 1) ? 0 : len;
        bluetooth::HwHiechoAutoConnSwitch(echoType, payloads, autoConnLen, args);
        std::vector<uint8_t> descriptionPayload(DEVICE_FOUND_DESCRIPTION_LEN);
        for (uint8_t i = 0; i < DEVICE_FOUND_DESCRIPTION_LEN; i++) {
            descriptionPayload[i] = provider.ConsumeIntegral<uint8_t>();
        }
        bluetooth::HwHiechoParseDescriptionRsp(echoType, descriptionPayload, DEVICE_FOUND_DESCRIPTION_LEN, args);
        std::vector<uint8_t> foundPayload = { provider.ConsumeIntegral<uint8_t>(),
            provider.ConsumeIntegral<uint8_t>() };
        bluetooth::HwHiechoDeviceFoundConn(echoType, foundPayload, DEVICE_FOUND_LEN, args);
        bluetooth::HwHiechoDeviceFoundState(echoType, foundPayload, DEVICE_FOUND_LEN, args);
        // HwHiechoOutput has no header declaration; it is reached through TestHiechoFrameDispatch (0x22).
        bluetooth::HwHiechoIndCallBack(echoType, payload, len, args, argsLen);
        bluetooth::HwHiechoDtsReport(echoType, payload, len, args, argsLen);
        if (argsLen >= HIECHO_ADDR_LEN && len > DTS_HEADER_LEN) {
            bluetooth::HwHiechoDtsReport(echoType, payload, len, args, HIECHO_ARGS_LEN);
        }
        TestHiechoFrameDispatch(provider);
        TestHiechoHookCallbacks(provider);
    }

    bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
    {
        HILOGI("start");
        bluetooth::BluetoothHwInterface* bluetoothHwInterface = bluetooth::BluetoothHwInterface::GetInstance();
        FuzzedDataProvider provider(data, size);
        const bthwif_interface_t *bthwif = bluetoothHwInterface->GetBtHwInterface();
        bluetoothHwInterface->InitBtHwInterface(bthwif);
        bluetoothHwInterface->SetBtHwInterface(bthwif);

        std::string addr = "11:22:33:44:55:66";
        bluetooth::RawAddress rawAddr(addr);
        bluetoothHwInterface->CleanHfpScoOccupied(rawAddr);

        uint16_t feature = provider.ConsumeIntegral<uint16_t>();
        bluetoothHwInterface->InteropMatch(feature, rawAddr);

        int uid = provider.ConsumeBool() ? 1024 : provider.ConsumeIntegral<int>();
        uint8_t transport = provider.ConsumeIntegralInRange<uint8_t>(0, 3);
        STACK::RawAddress address = bluetooth::ServiceUtil::AddrToStack(rawAddr);
        std::string pkgName = KEEP_BLE_SCAN_CALLERS[provider.ConsumeIntegralInRange<uint8_t>(0,
            sizeof(KEEP_BLE_SCAN_CALLERS) / sizeof(KEEP_BLE_SCAN_CALLERS[0]) - 1)];
        bluetoothHwInterface->KeepBleScanInConn(pkgName, uid, transport, address);

        uint8_t a2dpState = provider.ConsumeIntegralInRange<uint8_t>(0, 3);
        uint8_t hfpState = provider.ConsumeIntegralInRange<uint8_t>(0, 3);
        bluetoothHwInterface->ReportProfileStatus(rawAddr, a2dpState, hfpState);

        bluetooth::BluetoothHwInterface::SensorhubObserver observer;
        bluetoothHwInterface->AddSensorhubObserver(observer);
        std::shared_ptr<bluetooth::BluetoothHwInterface::SocketConnectionObserver> socketObserver;
        bluetoothHwInterface->AddSocketObserver(socketObserver);
        uint8_t outHashArray[32];
        uint32_t arrayLen = HW_ACCOUNT_HASH_LEN;
        bluetoothHwInterface->GetSha256EncryptHwHashAccount(outHashArray, arrayLen);
        uint8_t remoteAddr[6] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06};
        // controlType 5 and 6 fall into the default arm of the switch in HwHiechoDeviceCtrl
        uint32_t controlType = provider.ConsumeIntegralInRange<uint32_t>(0, 6);
        uint32_t controlTypeVal = provider.ConsumeIntegralInRange<uint32_t>(0, 4);
        uint32_t controlObject = provider.ConsumeIntegral<uint32_t>();
        bluetoothHwInterface->HwHiechoDeviceCtrl(remoteAddr, controlType, controlTypeVal, controlObject);
        char irk = provider.ConsumeIntegral<char>();
        char hbk = provider.ConsumeIntegral<char>();
        uint8_t version = provider.ConsumeIntegral<uint8_t>();
        char advFeature = provider.ConsumeIntegral<char>();
        bluetoothHwInterface->HwSetAdvKey(rawAddr, irk, hbk, version, advFeature);
        bluetoothHwInterface->HwRemoveAdvKey(rawAddr);
        std::vector<uint8_t> irkData;
        bluetoothHwInterface->HwGetAdvIrk(rawAddr, irkData);
        bluetoothHwInterface->CheckDeviceBonded(rawAddr);
        bluetoothHwInterface->RemoveSocketObserver(socketObserver);
        bluetoothHwInterface->RemoveSensorhubObserver(observer);
        bluetoothHwInterface->ClearSocketInValidObserver();
        return true;
    }
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if ((data == nullptr) || (size == 0)) {
        return false;
    }
    /* Run your code on data */
    PermissionManager::SetAllGranted();
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    OHOS::BluetoothHwInterfaceTest(data, size);
    return 0;
}
