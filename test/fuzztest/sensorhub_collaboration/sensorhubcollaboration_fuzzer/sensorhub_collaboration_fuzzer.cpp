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

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#undef private
#define private public

#include "fuzzer/FuzzedDataProvider.h"
#include "sensorhub_collaboration_fuzzer.h"
#include "permission_manager.h"
#include "sensorhub_collaboration_service.h"
#include "bluetooth_hw_interface.h"
#include "ble_scanner_state_machine.h"
#include "bluetooth_log.h"
#include "securec.h"

using namespace std;
using namespace OHOS::bluetooth;
namespace OHOS {

    // Constants for fuzzer testing
    static constexpr int MIN_SCREEN_STATE = 0;
    static constexpr int MAX_SCREEN_STATE = 2;
    static constexpr int MIN_SCAN_TYPE = 0;
    static constexpr int MAX_SCAN_TYPE = 2;

    static struct SensorhubCollaborationTestResult {
        bool setBufferSizeAndCount;
        char sendToSensorhubType;
        std::vector<char> sendToSensorhubParam;

        int scanMsgWhat;
        int scanMsgArg1;
        Bluetooth::BleScannerStateMachine::ScannerAppInfo sensorScanner;
    } g_shCollTestResult;

    static void SendParamsToSensorhubMock(const char *params, char type, int length)
    {
        HILOGI("save sensorhub msg, type: %{public}d, len: %{public}d", type, length);
        g_shCollTestResult.sendToSensorhubType = type;
        g_shCollTestResult.sendToSensorhubParam = std::vector<char>(params, params + length);
    }

    static void HwConnAttrSetMock(uint8_t transport, const STACK::RawAddress &addr, const HwConnAttr *attr)
    {
        HILOGI("set attr, transport: %{public}hhu, type: %{public}hhu", transport, attr->type);
    }

    static const bthwif_interface_t g_shCollHwifTestInterface = {
        .sendParamsToSensorhub = SendParamsToSensorhubMock,
        .hwConnAttrSet = HwConnAttrSetMock,
    };

    // Helper class to access private impl
    class SensorhubCollaborationServiceAccessor {
    public:
        static auto GetImpl(SensorhubCollaborationService* service)
        {
            return service->pimpl.get();
        }
    };

    class TestShCollaborationObserver : public ISensorhubCollaborationObserver {
    public:
        void OnSensorhubStateChanged(SensorhubState state) override {}
        void OnSensorhubScanCollaborationMsgRecved(const SensorhubScannerInfo &info) override {}
        void OnSensorhubConnCollaborationCompleted() override {}
    };

    // Register on construction, deregister on destruction: the observer never outlives its registration
    class SensorhubObserverGuard {
    public:
        SensorhubObserverGuard(SensorhubCollaborationService &svc, ISensorhubCollaborationObserver &observer)
            : svc_(svc), observer_(observer)
        {
            (void)svc_.RegisterShCollaborationObserver(observer_);
        }

        ~SensorhubObserverGuard()
        {
            (void)svc_.DeregisterShCollaborationObserver(observer_);
        }

    private:
        SensorhubCollaborationService &svc_;
        ISensorhubCollaborationObserver &observer_;
    };

    // Scan collaboration results are taken from this fixed table (the parameter pairs of ConvertBleScanMode
    // plus one pair outside that table), so that the statistics kept by the service stay bounded.
    constexpr uint16_t LP_SCAN_OUT_OF_TABLE_INTERVAL = 0x1234;
    constexpr uint16_t LP_SCAN_OUT_OF_TABLE_WINDOW = 0x0567;
    constexpr uint8_t LP_MSG_SELECTOR_MAX = 3;
    constexpr uint8_t LP_CAPABILITY_LEN_MAX = 4;
    constexpr uint8_t LP_SCAN_LEN_SELECTOR_MAX = 4;
    constexpr uint8_t LP_UNKNOWN_PAYLOAD_MAX = 2;
    constexpr uint8_t CAPABILITY_SCAN = 0x01;
    constexpr uint8_t CAPABILITY_GATT = 0x03;
    constexpr uint8_t BYTE_SHIFT = 8;

