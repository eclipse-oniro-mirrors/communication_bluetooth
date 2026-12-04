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

#include "adapter_device_config_fuzzer.h"
#include "permission_manager.h"
#include "adapter_device_config.h"
#include "adapter_properties.h"
#include "bluetooth_log.h"
#include "securec.h"
#include "../../bt_utils/fuzztest_utils.h"

#include <cstdint>
#include <string>
#include <vector>

using namespace std;
using namespace OHOS::Bluetooth;
const int FUZZ_DATA_LEN = 6;
const int FUZZ_MAX_STR_LEN = 6;
namespace OHOS {
    namespace {
    // PR-4 CAV-001: drive the pure parse helpers of AdapterProperties with fuzzed bt_property_t.
    // Every parser only looks at its argument; the value buffer is always PROPERTY_BUF_LEN bytes so a
    // declared len in [0, PROPERTY_BUF_LEN] never reads past it (two parsers read a fixed 8/4 bytes).
    constexpr int PROPERTY_BUF_LEN = 256;
    constexpr int PROPERTY_FILL_LEN = 64;
    constexpr int PROPERTY_MAX_COUNT = 8;
    const int PROPERTY_LEN_CHOICES[] = { -1, 0, 1, 2, 4, 6, 8, 16, 32, 64 };
    volatile int32_t g_parseSink = 0;

    // types only used to tag a property handed to ParseAdapterProps; the scan-mode branch is deliberately
    // absent because HandlePropertyScanMode publishes a sticky common event.
    bt_property_type_t ChooseLocalPropertyType(FuzzedDataProvider &provider)
    {
        static const bt_property_type_t types[] = {
            BT_PROPERTY_BDADDR, BT_PROPERTY_UUIDS, BT_PROPERTY_CLASS_OF_DEVICE, BT_PROPERTY_LOCAL_IO_CAPS,
            BT_PROPERTY_ADAPTER_BONDED_DEVICES, BT_PROPERTY_LOCAL_LE_FEATURES,
        };
        constexpr uint8_t count = sizeof(types) / sizeof(types[0]);
        uint8_t index = provider.ConsumeIntegralInRange<uint8_t>(0, count);
        if (index == count) {
            return static_cast<bt_property_type_t>(provider.ConsumeIntegral<uint16_t>() | 0x400);
        }
        return types[index];
    }

    int ChoosePropertyLen(FuzzedDataProvider &provider)
    {
        constexpr uint8_t count = sizeof(PROPERTY_LEN_CHOICES) / sizeof(PROPERTY_LEN_CHOICES[0]);
        uint8_t choice = provider.ConsumeIntegralInRange<uint8_t>(0, count);
        if (choice == count) {
            return provider.ConsumeIntegralInRange<int>(0, PROPERTY_BUF_LEN);
        }
        return PROPERTY_LEN_CHOICES[choice];
    }

    // type/len/val triple; val points at buf (or is null about one time in sixteen).
    void FillProperty(FuzzedDataProvider &provider, bt_property_t &property, uint8_t *buf, bt_property_type_t type)
    {
        property.type = type;
        property.len = ChoosePropertyLen(provider);
        property.val = (provider.ConsumeIntegralInRange<uint8_t>(0, 15) == 0) ? nullptr : static_cast<void *>(buf);
        if (type == BT_PROPERTY_LOCAL_LE_FEATURES && property.len == static_cast<int>(sizeof(bt_local_le_features_t))) {
            // the six bool members live at offsets 12..17 of bt_local_le_features_t; keep them 0/1
            for (size_t offset = 12; offset < 18; offset++) {
                buf[offset] = provider.ConsumeBool() ? 1 : 0;
            }
        }
    }

