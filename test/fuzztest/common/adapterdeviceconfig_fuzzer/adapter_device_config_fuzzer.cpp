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
    constexpr uint16_t PROPERTY_TYPE_FLAG = 0x400;  // 未知/自定义属性类型的标记位
    constexpr uint8_t PROPERTY_NULL_MODULUS = 15;   // 约 1/16 的输入让 val 为空
    constexpr size_t LE_FEATURES_BOOL_OFFSET = 12;  // bt_local_le_features_t 中六个 bool 的起始偏移
    constexpr size_t LE_FEATURES_BOOL_END = 18;
    constexpr uint8_t UTF8_MASK_2BYTE = 0xE0;
    constexpr uint8_t UTF8_PREFIX_2BYTE = 0xC0;
    constexpr uint8_t UTF8_MASK_3BYTE = 0xF0;
    constexpr uint8_t UTF8_PREFIX_3BYTE = 0xE0;
    constexpr uint8_t UTF8_MASK_4BYTE = 0xF8;
    constexpr uint8_t UTF8_PREFIX_4BYTE = 0xF0;
    constexpr uint8_t UTF8_CONTINUATION_MIN = 0x80;
    constexpr uint8_t UTF8_CONTINUATION_MAX = 0xBF;
    constexpr int MAX_TEST_UUIDS = 4;
    constexpr uint8_t ROUND_MAX = 2;
    constexpr uint8_t PARSER_SIMPLE_MAX = 11;  // 0..11 走简单解析器，12..17 走扩展解析器
    constexpr size_t NAME_LEN_MULTIPLIER = 2;
    constexpr unsigned UTF8_FOLLOW_2 = 2;  // 3 字节序列的后续字节数
    constexpr unsigned UTF8_FOLLOW_3 = 3;  // 4 字节序列的后续字节数
    constexpr int PROPERTY_LEN_TWO = 2;