    static constexpr std::pair<uint16_t, uint16_t> LP_SCAN_PAIRS[] = {
        {0, 0},
        {BLE_SCAN_MODE_LOW_POWER_INTERVAL_MS, BLE_SCAN_MODE_LOW_POWER_WINDOW_MS},
        {BLE_SCAN_MODE_BALANCED_INTERVAL_MS, BLE_SCAN_MODE_BALANCED_WINDOW_MS},
        {BLE_SCAN_MODE_LOW_LATENCY_INTERVAL_MS, BLE_SCAN_MODE_LOW_LATENCY_WINDOW_MS},
        {BLE_SCAN_MODE_OP_P2_60_3000_INTERVAL_MS, BLE_SCAN_MODE_OP_P2_60_3000_WINDOW_MS},
        {BLE_SCAN_MODE_OP_P10_60_600_INTERVAL_MS, BLE_SCAN_MODE_OP_P10_60_600_WINDOW_MS},
        {BLE_SCAN_MODE_OP_P25_60_240_INTERVAL_MS, BLE_SCAN_MODE_OP_P25_60_240_WINDOW_MS},
        {BLE_SCAN_MODE_OP_P100_1000_1000_INTERVAL_MS, BLE_SCAN_MODE_OP_P100_1000_1000_WINDOW_MS},
        {BLE_SCAN_MODE_OP_P50_100_200_INTERVAL_MS, BLE_SCAN_MODE_OP_P50_100_200_WINDOW_MS},
        {BLE_SCAN_MODE_OP_P10_30_300_INTERVAL_MS, BLE_SCAN_MODE_OP_P10_30_300_WINDOW_MS},
        {BLE_SCAN_MODE_OP_P2_30_1500_INTERVAL_MS, BLE_SCAN_MODE_OP_P2_30_1500_WINDOW_MS},
        {BLE_SCAN_MODE_OP_P75_30_40_INTERVAL_MS, BLE_SCAN_MODE_OP_P75_30_40_WINDOW_MS},
        {BLE_SCAN_MODE_OP_P50_30_60_INTERVAL_MS, BLE_SCAN_MODE_OP_P50_30_60_WINDOW_MS},
        {BLE_SCAN_MODE_OP_P10_25_250_INTERVAL_MS, BLE_SCAN_MODE_OP_P10_25_250_WINDOW_MS},
        {LP_SCAN_OUT_OF_TABLE_INTERVAL, LP_SCAN_OUT_OF_TABLE_WINDOW},
    };
    static constexpr uint8_t LP_SCAN_PAIR_COUNT =
        static_cast<uint8_t>(sizeof(LP_SCAN_PAIRS) / sizeof(LP_SCAN_PAIRS[0]));

    // capability is 4 bytes; shorter payloads exercise the "invalid capability msg length" branch
    static void AppendCapabilityPayload(std::vector<uint8_t> &notify, FuzzedDataProvider &provider)
    {
        uint8_t payloadLen = provider.ConsumeIntegralInRange<uint8_t>(0, LP_CAPABILITY_LEN_MAX);
        for (uint8_t i = 0; i < payloadLen; i++) {
            notify.push_back(provider.ConsumeIntegral<uint8_t>());
        }
    }

    // scanInterval(2 bytes) + scanWindow(2 bytes); shorter payloads exercise the invalid length branch
    static void AppendScanPayload(std::vector<uint8_t> &notify, FuzzedDataProvider &provider)
    {
        uint8_t lenSelector = provider.ConsumeIntegralInRange<uint8_t>(0, LP_SCAN_LEN_SELECTOR_MAX);
        uint8_t pairIndex = provider.ConsumeIntegralInRange<uint8_t>(0, LP_SCAN_PAIR_COUNT - 1);
        if (lenSelector == LP_SCAN_LEN_SELECTOR_MAX) {
            const std::pair<uint16_t, uint16_t> &pair = LP_SCAN_PAIRS[pairIndex];
            notify.push_back(static_cast<uint8_t>(pair.first));
            notify.push_back(static_cast<uint8_t>(pair.first >> BYTE_SHIFT));
            notify.push_back(static_cast<uint8_t>(pair.second));
            notify.push_back(static_cast<uint8_t>(pair.second >> BYTE_SHIFT));
            return;
        }
        for (uint8_t i = 0; i < lenSelector; i++) {
            notify.push_back(0);
        }
    }

    static void AppendUnknownPayload(std::vector<uint8_t> &notify, FuzzedDataProvider &provider)
    {
        uint8_t payloadLen = provider.ConsumeIntegralInRange<uint8_t>(0, LP_UNKNOWN_PAYLOAD_MAX);
        for (uint8_t i = 0; i < payloadLen; i++) {
            notify.push_back(provider.ConsumeIntegral<uint8_t>());
        }
    }

    // Build one lpdevice -> AP notification: msgType followed by a payload whose shape depends on the type
    static std::vector<uint8_t> BuildLpNotify(FuzzedDataProvider &provider)
    {
        // 0/1/2 map to the three known message types, 3 keeps whatever byte the input provides
        uint8_t selector = provider.ConsumeIntegralInRange<uint8_t>(0, LP_MSG_SELECTOR_MAX);
        uint8_t msgType = (selector == LP_MSG_SELECTOR_MAX) ? provider.ConsumeIntegral<uint8_t>() :
            static_cast<uint8_t>(selector + 1);
        std::vector<uint8_t> notify;
        notify.push_back(msgType);
        switch (msgType) {
            case BLE_LPDEVICE_MSG_CAPABILITY:
                AppendCapabilityPayload(notify, provider);
                break;
            case BLE_LPDEVICE_MSG_SCAN_COLLABORATION_NOTIFY_STATUS:
                AppendScanPayload(notify, provider);
                break;
            case BLE_LPDEVICE_MSG_GATT_CONN_COLLABORATION_NOTIFY_STATUS:
                break;
            default:
                AppendUnknownPayload(notify, provider);
                break;
        }
        return notify;
    }

