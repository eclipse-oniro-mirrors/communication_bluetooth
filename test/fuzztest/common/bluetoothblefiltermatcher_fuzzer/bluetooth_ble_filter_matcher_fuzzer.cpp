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

#include "bluetooth_ble_filter_matcher_fuzzer.h"
#include "permission_manager.h"
#include "bluetooth_ble_filter_matcher.h"
#include "bluetooth_utils_server.h"
#include "bluetooth_log.h"
#include "securec.h"
#include "uuid.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "../../bt_utils/fuzztest_utils.h"

#include <cstdint>
#include <string>
#include <vector>

using namespace std;
using namespace OHOS::Bluetooth;
namespace OHOS {
    namespace {
    // PR-4 CAV-005: a scan result and scan filters whose fields are filled from the fuzz input, so the
    // seven-step match chain sees both "pass" and "fail" on every step. Everything here is plain data.
    volatile int32_t g_filterSink = 0;

    bluetooth::Uuid PickUuid(FuzzedDataProvider &provider)
    {
        switch (provider.ConsumeIntegralInRange<uint8_t>(0, 3)) {
            case 0:
                return bluetooth::Uuid::ConvertFrom16Bits(provider.ConsumeIntegral<uint16_t>());
            case 1:
                return bluetooth::Uuid::ConvertFrom32Bits(provider.ConsumeIntegral<uint32_t>());
            case 2: {
                bluetooth::Uuid::UUID128Bit bytes {};
                for (size_t i = 0; i < bytes.size(); i++) {
                    bytes[i] = provider.ConsumeIntegral<uint8_t>();
                }
                return bluetooth::Uuid::ConvertFrom128Bits(bytes);
            }
            default:
                return bluetooth::Uuid::Random();
        }
    }

    // the bytes ParseServiceDataUUidToString puts in front of the payload: 2/4/16 depending on the uuid type
    std::string UuidPrefix(const bluetooth::Uuid &uuid)
    {
        uint8_t bytes[bluetooth::Uuid::UUID128_BYTES_TYPE] = {0};
        int type = uuid.GetUuidType();
        size_t width = (type == bluetooth::Uuid::UUID16_BYTES_TYPE) ? bluetooth::Uuid::UUID16_BYTES_TYPE :
            ((type == bluetooth::Uuid::UUID32_BYTES_TYPE) ? bluetooth::Uuid::UUID32_BYTES_TYPE :
            bluetooth::Uuid::UUID128_BYTES_TYPE);
        if (!uuid.ConvertToBytesLE(bytes, sizeof(bytes))) {
            return "";
        }
        return std::string(reinterpret_cast<const char *>(bytes), width);
    }

    std::string PickBytes(FuzzedDataProvider &provider, uint8_t maxLength)
    {
        uint8_t length = provider.ConsumeIntegralInRange<uint8_t>(0, maxLength);
        std::string bytes;
        for (uint8_t i = 0; i < length; i++) {
            bytes.push_back(static_cast<char>(provider.ConsumeIntegral<uint8_t>()));
        }
        return bytes;
    }

    // "" / the same text / a fixed text / random text
    std::string PickText(FuzzedDataProvider &provider, const std::string &same)
    {
        switch (provider.ConsumeIntegralInRange<uint8_t>(0, 3)) {
            case 0:
                return "";
            case 1:
                return same;
            case 2:
                return "testName";
            default:
                return PickBytes(provider, 16);
        }
    }

    // empty / identical / one byte prefix of the result / random
    std::vector<uint8_t> PickData(FuzzedDataProvider &provider, const std::string &resultData)
    {
        switch (provider.ConsumeIntegralInRange<uint8_t>(0, 3)) {
            case 0:
                return std::vector<uint8_t>();
            case 1:
                return std::vector<uint8_t>(resultData.begin(), resultData.end());
            case 2:
                return resultData.empty() ? std::vector<uint8_t>() :
                    std::vector<uint8_t>(resultData.begin(), resultData.begin() + 1);
            default: {
                std::string bytes = PickBytes(provider, 8);
                return std::vector<uint8_t>(bytes.begin(), bytes.end());
            }
        }
    }

