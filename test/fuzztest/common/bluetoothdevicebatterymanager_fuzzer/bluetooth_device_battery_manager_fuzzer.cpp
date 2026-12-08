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

#include "bluetooth_device_battery_manager_fuzzer.h"
#include "permission_manager.h"
#include "bluetooth_device_battery_manager.h"
#include "bt_battery_info.h"
#include "bluetooth_log.h"
#include "securec.h"
#include "../../bt_utils/fuzztest_utils.h"
#include "remote_device_properties.h"
#include "vendor_interface.h"
#include "service_util.h"
#include "fuzzer/FuzzedDataProvider.h"

#include <cstdint>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

using namespace std;
using namespace OHOS::Bluetooth;
namespace OHOS {
namespace bluetooth {
namespace {
// PR-4 CAV-004 / CAV-008. Two fixed devices keep the singletons from growing across iterations and every
// ACL link opened here is closed again at the end of the iteration.
const std::string ADDR_A = "11:22:33:44:55:66";
const std::string ADDR_B = "22:33:44:55:66:77";
const std::string ADDR_UNKNOWN = "AA:BB:CC:DD:EE:FF";
const char * const ADDR_INVALID = INVALID_MAC_ADDRESS;
constexpr int PROPERTY_BUF_LEN = 256;
constexpr int PROPERTY_FILL_LEN = 64;
constexpr int PROPERTY_MAX_COUNT = 8;
constexpr uint16_t PROPERTY_TYPE_FLAG = 0x400;
constexpr uint8_t PROPERTY_NULL_MODULUS = 15;
constexpr uint8_t OBTAIN_TYPE_MAX = 3;
constexpr uint8_t OBTAIN_TYPE_INVALID = 4;
constexpr uint8_t CONNECTION_STATE_MAX = 5;
constexpr uint8_t MAX_DESCRIPTION_LEN = 32;
constexpr int32_t MIN_BATTERY_LEVEL = -1;
constexpr int32_t MAX_BATTERY_LEVEL = 100;
constexpr int32_t CHARGE_STATE_MAX = 3;
constexpr uint8_t MAX_BATTERY_KEY = 9;
constexpr uint8_t BYTE_MASK = 0xFF;
constexpr int MAX_HW_DEVICE_TYPE = 0x70;
constexpr int32_t CLOUD_BOND_STATE_MAX = 5;
constexpr int32_t SAMPLE_BATTERY_LEVEL = 70;
constexpr size_t SUFFIX_LEN = 6;
constexpr int WIDTH_EIGHT = 8;
constexpr int WIDTH_SIXTEEN = 16;
constexpr int WIDTH_FOUR = 4;
constexpr size_t CONNECTION_TIME_MIN_LEN = 8;
constexpr int CONNECTION_TIME_MAX_LEN = 64;
constexpr size_t IO_CAP_MIN_LEN = 4;
constexpr int IO_CAP_MAX_LEN = 64;
constexpr int AT_PAIRS_MAX = 3;
constexpr int NON_SPECIAL_KEY_MIN = 2;
constexpr int MIN_BATTERY_VALUE = 10;
constexpr int MAX_BATTERY_VALUE = 209;
constexpr uint8_t VENDOR_KIND_MAX = 4;
// BuildIphoneAtCommand 的破坏方式。
enum class BreakerKind : uint8_t {
    NONE = 0,
    EXTRA_FIELD,
    MISSING_FIELD,
    NON_DIGIT,
    EMPTY,
    NO_EQUALS,
    COUNT,
};
constexpr uint8_t BREAKER_MAX = static_cast<uint8_t>(BreakerKind::COUNT);
// BuildVendorAtCommand 的命令种类。
enum class VendorKind : uint8_t {
    BATTERY = 0,
    UPDATE,
    CLOSE,
    UNUSED,
    NO_EQUALS,
    COUNT,
};
constexpr int DEVICE_QUEUE_EVICTION_COUNT = 201; // MAX_DEVICE_QUEUE_SIZE is 200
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
const char * const BATTERY_VALUES[] = {
    "7,1,100,2,100,3,1,4,100,5,1,6,100,7,0", // every key
    "1,1,50",                                // single normal level
    "1,8,5",                                 // unknown key 8: accepted by the validity check, ignored by the setter
    "1,7,0",                                 // box charge state
    "2,1,100",                               // count mismatch
    "1,1,101",                               // level out of range
    "1,2,4",                                 // charge state out of range
    "1,1,abc",                               // non digit
    "",                                      // empty
};
volatile int32_t g_batterySink = 0;

std::string PickBatteryValue(FuzzedDataProvider &provider)
{
    constexpr uint8_t count = sizeof(BATTERY_VALUES) / sizeof(BATTERY_VALUES[0]);
    return BATTERY_VALUES[provider.ConsumeIntegralInRange<uint8_t>(0, count - 1)];
}

// "+IPHONEACCEV=<pairs>,<key>,<value>,..."; one time in six the structure is broken on purpose.
std::string BuildIphoneAtCommand(FuzzedDataProvider &provider)
{
    int pairs = provider.ConsumeIntegralInRange<int>(1, AT_PAIRS_MAX);
    std::vector<std::string> tokens;
    tokens.push_back(std::to_string(pairs));
    for (int i = 0; i < pairs; i++) {
        bool batteryKey = provider.ConsumeBool();
        tokens.push_back(std::to_string(batteryKey ? 1 :
            provider.ConsumeIntegralInRange<int>(NON_SPECIAL_KEY_MIN, MAX_BATTERY_KEY)));
        bool inRange = provider.ConsumeBool();
        tokens.push_back(std::to_string(inRange ? provider.ConsumeIntegralInRange<int>(0, MAX_BATTERY_KEY) :
            provider.ConsumeIntegralInRange<int>(MIN_BATTERY_VALUE, MAX_BATTERY_VALUE)));
    }
    uint8_t breaker = provider.ConsumeIntegralInRange<uint8_t>(0, BREAKER_MAX);
    switch (static_cast<BreakerKind>(breaker)) {
        case BreakerKind::EXTRA_FIELD:
            tokens.push_back("7");  // one field too many
            break;
        case BreakerKind::MISSING_FIELD:
            tokens.pop_back();  // one field missing
            break;
        case BreakerKind::NON_DIGIT:
            tokens[1 + provider.ConsumeIntegral<size_t>() % (tokens.size() - 1)] = "x";  // non digit
            break;
        case BreakerKind::EMPTY:
            return "";
        case BreakerKind::NO_EQUALS:
            return "+IPHONEACCEV";  // no '='
        default:
            break;
    }
    std::string command = "+IPHONEACCEV=";
    for (size_t i = 0; i < tokens.size(); i++) {
        command += tokens[i];
        if (i + 1 < tokens.size()) {
            command += ",";
        }
    }
    return command;
}

// Vendor battery AT command. The prefixes are resolved at run time: they come from the vendor library and
// are empty when that library is missing (StartWith(x, "") then matches everything).
std::string BuildVendorAtCommand(FuzzedDataProvider &provider)
{
    uint8_t kind = provider.ConsumeIntegralInRange<uint8_t>(0, VENDOR_KIND_MAX);
    std::string prefix = "+UNKNOWNCMD";
    switch (static_cast<VendorKind>(kind)) {
        case VendorKind::BATTERY:
            prefix = VendorInterface::GetVendorCommandType(VendorCommandType::VENDOR_BATTERY);
            break;
        case VendorKind::UPDATE:
            prefix = VendorInterface::GetVendorCommandType(VendorCommandType::UPDATE_VENDOR_BATTERY);
            break;
        case VendorKind::CLOSE:
            prefix = VendorInterface::GetVendorCommandType(VendorCommandType::CLOSE_VENDOR_BATTERY);
            break;
        case VendorKind::NO_EQUALS:
            return prefix;  // no '='
        default:
            break;
    }
    return prefix + "=" + PickBatteryValue(provider);
}

std::string TextAfterEquals(const std::string &atCommand)
{
    size_t pos = atCommand.find('=');
    return (pos == std::string::npos) ? "" : atCommand.substr(pos + 1);
}

// PR-4 CAV-004: the part of the battery manager that never reaches ReportDeviceBatteryInfo. That function
// publishes a sticky common event, so ProcessHfpConnected is only called while no ACL link exists: with a
// link plus a valid level it would report the level.
// iPhone/vendor AT 路径、HFP 连接与 ACL 状态机（ACL 在末尾统一断开）。
void RunBatteryInfoPaths(FuzzedDataProvider &provider, BluetoothDeviceBatteryManager *batteryManager,
    uint8_t obtainType, const std::string &commandValue, BatteryInfo &info)
{
    // iPhone accessory battery path, through the AT entry and directly
    std::string iphoneCommand = BuildIphoneAtCommand(provider);
    batteryManager->ProcessBatteryCommond(ADDR_A, iphoneCommand);
    g_batterySink = g_batterySink + (batteryManager->ProcessIphoneAccevBatteryEvent(ADDR_A,
        TextAfterEquals(iphoneCommand)) ? 1 : 0);
    g_batterySink = g_batterySink +
        (batteryManager->ProcessIphoneAccevBatteryEvent(ADDR_INVALID, "1,1,5") ? 1 : 0);

    // vendor battery path with runtime prefixes
    std::string vendorCommand = BuildVendorAtCommand(provider);
    g_batterySink = g_batterySink +
        (batteryManager->ProcessHwBatteryCommond(ADDR_A, vendorCommand, obtainType) ? 1 : 0);
    batteryManager->ProcessHwBatteryInfo(ADDR_A, commandValue, obtainType);
    batteryManager->ProcessHwBatteryInfo(ADDR_INVALID, commandValue, obtainType);
    batteryManager->ProcessHwBatteryInfo(ADDR_UNKNOWN, commandValue, obtainType);

    // HFP connected before any ACL link exists: stops at the INVALID check or at the not-current-device check
    batteryManager->ProcessHfpConnected(ADDR_A);
    batteryManager->ProcessHfpConnected(ADDR_B);

    // populate the battery info of device A
    batteryManager->ParseBatteryInfo("7,1,80,2,60,3,1,4,55,5,1,6,90,7,0", info);
    batteryManager->LogBatteryInfo(info);
    batteryManager->UpdateBatteryInfoAndReport(ADDR_A, obtainType, info);
    // HFP connected with a valid level but no ACL link: UpdateBatteryStatus finds nothing to flag
    batteryManager->ProcessHfpConnected(ADDR_A);

    // active device changes
    std::string profileName = provider.ConsumeBool() ? "HfpAgService" :
        (provider.ConsumeBool() ? "A2dpSrcService" : "UnknownService");
    batteryManager->ProcessActiveDeviceChanged(profileName, ADDR_A);
    batteryManager->ProcessActiveDeviceChanged("A2dpSrcService", ADDR_INVALID);

    // ACL state machine with the two fixed devices
    int32_t stateB = provider.ConsumeIntegralInRange<int32_t>(0, CONNECTION_STATE_MAX);
    batteryManager->ProcessAclStateChanged(ADDR_A, CONNECTION_STATE_CONNECTED);
    batteryManager->ProcessAclStateChanged(ADDR_B, stateB);
    batteryManager->ProcessAclConnected(ADDR_A); // second add: "is exist, add device again"
    g_batterySink = g_batterySink + (batteryManager->GetCurrentBatteryDevice(true).size());
    g_batterySink = g_batterySink + (batteryManager->GetCurrentBatteryDevice(false).size());
    g_batterySink = g_batterySink + (batteryManager->GetLastConnectedDevice(true).size());
    g_batterySink = g_batterySink + (batteryManager->GetDeviceReportBatteryLevel(ADDR_A));
    g_batterySink = g_batterySink + (batteryManager->GetDeviceReportBatteryLevel(ADDR_B));
    g_batterySink = g_batterySink + (batteryManager->GetDeviceReportBatteryLevel(ADDR_INVALID));

    // find-device description and control status frames (stop at the classic adapter check)
    std::vector<uint8_t> description;
    uint8_t descriptionLen = provider.ConsumeIntegralInRange<uint8_t>(0, MAX_DESCRIPTION_LEN);
    for (uint8_t i = 0; i < descriptionLen; i++) {
        description.push_back(provider.ConsumeIntegral<uint8_t>());
    }
    batteryManager->ProcessFindDeviceCommond(ADDR_A, description);
    batteryManager->ProcessFindDeviceCommond(ADDR_A, std::vector<uint8_t>());
    batteryManager->ProcessFindDeviceCommond(ADDR_UNKNOWN, description);
}

// 电池信息合并规则、系统 HAP 入口、key/value 校验与设备通知的早退分支。
void RunBatteryMergeRules(FuzzedDataProvider &provider, BluetoothDeviceBatteryManager *batteryManager,
    uint8_t obtainType, const std::string &commandValue, BatteryInfo &info)
{
    // battery info merge rules with populated structures
    BatteryDetailInfo detail;
    detail.batteryObtainType_ = provider.ConsumeIntegralInRange<uint8_t>(0, OBTAIN_TYPE_MAX);
    detail.batteryInfo_.batteryLevel_ = provider.ConsumeIntegralInRange<int32_t>(MIN_BATTERY_LEVEL, MAX_BATTERY_LEVEL);
    BatteryInfo merge;
    merge.batteryLevel_ = provider.ConsumeIntegralInRange<int32_t>(MIN_BATTERY_LEVEL, MAX_BATTERY_LEVEL);
    merge.leftEarBatteryLevel_ = provider.ConsumeIntegralInRange<int32_t>(MIN_BATTERY_LEVEL, MAX_BATTERY_LEVEL);
    merge.rightEarBatteryLevel_ = provider.ConsumeIntegralInRange<int32_t>(MIN_BATTERY_LEVEL, MAX_BATTERY_LEVEL);
    merge.boxBatteryLevel_ = provider.ConsumeIntegralInRange<int32_t>(MIN_BATTERY_LEVEL, MAX_BATTERY_LEVEL);
    merge.leftEarChargeState_ = provider.ConsumeIntegralInRange<int32_t>(0, CHARGE_STATE_MAX);
    merge.rightEarChargeState_ = provider.ConsumeIntegralInRange<int32_t>(0, CHARGE_STATE_MAX);
    g_batterySink = g_batterySink + (batteryManager->IsInCharge(merge) ? 1 : 0);
    batteryManager->UpdateDeviceBatteryInfo(merge, obtainType, detail);
    g_batterySink = g_batterySink + (batteryManager->CalcuBatteryLevel(detail));
    g_batterySink = g_batterySink + (batteryManager->CalcuBatteryLevel(BatteryDetailInfo()));
    batteryManager->UpdateBatteryInfoAndReport(ADDR_A, obtainType, merge);

    // system HAP entry and the error branches of UpdateBatteryInfoAndReport
    batteryManager->SetRemoteDeviceBatteryInfo(RawAddress(ADDR_A), merge);
    batteryManager->UpdateBatteryInfoAndReport(ADDR_A, 0, merge);
    batteryManager->UpdateBatteryInfoAndReport(ADDR_A, OBTAIN_TYPE_INVALID, merge);
    batteryManager->UpdateBatteryInfoAndReport(ADDR_INVALID, obtainType, merge);
    batteryManager->UpdateBatteryInfoAndReport(ADDR_UNKNOWN, obtainType, merge);

    // key / value validity and the setter switch
    uint8_t key = provider.ConsumeIntegralInRange<uint8_t>(1, MAX_BATTERY_KEY);
    constexpr int32_t batteryLevelHalf = 50;
constexpr int32_t batteryLevelFull = 100;
constexpr int32_t batteryLevelOver = 101;
    int32_t valueChoices[] = { -1, 0, batteryLevelHalf, batteryLevelFull, batteryLevelOver, INT32_MAX };
    int32_t value = valueChoices[provider.ConsumeIntegralInRange<uint8_t>(
        0, sizeof(valueChoices) / sizeof(int32_t) - 1)];
    g_batterySink = g_batterySink + (batteryManager->CheckBatteryInfoValid(key, value) ? 1 : 0);
    batteryManager->SetBatteryInfo(key, value, info);
    batteryManager->ParseBatteryInfo(commandValue, info);

    // device notifications on their early-return paths (currentBatteryDevice_ stays empty)
    batteryManager->NotifyForDeviceChanged(ADDR_A);
    batteryManager->NotifyForDeviceChanged("");
    batteryManager->ProcessHfpDisconnected(ADDR_A);
    batteryManager->ProcessHfpDisconnected(ADDR_INVALID);
    uint8_t earphonePropVal = provider.ConsumeIntegral<uint8_t>();
    uint8_t connStateVal = provider.ConsumeBool() ? BYTE_MASK : provider.ConsumeIntegral<uint8_t>();
    batteryManager->DeviceConnUpdate(ADDR_A, earphonePropVal, connStateVal);
    batteryManager->DeviceControlStatus(ADDR_A, provider.ConsumeIntegral<uint8_t>(),
        provider.ConsumeIntegral<uint8_t>());
    batteryManager->SetDeviceSupportBattery(ADDR_A);

    // close every ACL link opened above so the singleton is clean for the next iteration
    batteryManager->ProcessAclStateChanged(ADDR_A, CONNECTION_STATE_DISCONNECTED);
    batteryManager->ProcessAclStateChanged(ADDR_B, CONNECTION_STATE_DISCONNECTED);
    if (batteryManager->FindConnectedDevice(ADDR_A).second) {
        HILOGE("device A still flagged as battery device");
    }
}

void TestBatteryManager(FuzzedDataProvider &provider, BluetoothDeviceBatteryManager *batteryManager)
{
    uint8_t obtainType = provider.ConsumeIntegralInRange<uint8_t>(1, OBTAIN_TYPE_MAX);
    std::string commandValue = PickBatteryValue(provider);
    BatteryInfo info;
    RunBatteryInfoPaths(provider, batteryManager, obtainType, commandValue, info);
    RunBatteryMergeRules(provider, batteryManager, obtainType, commandValue, info);
}

// PR-4 CAV-008: remote device property table. Types that publish events (BDNAME, cloud cap, a real alias),
// the pairing APIs and anything that reaches the Bluetooth stack are not fed.
bt_property_type_t ChooseRemotePropertyType(FuzzedDataProvider &provider)
{
    static const bt_property_type_t types[] = {
        ::BT_PROPERTY_BDADDR, ::BT_PROPERTY_UUIDS, ::BT_PROPERTY_CLASS_OF_DEVICE, ::BT_PROPERTY_TYPE_OF_DEVICE,
        ::HW_BT_PROPERTY_ABS_VOLUM_KEY, ::BT_PROPERTY_REMOTE_RSSI, ::HW_BT_PROPERTY_CUSTOM_TYPE,
        ::HW_BT_PROPERTY_RMT_IO_CAP_KEY, ::BT_PROPERTY_VENDOR_ID, ::BT_PROPERTY_PRODUCT_ID,
        ::BT_PROPERTY_REMOTE_MANUFACTURE_HW, ::BT_PROPERTY_CONNECTION_TIME, ::BT_PROPERTY_REMOTE_VERSION_INFO,
        ::BT_PROPERTY_AUTO_CONNECT_SWITCH, ::BT_PROPERTY_REMOTE_FRIENDLY_NAME,
    };
    constexpr uint8_t count = sizeof(types) / sizeof(types[0]);
    uint8_t index = provider.ConsumeIntegralInRange<uint8_t>(0, count);
    if (index == count) {
        return static_cast<bt_property_type_t>(provider.ConsumeIntegral<uint16_t>() | PROPERTY_TYPE_FLAG);
    }
    return types[index];
}

void FillRemoteProperty(FuzzedDataProvider &provider, bt_property_t &property, uint8_t *buf)
{
    property.type = ChooseRemotePropertyType(provider);
    bool nullVal = provider.ConsumeIntegralInRange<uint8_t>(0, PROPERTY_NULL_MODULUS) == 0;
    int len = 0;
    if (property.type == ::BT_PROPERTY_CONNECTION_TIME) {
        // ParseDeviceConnectionTime reads 8 bytes whatever len says: keep len <= 0 or >= 8
        static const int widths[] = { -1, 0, WIDTH_EIGHT, WIDTH_SIXTEEN };
        constexpr uint8_t widthCount = sizeof(widths) / sizeof(widths[0]);
        uint8_t pick = provider.ConsumeIntegralInRange<uint8_t>(0, widthCount);
        len = (pick < widthCount) ? widths[pick] :
            provider.ConsumeIntegralInRange<int>(CONNECTION_TIME_MIN_LEN, CONNECTION_TIME_MAX_LEN);
    } else if (property.type == ::HW_BT_PROPERTY_RMT_IO_CAP_KEY) {
        // ParseRemoteDeviceIoCapability reads 4 bytes whatever len says: keep len <= 0 or >= 4
                static const int widths[] = { -1, 0, WIDTH_FOUR, WIDTH_EIGHT };
        constexpr uint8_t widthCount = sizeof(widths) / sizeof(widths[0]);
        uint8_t pick = provider.ConsumeIntegralInRange<uint8_t>(0, widthCount);
        len = (pick < widthCount) ? widths[pick] : provider.ConsumeIntegralInRange<int>(IO_CAP_MIN_LEN, IO_CAP_MAX_LEN);
    } else if (property.type == ::BT_PROPERTY_REMOTE_FRIENDLY_NAME) {
        // any non-empty alias is broadcast: only the "invalid alias" early return is exercised
        nullVal = true;
        len = provider.ConsumeBool() ? -1 : 0;
    } else {
        constexpr uint8_t choiceCount = sizeof(PROPERTY_LEN_CHOICES) / sizeof(PROPERTY_LEN_CHOICES[0]);
        uint8_t pick = provider.ConsumeIntegralInRange<uint8_t>(0, choiceCount);
        len = (pick < choiceCount) ? PROPERTY_LEN_CHOICES[pick] :
            provider.ConsumeIntegralInRange<int>(0, PROPERTY_BUF_LEN);
    }
    property.len = len;
    property.val = nullVal ? nullptr : static_cast<void *>(buf);
}

// getter 覆盖（不改变配对状态）。
void RunRemoteGetters(RemoteDeviceProperties *remoteProps)
{
    const RawAddress addrA(ADDR_A);
    const RawAddress addrB(ADDR_B);
    const RawAddress addrUnknown(ADDR_UNKNOWN);

    // getters
    g_batterySink = g_batterySink + (remoteProps->GetDeviceName(addrA).size());
    g_batterySink = g_batterySink + (remoteProps->GetDeviceName(addrA, false).size());
    g_batterySink = g_batterySink + (remoteProps->GetDeviceUuids(addrA).size());
    g_batterySink = g_batterySink + (remoteProps->IsBondedFromLocal(addrA) ? 1 : 0);
    g_batterySink = g_batterySink + (remoteProps->GetBtPairedDevices().size());
    g_batterySink = g_batterySink + (remoteProps->GetBluetoothDeviceFromMap(addrA) != nullptr ? 1 : 0);
    g_batterySink = g_batterySink + (remoteProps->GetBluetoothDeviceFromMap(addrUnknown) != nullptr ? 1 : 0);
    g_batterySink = g_batterySink + (remoteProps->GetPairState(addrA));
    g_batterySink = g_batterySink + (remoteProps->GetDeviceType(addrA));
    g_batterySink = g_batterySink + (remoteProps->IsBrDeviceType(ADDR_A) ? 1 : 0);
    g_batterySink = g_batterySink + (remoteProps->GetDeviceClass(addrA));
    g_batterySink = g_batterySink + (remoteProps->GetAliasName(addrA).size());
    g_batterySink = g_batterySink + (remoteProps->GetHwRemoteDeviceType(addrA));
    g_batterySink = g_batterySink + (remoteProps->GetCustomType(addrA));
    g_batterySink = g_batterySink + (remoteProps->GetDeviceAbsVolumeAbility(addrA));
    g_batterySink = g_batterySink + (remoteProps->GetDeviceAbsVolumeAbility(addrUnknown));
    g_batterySink = g_batterySink + (remoteProps->IsAclConnected(addrA) ? 1 : 0);
    g_batterySink = g_batterySink + (remoteProps->IsAclEncrypted(addrA) ? 1 : 0);
    g_batterySink = g_batterySink + (remoteProps->GetNotPairNoneDevices().size());
    g_batterySink = g_batterySink + (remoteProps->IsRemoteDeviceMapEmpty() ? 1 : 0);
    g_batterySink = g_batterySink + (remoteProps->IsNeedDelayConnect(addrA) ? 1 : 0);
    g_batterySink = g_batterySink + (remoteProps->IsNeedDelayConnect(addrUnknown) ? 1 : 0);
    g_batterySink = g_batterySink + (static_cast<int32_t>(remoteProps->GetLastConnectionTime(addrA)));
    g_batterySink = g_batterySink + (remoteProps->IsCloudDevice(addrA) ? 1 : 0);
    g_batterySink = g_batterySink + (remoteProps->IsCloudDevice(addrUnknown) ? 1 : 0);
    g_batterySink = g_batterySink + (remoteProps->GetCloudBondState(addrA));
    g_batterySink = g_batterySink + (remoteProps->GetCloudBondState(addrUnknown));
    g_batterySink = g_batterySink + (remoteProps->IsCloudPairInProgress(addrA) ? 1 : 0);
    g_batterySink = g_batterySink + (remoteProps->IsStartCloudPair(addrA) ? 1 : 0);
}

// in-memory setter、cloud/白名单/timer 与电池槽位。
void RunRemoteSetters(FuzzedDataProvider &provider, RemoteDeviceProperties *remoteProps)
{
    const RawAddress addrA(ADDR_A);
    const RawAddress addrB(ADDR_B);
    // in-memory setters (no pairing state is ever changed)
    remoteProps->UpdateRemoteDeviceCod(addrA, provider.ConsumeIntegral<int>());
    remoteProps->UpdateRemoteHwDeviceType(addrA, provider.ConsumeIntegralInRange<int>(-1, MAX_HW_DEVICE_TYPE));
    // only a device whose name is still empty may be passed: a real name change is broadcast
    if (remoteProps->GetDeviceName(addrA, false).empty()) {
        remoteProps->UpdateRemoteDeviceName(addrA, "");
    }
    remoteProps->SetCloudDevice(addrA, provider.ConsumeBool());
    remoteProps->SetCloudBondState(addrA, provider.ConsumeIntegralInRange<int32_t>(0, CONNECTION_STATE_MAX));
    remoteProps->SetCloudPairInProgress(addrA, provider.ConsumeBool());
    uint32_t profileId = provider.ConsumeIntegral<uint32_t>();
    remoteProps->SetDevProactiveDisconnectFlag(ADDR_A, profileId, true);
    g_batterySink = g_batterySink + (remoteProps->IsDevProactiveDisconnect(ADDR_A, profileId) ? 1 : 0);
    g_batterySink = g_batterySink +
        (remoteProps->GetDevConnStateChangeCause(addrA, profileId, CONNECTION_STATE_DISCONNECTED));
    g_batterySink = g_batterySink +
        (remoteProps->GetDevConnStateChangeCause(addrA, profileId, CONNECTION_STATE_CONNECTED));
    g_batterySink = g_batterySink +
        (remoteProps->GetDevConnStateChangeCause(addrB, profileId, CONNECTION_STATE_DISCONNECTED));
    int32_t userId = provider.ConsumeBool() ? INVALID_USER_ID : provider.ConsumeIntegral<int32_t>();
    remoteProps->SetPairCallerUserId(addrA, userId);
    g_batterySink = g_batterySink + (remoteProps->GetPairCallerUserId(addrA));
    remoteProps->RemovePairCallerUserId(addrA);
    remoteProps->StackErrnoCallback(addrA, provider.ConsumeIntegral<int>(), provider.ConsumeIntegral<int>());
    std::shared_ptr<BluetoothDevice> deviceA = remoteProps->FindRemoteDevice(addrA);
    deviceA->SetLinkKeyType(provider.ConsumeBool() ? 1 : PAIR_INVALID_LINK_KEY_TYPE);
    remoteProps->DeleteLinkKey(deviceA);

    // pairing whitelist without its timer
    g_batterySink = g_batterySink + (remoteProps->CheckPairWhiteList(addrA) ? 1 : 0);
    remoteProps->RemovePairWhiteList(addrA);
    remoteProps->WhiltListCallTimeOut(addrA);

    // battery info slots
    BatteryDetailInfo detail;
    detail.batteryObtainType_ = BATTERY_OBTAIN_TYPE_ECHO;
    detail.batteryInfo_.batteryLevel_ = SAMPLE_BATTERY_LEVEL;
    remoteProps->SetDeviceBatteryInfo(ADDR_A, detail);
    remoteProps->SetDeviceBatteryInfo(ADDR_UNKNOWN, detail);
    BatteryDetailInfo stored;
    g_batterySink = g_batterySink +
        (remoteProps->GetDeviceBatteryInfo(ADDR_A, stored) ? stored.batteryInfo_.batteryLevel_ : -1);
    g_batterySink = g_batterySink + (remoteProps->GetDeviceBatteryInfo(ADDR_UNKNOWN, stored) ? 1 : 0);
    remoteProps->ClearDeviceBatteryInfo(ADDR_A);
    remoteProps->ClearDeviceBatteryInfo(ADDR_UNKNOWN);
}

// 属性数组分发、深拷贝与队列淘汰。
void RunPropertyDispatch(FuzzedDataProvider &provider, RemoteDeviceProperties *remoteProps)
{
    const RawAddress addrA(ADDR_A);
    // property array dispatch (direct, synchronous; PropertyDeepCopy keeps exactly len bytes per entry)
    uint8_t buf[PROPERTY_BUF_LEN] = {0};
    for (int i = 0; i < PROPERTY_FILL_LEN; i++) {
        buf[i] = provider.ConsumeIntegral<uint8_t>();
    }
    bt_property_t properties[PROPERTY_MAX_COUNT] = {};
    int count = provider.ConsumeIntegralInRange<int>(1, PROPERTY_MAX_COUNT);
    for (int i = 0; i < count; i++) {
        FillRemoteProperty(provider, properties[i], buf);
    }
    STACK::RawAddress stackA = ServiceUtil::AddrToStack(addrA);
    remoteProps->GetRemoteDevicePropsCallbackInner(stackA, count, properties);
    remoteProps->DeviceFoundInner(count, properties);
    remoteProps->DeviceFoundInner(0, nullptr);
    // PropertyDeepCopy memcpy_s()s len bytes from val whenever len > 0: never hand it a null val
    for (int i = 0; i < count; i++) {
        if (properties[i].len > 0 && properties[i].val == nullptr) {
            properties[i].val = static_cast<void *>(buf);
        }
    }
    if (properties[0].type == ::HW_BT_PROPERTY_ABS_VOLUM_KEY) {
        // the only synchronous shape of the public callback
        remoteProps->GetRemoteDevicePropsCallBack(BT_STATUS_SUCCESS, &stackA, count, properties);
    } else {
        remoteProps->GetRemoteDevicePropsCallBack(static_cast<bt_status_t>(1), &stackA, count, properties);
    }
    remoteProps->GetRemoteDevicePropsCallBack(BT_STATUS_SUCCESS, nullptr, count, properties);
    bt_property_t *copy = remoteProps->PropertyDeepCopy(count, properties);
    free(copy);
    copy = remoteProps->PropertyDeepCopy(0, nullptr);
    free(copy);

    // more than MAX_DEVICE_QUEUE_SIZE fresh devices: exercises the queue eviction branch
    for (int i = 0; i < DEVICE_QUEUE_EVICTION_COUNT; i++) {
        char suffix[SUFFIX_LEN] = {0};
        if (sprintf_s(suffix, sizeof(suffix), "%02X", i & BYTE_MASK) != -1) {
            remoteProps->FindRemoteDevice(RawAddress(std::string("EE:00:00:00:00:") + suffix));
        }
    }
}

void TestRemoteDeviceProperties(FuzzedDataProvider &provider, RemoteDeviceProperties *remoteProps)
{
    RunRemoteGetters(remoteProps);
    RunRemoteSetters(provider, remoteProps);
    RunPropertyDispatch(provider, remoteProps);
}
}

    bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
    {
        BluetoothDeviceBatteryManager* batteryManager = BluetoothDeviceBatteryManager::GetInstance();
        RemoteDeviceProperties* remoteProps = RemoteDeviceProperties::GetInstance();
        remoteProps->FindRemoteDevice(RawAddress(ADDR_A));
        remoteProps->FindRemoteDevice(RawAddress(ADDR_B));
        FuzzedDataProvider provider(data, size);
        TestBatteryManager(provider, batteryManager);
        TestRemoteDeviceProperties(provider, remoteProps);
        remoteProps->FreeMemory();
        HILOGI("OnRemoteRequest success");
        return true;
    }
}  // namespace bluetooth
}  // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (data == nullptr || size == 0) {
        HILOGI("invalid data");
        return 0;
    }
    /* Run your code on data */
    PermissionManager::SetAllGranted();
    OHOS::bluetooth::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}