    // AP -> sensorhub direction: scan collaboration and connection bookkeeping.
    static void DriveApToSensorhub(SensorhubCollaborationService &service, uint8_t type, ScreenState state,
        int32_t scannerId, bool enable, uint8_t scanType, uint16_t scanMode, uint16_t scanInterval,
        uint16_t scanWindow, const std::string &connName)
    {
        service.IsScanCollborationEnabled();
        std::vector<SensorhubScannerInfo> emptyAppInfos;
        service.SendScanCollaborationMsg(type, emptyAppInfos);
        service.RegisterScreenStateCallback();
        service.OnScreenStateChanged(state);
        service.SetScanReportChannelToLpDevice(scannerId, enable);
        service.QueryCapability();
        SensorhubScannerInfo scannerInfo(scannerId, scanMode, scanInterval, scanWindow);
        std::vector<SensorhubScannerInfo> appInfosWithScanner = {scannerInfo};
        service.SendScanCollaborationMsg(scanType, appInfosWithScanner);
        SensorhubScannerInfo scannerInfo2(scanInterval, scanWindow);
        std::vector<SensorhubScannerInfo> appInfos2 = {scannerInfo2};
        service.SendScanCollaborationMsg(scanType, appInfos2);
        // before the capability is known both calls return at the capability gate;
        // once it is latched they run through the whole connection collaboration bookkeeping
        service.AllConnectionComplete(connName);
        (void)service.StartConnCollaboration(connName);
    }

    // sensorhub -> AP direction plus the paths that need the latched capability.
    static void DriveSensorhubToAp(SensorhubCollaborationService &service, ScreenState state, int32_t scannerId,
        const std::vector<uint8_t> &notifyA, const std::vector<uint8_t> &notifyB, uint32_t resetState,
        const std::string &connName)
    {
        static const std::vector<uint8_t> capabilityScanAndGatt = {
            CAPABILITY_SCAN, CAPABILITY_GATT, 0, 0, 0};
        HwSensorhubCollaborationCb(capabilityScanAndGatt);
        HwSensorhubCollaborationCb(notifyA);
        HwSensorhubCollaborationCb(notifyB);
        std::vector<uint8_t> emptyNotify;
        HwSensorhubCollaborationCb(emptyNotify);

        (void)service.StartConnCollaboration(connName);
        HwSensorhubResetCb(resetState);
        std::vector<uint8_t> gattConnStatus = {CAPABILITY_GATT};
        HwSensorhubCollaborationCb(gattConnStatus);
        service.AllConnectionComplete(connName);

        // screen state and scan collaboration enablement with the capability in place
        ScreenState otherState = (state == ScreenState::SCREEN_ON) ? ScreenState::SCREEN_OFF :
            ScreenState::SCREEN_ON;
        service.OnScreenStateChanged(otherState);
        service.SetScanReportChannelToLpDevice(scannerId, true);
        service.OnScreenStateChanged(ScreenState::SCREEN_OFF);
        service.IsScanCollborationEnabled();
        service.OnScreenStateChanged(ScreenState::SCREEN_ON);
    }

    bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
    {
        HILOGI("start");
        FuzzedDataProvider provider(data, size);
        BluetoothHwInterface::GetInstance()->SetBtHwInterface(&g_shCollHwifTestInterface);
        SensorhubCollaborationService *service = SensorhubCollaborationService::GetInstance();
        std::string connName = "testName";

        // consume the whole input first so that the call order below never changes what the bytes mean
        uint8_t type = provider.ConsumeIntegral<uint8_t>();
        ScreenState state = static_cast<ScreenState>(provider.ConsumeIntegralInRange<int>(MIN_SCREEN_STATE,
            MAX_SCREEN_STATE));
        int32_t scannerId = provider.ConsumeIntegral<int32_t>();
        bool enable = provider.ConsumeBool();
        uint8_t scanType = provider.ConsumeIntegralInRange<uint8_t>(MIN_SCAN_TYPE, MAX_SCAN_TYPE);
        uint16_t scanMode = provider.ConsumeIntegral<uint16_t>();
        uint16_t scanInterval = provider.ConsumeIntegral<uint16_t>();
        uint16_t scanWindow = provider.ConsumeIntegral<uint16_t>();
        std::vector<uint8_t> notifyA = BuildLpNotify(provider);
        std::vector<uint8_t> notifyB = BuildLpNotify(provider);
        uint32_t resetState = provider.ConsumeIntegral<uint32_t>();

        service->Init();
        TestShCollaborationObserver observer;
        SensorhubObserverGuard observerGuard(*service, observer);

        DriveApToSensorhub(*service, type, state, scannerId, enable, scanType, scanMode, scanInterval, scanWindow,
            connName);
        DriveSensorhubToAp(*service, state, scannerId, notifyA, notifyB, resetState, connName);
        return true;
    }
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (data == nullptr) {
        return 0;
    }
    /* Run your code on data */
    OHOS::Bluetooth::PermissionManager::SetAllGranted();
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}