constexpr int PROPERTY_LEN_FOUR = 4;
constexpr int PROPERTY_LEN_SIX = 6;
constexpr int PROPERTY_LEN_EIGHT = 8;
constexpr int PROPERTY_LEN_SIXTEEN = 16;
constexpr int PROPERTY_LEN_THIRTYTWO = 32;
constexpr int PROPERTY_LEN_SIXTYFOUR = 64;
const int PROPERTY_LEN_CHOICES[] = {
    -1, 0, 1, PROPERTY_LEN_TWO, PROPERTY_LEN_FOUR, PROPERTY_LEN_SIX, PROPERTY_LEN_EIGHT,
    PROPERTY_LEN_SIXTEEN, PROPERTY_LEN_THIRTYTWO, PROPERTY_LEN_SIXTYFOUR,
};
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
            return static_cast<bt_property_type_t>(provider.ConsumeIntegral<uint16_t>() | PROPERTY_TYPE_FLAG);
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
        property.val = (provider.ConsumeIntegralInRange<uint8_t>(0, PROPERTY_NULL_MODULUS) == 0) ?
            nullptr : static_cast<void *>(buf);
        if (type == BT_PROPERTY_LOCAL_LE_FEATURES && property.len == static_cast<int>(sizeof(bt_local_le_features_t))) {
            // the six bool members live at offsets 12..17 of bt_local_le_features_t; keep them 0/1
            for (size_t offset = LE_FEATURES_BOOL_OFFSET; offset < LE_FEATURES_BOOL_END; offset++) {
                buf[offset] = provider.ConsumeBool() ? 1 : 0;
            }
        }
    }

    std::string BuildUtf8Name(FuzzedDataProvider &provider)
    {
        constexpr unsigned char UTF8_LEAD_1BYTE = 0x41;
constexpr unsigned char UTF8_LEAD_2BYTE = 0xC3;
constexpr unsigned char UTF8_LEAD_3BYTE = 0xE2;
constexpr unsigned char UTF8_LEAD_4BYTE = 0xF0;
static const unsigned char leadBytes[] = {
    UTF8_LEAD_1BYTE, UTF8_LEAD_2BYTE, UTF8_LEAD_3BYTE, UTF8_LEAD_4BYTE};  // 1/2/3/4 byte sequences
        constexpr uint8_t known = sizeof(leadBytes) / sizeof(leadBytes[0]);
        std::string name;
        size_t target = provider.ConsumeIntegralInRange<size_t>(
            bluetooth::MAX_LOC_BT_NAME_LEN + 1, bluetooth::MAX_LOC_BT_NAME_LEN * NAME_LEN_MULTIPLIER);
        while (name.size() < target) {
            uint8_t pick = provider.ConsumeIntegralInRange<uint8_t>(0, known);
            unsigned char lead = (pick == known) ? provider.ConsumeIntegral<uint8_t>() : leadBytes[pick];
            unsigned follow = (pick == known) ?
                (((lead & UTF8_MASK_2BYTE) == UTF8_PREFIX_2BYTE) ? 1 :
                (((lead & UTF8_MASK_3BYTE) == UTF8_PREFIX_3BYTE) ? UTF8_FOLLOW_2 :
                (((lead & UTF8_MASK_4BYTE) == UTF8_PREFIX_4BYTE) ? UTF8_FOLLOW_3 : 0))) : pick;
            name.push_back(static_cast<char>(lead));
            for (unsigned i = 0; i < follow && name.size() < target; i++) {
                name.push_back(static_cast<char>(
                    provider.ConsumeIntegralInRange<uint8_t>(UTF8_CONTINUATION_MIN, UTF8_CONTINUATION_MAX)));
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

// PickParser() 返回的下标；switch 用枚举避免裸数字。
enum class ParserKind : uint8_t {
    DEVICE_NAME = 0,
    DEVICE_ADDR,
    DEVICE_UUID,
    DEVICE_TYPE,
    DEVICE_COD,
    DEVICE_RSSI,
    IO_CAPABILITY,
    SCAN_MODE,
    BONDED_DEVICES,
    ABS_VOLUME,
    CUSTOM_TYPE,
    CONNECTION_TIME,
    LOCAL_LE_FEATURES,
    ALIAS,
    REMOTE_IO_CAP,
    VENDOR_ID,
    PRODUCT_ID,
    AUTO_CONN_SWITCH,
    COUNT,
};

    // 0..11：单返回值解析器。
    void RunSimpleParser(uint8_t which, bluetooth::AdapterProperties *props, bt_property_t &property)
    {
        int scanMode = static_cast<int>(bluetooth::SCAN_MODE_NONE);
        switch (static_cast<ParserKind>(which)) {
            case ParserKind::DEVICE_NAME:
                g_parseSink = g_parseSink + (static_cast<int32_t>(props->ParseDeviceName(&property).size()));
                break;
            case ParserKind::DEVICE_ADDR:
                g_parseSink = g_parseSink +
                    (static_cast<int32_t>(props->ParseDeviceAddr(&property).GetAddress().size()));
                break;
            case ParserKind::DEVICE_UUID:
                g_parseSink = g_parseSink + (static_cast<int32_t>(props->ParseDeviceUuid(&property).size()));
                break;
            case ParserKind::DEVICE_TYPE:
                g_parseSink = g_parseSink + (static_cast<int32_t>(props->ParseDeviceType(&property)));
                break;
            case ParserKind::DEVICE_COD:
                g_parseSink = g_parseSink + (static_cast<int32_t>(props->ParseDeviceCod(&property)));
                break;
            case ParserKind::DEVICE_RSSI:
                g_parseSink = g_parseSink + (props->ParseDeviceRssi(&property));
                break;
            case ParserKind::IO_CAPABILITY:
                g_parseSink = g_parseSink + (props->ParseDeviceIoCapability(&property));
                break;
            case ParserKind::SCAN_MODE:
                // ParseScanMode itself only decodes; it never publishes anything
                if (props->ParseScanMode(&property, scanMode)) {
                    g_parseSink = g_parseSink + (scanMode);
                }
                break;
            case ParserKind::BONDED_DEVICES:
                g_parseSink = g_parseSink + (static_cast<int32_t>(props->ParseBondedDevices(&property).size()));
                break;
            case ParserKind::ABS_VOLUME:
                g_parseSink = g_parseSink + (props->ParseAbsVolumeAbility(&property));
                break;
            case ParserKind::CUSTOM_TYPE:
                g_parseSink = g_parseSink + (props->ParseDeviceCustomType(&property));
                break;
            case ParserKind::CONNECTION_TIME:
                g_parseSink = g_parseSink + (static_cast<int32_t>(props->ParseDeviceConnectionTime(&property)));
                break;
            default:
                break;
        }
    }

    // 12..17：LOCAL_LE_FEATURES 的四个派生 getter，以及别名/远端 IO/厂商/产品/自动连接解析器。
    void RunExtendedParser(uint8_t which, bluetooth::AdapterProperties *props, bt_property_t &property)
    {
        switch (static_cast<ParserKind>(which)) {
            case ParserKind::LOCAL_LE_FEATURES:
                props->ParseLocalLeFeatures(&property);
                g_parseSink = g_parseSink + (props->GetTotalNumOfTrackableAdvertisements());
                g_parseSink = g_parseSink + (props->GetBleMaxAdvertisingDataLength());
                g_parseSink = g_parseSink + (props->GetLeExtendedAdvertisingSupported() ? 1 : 0);
                g_parseSink = g_parseSink + (props->GetLe2mPhySupported() ? 1 : 0);
                break;
            case ParserKind::ALIAS:
                g_parseSink = g_parseSink + (static_cast<int32_t>(props->ParseAlias(&property).size()));
                break;
            case ParserKind::REMOTE_IO_CAP:
                g_parseSink = g_parseSink + (props->ParseRemoteDeviceIoCapability(&property));
                break;
            case ParserKind::VENDOR_ID:
                g_parseSink = g_parseSink + (props->ParseDeviceVendorId(&property));
                break;
            case ParserKind::PRODUCT_ID:
                g_parseSink = g_parseSink + (props->ParseDeviceProductId(&property));
                break;
            default:
                g_parseSink = g_parseSink + (props->ParseDeviceAutoConnSwitch(&property));
                break;
        }
    }

    void RunParser(uint8_t which, bluetooth::AdapterProperties *props, bt_property_t &property)
    {
        if (which <= PARSER_SIMPLE_MAX) {
            RunSimpleParser(which, props, property);
            return;
        }
        RunExtendedParser(which, props, property);
    }

    void TestInMemoryProperties(FuzzedDataProvider &provider, bluetooth::AdapterProperties *props)
    {
        std::string address = Bluetooth::BuildAddressString(provider);
        props->SetDeviceAddress(address);
        g_parseSink = g_parseSink + (static_cast<int32_t>(props->GetDeviceAddress().size()));
        g_parseSink = g_parseSink + (static_cast<int32_t>(props->GetDeviceName().size()));

        std::vector<bluetooth::Uuid> uuids;
        int uuidCount = provider.ConsumeIntegralInRange<int>(0, MAX_TEST_UUIDS);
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
        g_parseSink = g_parseSink +
            (props->GetUTF8StringLength(static_cast<char>(provider.ConsumeIntegral<uint8_t>())));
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
        uint8_t round = provider.ConsumeIntegralInRange<uint8_t>(0, ROUND_MAX);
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
        if (round == ROUND_MAX) {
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