    std::string BuildUtf8Name(FuzzedDataProvider &provider)
    {
        static const unsigned char leadBytes[] = { 0x41, 0xC3, 0xE2, 0xF0 }; // 1/2/3/4 byte sequences
        constexpr uint8_t known = sizeof(leadBytes) / sizeof(leadBytes[0]);
        std::string name;
        size_t target = provider.ConsumeIntegralInRange<size_t>(
            bluetooth::MAX_LOC_BT_NAME_LEN + 1, bluetooth::MAX_LOC_BT_NAME_LEN * 2);
        while (name.size() < target) {
            uint8_t pick = provider.ConsumeIntegralInRange<uint8_t>(0, known);
            unsigned char lead = (pick == known) ? provider.ConsumeIntegral<uint8_t>() : leadBytes[pick];
            unsigned follow = (pick == known) ?
                (((lead & 0xE0) == 0xC0) ? 1 : (((lead & 0xF0) == 0xE0) ? 2 : (((lead & 0xF8) == 0xF0) ? 3 : 0))) :
                pick;
            name.push_back(static_cast<char>(lead));
            for (unsigned i = 0; i < follow && name.size() < target; i++) {
                name.push_back(static_cast<char>(provider.ConsumeIntegralInRange<uint8_t>(0x80, 0xBF)));
            }
        }
        return name;
    }

    // picks one of the 18 parsers, tags the property with its type and returns the index
    uint8_t PickParser(FuzzedDataProvider &provider, bt_property_t &property)
    {
        static const bt_property_type_t parserTypes[] = {
            BT_PROPERTY_BDNAME, BT_PROPERTY_BDADDR, BT_PROPERTY_UUIDS, BT_PROPERTY_TYPE_OF_DEVICE,
            BT_PROPERTY_CLASS_OF_DEVICE, BT_PROPERTY_REMOTE_RSSI, BT_PROPERTY_LOCAL_IO_CAPS,
            BT_PROPERTY_ADAPTER_SCAN_MODE, BT_PROPERTY_ADAPTER_BONDED_DEVICES, HW_BT_PROPERTY_ABS_VOLUM_KEY,
            HW_BT_PROPERTY_CUSTOM_TYPE, BT_PROPERTY_CONNECTION_TIME, BT_PROPERTY_LOCAL_LE_FEATURES,
            BT_PROPERTY_REMOTE_FRIENDLY_NAME, HW_BT_PROPERTY_RMT_IO_CAP_KEY, BT_PROPERTY_VENDOR_ID,
            BT_PROPERTY_PRODUCT_ID, BT_PROPERTY_AUTO_CONNECT_SWITCH,
        };
        constexpr uint8_t count = sizeof(parserTypes) / sizeof(parserTypes[0]);
        uint8_t which = provider.ConsumeIntegralInRange<uint8_t>(0, count - 1);
        property.type = parserTypes[which];
        return which;
    }

    void RunParser(uint8_t which, bluetooth::AdapterProperties *props, bt_property_t &property)
    {
        int scanMode = static_cast<int>(bluetooth::SCAN_MODE_NONE);
        switch (which) {
            case 0:
                g_parseSink = g_parseSink + (static_cast<int32_t>(props->ParseDeviceName(&property).size()));
                break;
            case 1:
                g_parseSink = g_parseSink + (static_cast<int32_t>(props->ParseDeviceAddr(&property).GetAddress().size()));
                break;
            case 2:
                g_parseSink = g_parseSink + (static_cast<int32_t>(props->ParseDeviceUuid(&property).size()));
                break;
            case 3:
                g_parseSink = g_parseSink + (static_cast<int32_t>(props->ParseDeviceType(&property)));
                break;
            case 4:
                g_parseSink = g_parseSink + (static_cast<int32_t>(props->ParseDeviceCod(&property)));
                break;
            case 5:
                g_parseSink = g_parseSink + (props->ParseDeviceRssi(&property));
                break;
            case 6:
                g_parseSink = g_parseSink + (props->ParseDeviceIoCapability(&property));
                break;
            case 7:
                // ParseScanMode itself only decodes; it never publishes anything
                if (props->ParseScanMode(&property, scanMode)) {
                    g_parseSink = g_parseSink + (scanMode);
                }
                break;
            case 8:
                g_parseSink = g_parseSink + (static_cast<int32_t>(props->ParseBondedDevices(&property).size()));
                break;
            case 9:
                g_parseSink = g_parseSink + (props->ParseAbsVolumeAbility(&property));
                break;
            case 10:
                g_parseSink = g_parseSink + (props->ParseDeviceCustomType(&property));
                break;
            case 11:
                g_parseSink = g_parseSink + (static_cast<int32_t>(props->ParseDeviceConnectionTime(&property)));
                break;
            case 12:
                props->ParseLocalLeFeatures(&property);
                g_parseSink = g_parseSink + (props->GetTotalNumOfTrackableAdvertisements());
                g_parseSink = g_parseSink + (props->GetBleMaxAdvertisingDataLength());
                g_parseSink = g_parseSink + (props->GetLeExtendedAdvertisingSupported() ? 1 : 0);
                g_parseSink = g_parseSink + (props->GetLe2mPhySupported() ? 1 : 0);
                break;
            case 13:
                g_parseSink = g_parseSink + (static_cast<int32_t>(props->ParseAlias(&property).size()));
                break;
            case 14:
                g_parseSink = g_parseSink + (props->ParseRemoteDeviceIoCapability(&property));
                break;
            case 15:
                g_parseSink = g_parseSink + (props->ParseDeviceVendorId(&property));
                break;
            case 16:
                g_parseSink = g_parseSink + (props->ParseDeviceProductId(&property));
                break;
            default:
                g_parseSink = g_parseSink + (props->ParseDeviceAutoConnSwitch(&property));
                break;
        }
    }