    // none / all ones / random of the same size / random of another size (falls back to a plain compare)
    std::vector<uint8_t> PickMask(FuzzedDataProvider &provider, size_t length)
    {
        uint8_t choice = provider.ConsumeIntegralInRange<uint8_t>(0, 3);
        if (choice == 0) {
            return std::vector<uint8_t>();
        }
        std::vector<uint8_t> mask((choice == 3) ? length + 1 : length, choice == 1 ? 0xFF : 0);
        if (choice != 1) {
            for (size_t i = 0; i < mask.size(); i++) {
                mask[i] = provider.ConsumeIntegral<uint8_t>();
            }
        }
        return mask;
    }

    void FillFilter(FuzzedDataProvider &provider, bluetooth::BleScanFilterImpl &filter, const std::string &resultAddr,
        const std::string &resultName, const bluetooth::Uuid &resultUuid, uint16_t manufacturerId,
        const std::string &manufacturerData, const std::string &serviceData)
    {
        filter.SetDeviceId(PickText(provider, resultAddr));
        filter.SetName(PickText(provider, resultName));
        uint8_t uuidChoice = provider.ConsumeIntegralInRange<uint8_t>(0, 3);
        if (uuidChoice != 0) {
            filter.SetServiceUuid(uuidChoice == 1 ? resultUuid : PickUuid(provider));
            uint8_t maskChoice = provider.ConsumeIntegralInRange<uint8_t>(0, 2);
            if (maskChoice == 0) {
                filter.SetServiceUuidMask(bluetooth::Uuid::ConvertFrom16Bits(0xFFFF));
            } else if (maskChoice == 1) {
                filter.SetServiceUuidMask(PickUuid(provider));
            }
        }
        filter.SetServiceData(PickData(provider, serviceData));
        filter.SetServiceDataMask(PickMask(provider, filter.GetServiceData().size()));
        filter.SetManufacturerId(provider.ConsumeBool() ? manufacturerId : static_cast<uint16_t>(manufacturerId + 1));
        filter.SetManufactureData(PickData(provider, manufacturerData));
        filter.SetManufactureDataMask(PickMask(provider, filter.GetManufactureData().size()));
        if (provider.ConsumeBool()) {
            static const int32_t thresholds[] = { -128, -50, 0, 50, 127 };
            constexpr uint8_t count = sizeof(thresholds) / sizeof(thresholds[0]);
            filter.SetRssiThreshold(thresholds[provider.ConsumeIntegralInRange<uint8_t>(0, count - 1)]);
        }
        filter.SetLpDeviceFlag(provider.ConsumeBool());
        filter.SetAdvIndReportFlag(provider.ConsumeBool());
    }

    void TestFilterCombinations(FuzzedDataProvider &provider)
    {
        static const int8_t rssis[] = { -128, -60, 0, 60, 127 };
        static const uint16_t eventTypes[] = { 0x00, 0x02, 0x08, 0x0A, 0x10, 0x12, 0x13 };
        constexpr uint8_t rssiCount = sizeof(rssis) / sizeof(rssis[0]);
        constexpr uint8_t eventCount = sizeof(eventTypes) / sizeof(eventTypes[0]);

        BluetoothBleScanResult result;
        std::string resultAddr;
        uint8_t addrChoice = provider.ConsumeIntegralInRange<uint8_t>(0, 2);
        if (addrChoice != 0) {
            resultAddr = (addrChoice == 1) ? Bluetooth::BuildAddressString(provider) : "11:22:33:44:55:66";
            result.SetPeripheralDevice(bluetooth::RawAddress(resultAddr));
        }
        std::string resultName = (provider.ConsumeBool() && provider.ConsumeBool()) ? "" : PickBytes(provider, 16);
        if (!resultName.empty()) {
            result.SetName(resultName);
        }
        result.SetRssi(rssis[provider.ConsumeIntegralInRange<uint8_t>(0, rssiCount - 1)]);
        result.SetEventType(eventTypes[provider.ConsumeIntegralInRange<uint8_t>(0, eventCount - 1)]);
        bluetooth::Uuid resultUuid = PickUuid(provider);
        result.AddServiceUuid(resultUuid);
        uint16_t manufacturerId = provider.ConsumeIntegral<uint16_t>();
        std::string manufacturerData = PickBytes(provider, 8);
        result.AddManufacturerData(manufacturerId, manufacturerData);
        std::string payload = PickBytes(provider, 6);
        result.AddServiceData(resultUuid, payload);
        std::string serviceData = UuidPrefix(resultUuid) + payload;

        std::vector<bluetooth::BleScanFilterImpl> filters;
        int filterCount = provider.ConsumeIntegralInRange<int>(0, 3);
        for (int i = 0; i < filterCount; i++) {
            bluetooth::BleScanFilterImpl filter;
            FillFilter(provider, filter, resultAddr, resultName, resultUuid, manufacturerId, manufacturerData,
                serviceData);
            filters.push_back(filter);
        }
        bluetooth::BleScanFilterImpl matchedFilter;
        g_filterSink = g_filterSink + (static_cast<int>(BluetoothBleFilterMatcher::MatchesScanFilters(filters, result, matchedFilter)));
        g_filterSink = g_filterSink + (static_cast<int>(matchedFilter.GetServiceData().size()));
        for (size_t i = 0; i < filters.size(); i++) {
            const bluetooth::BleScanFilterImpl &filter = filters[i];
            g_filterSink = g_filterSink + (static_cast<int>(BluetoothBleFilterMatcher::MatchesScanFilter(filter, result)));
            g_filterSink = g_filterSink + (static_cast<int>(BluetoothBleFilterMatcher::MatchesAddress(filter, result)));
            g_filterSink = g_filterSink + (static_cast<int>(BluetoothBleFilterMatcher::MatchesName(filter, result)));
            g_filterSink = g_filterSink + (static_cast<int>(BluetoothBleFilterMatcher::MatchesServiceUuids(filter, result)));
            g_filterSink = g_filterSink + (static_cast<int>(BluetoothBleFilterMatcher::MatchesManufacturerDatas(filter, result)));
            g_filterSink = g_filterSink + (static_cast<int>(BluetoothBleFilterMatcher::MatchesServiceDatas(filter, result)));
            g_filterSink = g_filterSink + (static_cast<int>(BluetoothBleFilterMatcher::MatchesRssiThreshold(filter, result)));
            g_filterSink = g_filterSink + (static_cast<int>(BluetoothBleFilterMatcher::MatchesLpDeviceFilter(filter)));
            g_filterSink = g_filterSink + (static_cast<int>(BluetoothBleFilterMatcher::MatchesAdvIndReportFlag(
                result.GetEventType(), filter.GetAdvIndReportFlag())));
        }
        // the data matcher on its own, with and without a mask
        std::vector<uint8_t> filterData = PickData(provider, serviceData);
        std::string dataText = PickBytes(provider, 8);
        g_filterSink = g_filterSink + (BluetoothBleFilterMatcher::MatchesData(filterData, dataText, PickMask(provider, filterData.size())) ? 1 : 0);
        g_filterSink = g_filterSink + (BluetoothBleFilterMatcher::MatchesData(filterData, "", std::vector<uint8_t>()) ? 1 : 0);
        // uuid masks and service data uuid prefixes for every uuid width
        bluetooth::Uuid uuidA = PickUuid(provider);
        bluetooth::Uuid uuidB = PickUuid(provider);
        g_filterSink = g_filterSink + (BluetoothBleFilterMatcher::MatchesUuidWithMask(uuidA, uuidB, PickUuid(provider)) ? 1 : 0);
        g_filterSink = g_filterSink + (BluetoothBleFilterMatcher::MatchesUuidWithMask(uuidA, uuidA, uuidA) ? 1 : 0);
        bluetooth::Uuid uuid16 = bluetooth::Uuid::ConvertFrom16Bits(provider.ConsumeIntegral<uint16_t>());
        bluetooth::Uuid uuid32 = bluetooth::Uuid::ConvertFrom32Bits(provider.ConsumeIntegral<uint32_t>());
        bluetooth::Uuid uuid128 = PickUuid(provider);
        std::string data = PickBytes(provider, 4);
        g_filterSink = g_filterSink + (static_cast<int32_t>(BluetoothBleFilterMatcher::ParseServiceDataUUidToString(uuid16, data).size()));
        g_filterSink = g_filterSink + (static_cast<int32_t>(BluetoothBleFilterMatcher::ParseServiceDataUUidToString(uuid32, data).size()));
        g_filterSink = g_filterSink + (static_cast<int32_t>(BluetoothBleFilterMatcher::ParseServiceDataUUidToString(uuid128, data).size()));
        uint16_t eventType = provider.ConsumeIntegral<uint16_t>();
        g_filterSink = g_filterSink + (static_cast<int>(BluetoothBleFilterMatcher::MatchesAdvIndReportFlag(eventType, provider.ConsumeBool())));
    }
    }
    bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
    {
        HILOGI("start");
        FuzzedDataProvider provider(data, size);
        TestFilterCombinations(provider);
        std::string str = "testStr";
        int mode = provider.ConsumeIntegral<int>();
        GetScanModeName(mode);
        BluetoothBleScanResult result;
        std::vector<bluetooth::BleScanFilterImpl> bleScanFilters {};
        bluetooth::BleScanFilterImpl filter;
        std::string deviceId = "0123456";
        filter.SetDeviceId(deviceId);
        std::string name = "testName";
        filter.SetName(name);
        std::vector<uint8_t> manufactureData;
        int manufactureDataSize = provider.ConsumeIntegralInRange<int>(1, 40);
        for (int i = 0; i < manufactureDataSize; i++) {
            manufactureData.push_back(provider.ConsumeIntegral<uint8_t>());
        }
        filter.SetManufactureData(manufactureData);
        bluetooth::Uuid uuid;
        filter.SetServiceUuid(uuid);
        bluetooth::BleScanFilterImpl matchedFilter;
        BluetoothBleFilterMatcher::MatchesScanFilters(bleScanFilters, result, matchedFilter);
        BluetoothBleFilterMatcher::MatchesScanFilter(filter, result);
        BluetoothBleFilterMatcher::MatchesAddress(filter, result);
        BluetoothBleFilterMatcher::MatchesName(filter, result);
        BluetoothBleFilterMatcher::MatchesServiceUuids(filter, result);
        BluetoothBleFilterMatcher::MatchesManufacturerDatas(filter, result);
        BluetoothBleFilterMatcher::MatchesServiceDatas(filter, result);
        BluetoothBleFilterMatcher::MatchesUuidWithMask(uuid, uuid, uuid);
        BluetoothBleFilterMatcher::ParseServiceDataUUidToString(uuid, str);

        std::vector<uint8_t> attrs;
        int attrsSize = provider.ConsumeIntegralInRange<int>(1, 40);
        for (int i = 0; i < attrsSize; i++) {
            attrs.push_back(provider.ConsumeIntegral<uint8_t>());
        }
        BluetoothBleFilterMatcher::MatchesData(attrs, str, attrs);

        uint16_t eventType = provider.ConsumeIntegral<uint16_t>();
        BluetoothBleFilterMatcher::MatchesAdvIndReportFlag(eventType, provider.ConsumeBool());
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
    PermissionManager::SetAllGranted();
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}