    void TestInMemoryProperties(FuzzedDataProvider &provider, bluetooth::AdapterProperties *props)
    {
        std::string address = Bluetooth::BuildAddressString(provider);
        props->SetDeviceAddress(address);
        g_parseSink = g_parseSink + (static_cast<int32_t>(props->GetDeviceAddress().size()));
        g_parseSink = g_parseSink + (static_cast<int32_t>(props->GetDeviceName().size()));

        std::vector<bluetooth::Uuid> uuids;
        int uuidCount = provider.ConsumeIntegralInRange<int>(0, 4);
        for (int i = 0; i < uuidCount; i++) {
            uuids.push_back(bluetooth::Uuid::ConvertFrom16Bits(provider.ConsumeIntegral<uint16_t>()));
        }
        props->SetServiceUuids(uuids);
        g_parseSink = g_parseSink + (static_cast<int32_t>(props->GetServiceUuids().size()));

        props->SetDeviceType(provider.ConsumeIntegral<uint32_t>());
        g_parseSink = g_parseSink + (static_cast<int32_t>(props->GetDeviceType()));

        // push then pop so the singleton's paired list does not grow across iterations
        bluetooth::RawAddress paired(address);
        props->AddPairedAddrList(paired);
        g_parseSink = g_parseSink + (static_cast<int32_t>(props->GetPairedAddrList().size()));
        props->RemovePairedDeviceList(address);
        g_parseSink = g_parseSink + (static_cast<int32_t>(props->GetDeviceClass()));
        g_parseSink = g_parseSink + (static_cast<int32_t>(props->GetIoCapability()));

        std::string name = BuildUtf8Name(provider);
        g_parseSink = g_parseSink + (static_cast<int32_t>(props->GetTruncationName(name).size()));
        g_parseSink = g_parseSink + (props->GetValidUTF8StringLength(name));
        g_parseSink = g_parseSink + (props->GetUTF8StringLength(static_cast<char>(provider.ConsumeIntegral<uint8_t>())));
    }
    }

    // PR-4 CAV-001 entry: one of {ParseAdapterProps over a small array, a single parser, parser + in-memory}.
    void TestAdapterProperties(FuzzedDataProvider &provider)
    {
        bluetooth::AdapterProperties *props = bluetooth::AdapterProperties::GetInstance();
        uint8_t buf[PROPERTY_BUF_LEN] = {0};
        for (int i = 0; i < PROPERTY_FILL_LEN; i++) {
            buf[i] = provider.ConsumeIntegral<uint8_t>();
        }
        uint8_t round = provider.ConsumeIntegralInRange<uint8_t>(0, 2);
        if (round == 0) {
            bt_property_t properties[PROPERTY_MAX_COUNT] = {};
            int count = provider.ConsumeIntegralInRange<int>(1, PROPERTY_MAX_COUNT);
            for (int i = 0; i < count; i++) {
                FillProperty(provider, properties[i], buf, ChooseLocalPropertyType(provider));
            }
            bt_status_t status = provider.ConsumeBool() ? BT_STATUS_SUCCESS : static_cast<bt_status_t>(1);
            props->ParseAdapterProps(status, count, properties);
            if (provider.ConsumeBool()) {
                props->ParseAdapterProps(status, 0, nullptr);
            }
            return;
        }
        bt_property_t property = {};
        uint8_t which = PickParser(provider, property);
        RunParser(which, props, property); // len == 0 / val == nullptr: the null-pointer early returns
        FillProperty(provider, property, buf, property.type);
        RunParser(which, props, property); // fuzzed len/val
        which = PickParser(provider, property);
        FillProperty(provider, property, buf, property.type);
        RunParser(which, props, property);
        if (round == 2) {
            TestInMemoryProperties(provider, props);
        }
    }

    void TestForAdapterDeviceConfig()
    {
        std::string addr = "00:00:00:00:00:00";
        int32_t shareType = 0;

        bluetooth::SetPbapShareType(addr, shareType);
        bluetooth::GetPbapShareType(addr, shareType);

        int32_t permission = 0;
        bluetooth::SetPbapPermission(addr, permission);
        bluetooth::GetPbapPermission(addr, permission);

        int32_t rejectCount = 0;
        bluetooth::SetPbapRejectCount(addr, rejectCount);
        bluetooth::GetPbapRejectCount(addr, rejectCount);

        bluetooth::SetMessagePermission(addr, permission);
        bluetooth::GetMessagePermission(addr, permission);

        int autoPlayValue = 0;
        bluetooth::SaveAutoPlayValue(addr, autoPlayValue);
        bluetooth::GetAutoPlayValue(addr, autoPlayValue);

        int duration = 0;
        bluetooth::SetRestrictedDuration(addr, duration);
        bluetooth::GetRestrictedDuration(addr, duration);

        bool isTrue = true;
        bluetooth::SetHfpAgVgsSupport(addr, isTrue);
        bluetooth::GetHfpAgVgsSupport(addr, isTrue);
    }

    bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
    {
        HILOGI("start");
        if ((data == nullptr) || (size < FUZZ_DATA_LEN)) {
            return false;
        }
        bluetooth::IAdapterDeviceConfig *adapterDeviceConfig = bluetooth::AdapterDeviceConfig::GetInstance();
        int len = FUZZ_MAX_STR_LEN;
        std::string str(reinterpret_cast<const char*>(data), len);
        for (int i = 0; i < len; i++) {
            char c = str[i];
            bool ret = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
            if (!ret) {
                str[i] = 'a';
            }
        }

        int value = 0;
        bool isTrue = true;
        adapterDeviceConfig->GetValue(str, str, str, value);
        adapterDeviceConfig->GetValue(str, str, str, str);
        adapterDeviceConfig->GetValue(str, str, str, isTrue);
        adapterDeviceConfig->SetValue(str, str, str, value, isTrue);
        adapterDeviceConfig->SetValue(str, str, str, str, isTrue);
        adapterDeviceConfig->SetValue(str, str, str, isTrue, isTrue);

        std::vector<std::string> columns = {"contact_id"};
        adapterDeviceConfig->GetSubSections(str, columns);
        adapterDeviceConfig->RemoveSection(str, str, isTrue);

        adapterDeviceConfig->GetValue(str, str, value);
        adapterDeviceConfig->GetValue(str, str, str);
        adapterDeviceConfig->GetValue(str, str, isTrue);
        adapterDeviceConfig->SetValue(str, str, value, isTrue);
        // PR-4 CAV-001: the integrals are consumed from the tail, so the 6 head bytes above are untouched
        FuzzedDataProvider propertyProvider(data, size);
        TestAdapterProperties(propertyProvider);
        TestForAdapterDeviceConfig();
        return true;
    }
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    /* Run your code on data */
    PermissionManager::SetAllGranted();
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}

