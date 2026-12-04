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
#include "parselatencyconfig_fuzzer.h"
#include "permission_manager.h"
#include "../../bt_utils/fuzztest_utils.h"
#include "av_sync_manager.h"
#include "av_sync_common.h"
#include "bluetooth_log.h"
#include "bluetooth_hw_interface.h"
#include "cJSON.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "remote_device_properties.h"

#include <cstdint>
#include <memory>
#include <string>

using namespace std;
using namespace OHOS::Bluetooth;
namespace OHOS {
namespace {
// PR-4 CAV-002: the latency config JSON is built from the fuzz input instead of being a fixed shape.
// Tag names come from av_sync_common.h so the driver never hard-codes the product's schema.
constexpr int LATENCY_MAX_ITEMS = 6;
constexpr uint8_t LATENCY_KEY_COUNT = 3;
constexpr int32_t LATENCY_UNDERFLOW = -100;
constexpr uint8_t KEY_VALUE_MODE_COUNT = 3;
constexpr uint8_t KEY_VALUE_MAX_LEN = 16;
constexpr uint8_t SHORT_NAME_MAX_LEN = 8;
constexpr uint8_t LATENCY_KEY_NEW_MODEL_INDEX = 2;
// CreateLatencyJson 的 5 种根形状：对象 / 空数组 / 缺 latency_base / 空 latency_base / 正常列表。
enum JsonShape {
    SHAPE_OBJECT = 0,
    SHAPE_EMPTY_ARRAY,
    SHAPE_NO_LATENCY_BASE,
    SHAPE_EMPTY_BASE,
    SHAPE_NORMAL,
    SHAPE_COUNT,
};
const char * const LATENCY_KEY_TAGS[LATENCY_KEY_COUNT] = {
    bluetooth::TAG_DEVICE_NAME, bluetooth::TAG_MODEL_ID, bluetooth::TAG_NEW_MODEL_ID
};
volatile int32_t g_latencySink = 0;

int32_t PickLatency(FuzzedDataProvider &provider)
{
    static const int32_t choices[] = {
        bluetooth::INVALID_LATENCY, 0, 1, bluetooth::MAX_AV_LATENCY - 1, bluetooth::MAX_AV_LATENCY,
        bluetooth::MAX_AV_LATENCY + 1, LATENCY_UNDERFLOW, INT32_MAX,
    };
    constexpr uint8_t count = sizeof(choices) / sizeof(choices[0]);
    uint8_t index = provider.ConsumeIntegralInRange<uint8_t>(0, count);
    return (index == count) ? provider.ConsumeIntegral<int32_t>() : choices[index];
}

std::string PickKeyValue(FuzzedDataProvider &provider, const char *fallback)
{
    uint8_t choice = provider.ConsumeIntegralInRange<uint8_t>(0, KEY_VALUE_MODE_COUNT);
    if (choice == 0) {
        return "";
    }
    if (choice == 1) {
        return "testName";
    }
    if (choice == LATENCY_KEY_NEW_MODEL_INDEX) {
        return fallback;
    }
    uint8_t length = provider.ConsumeIntegralInRange<uint8_t>(1, KEY_VALUE_MAX_LEN);
    std::string value;
    for (uint8_t i = 0; i < length; i++) {
        value.push_back(static_cast<char>(provider.ConsumeIntegral<uint8_t>()));
    }
    return value;
}

// Shapes: object root / empty array / first element without latency_base / empty latency_base / normal list.
cJSON* CreateLatencyJson(FuzzedDataProvider &provider)
{
    uint8_t shape = provider.ConsumeIntegralInRange<uint8_t>(0, SHAPE_NORMAL);
    if (shape == SHAPE_OBJECT) {
        return cJSON_CreateObject();
    }
    cJSON* root = cJSON_CreateArray();
    if (shape == SHAPE_EMPTY_ARRAY) {
        return root;
    }
    cJSON* baseJson = cJSON_CreateObject();
    cJSON_AddItemToArray(root, baseJson);
    if (shape == SHAPE_NO_LATENCY_BASE) {
        return root;
    }
    cJSON* baseListJson = cJSON_CreateArray();
    cJSON_AddItemToObject(baseJson, bluetooth::TAG_LATENCY_BASE, baseListJson);
    if (shape == SHAPE_EMPTY_BASE) {
        return root;
    }
    int itemCount = provider.ConsumeIntegralInRange<int>(0, LATENCY_MAX_ITEMS);
    for (int i = 0; i < itemCount; i++) {
        cJSON* item = cJSON_CreateObject();
        uint8_t keyMask = provider.ConsumeIntegralInRange<uint8_t>(0, (1 << LATENCY_KEY_COUNT) - 1);
        int32_t latency = PickLatency(provider);
        bool latencyMissing = provider.ConsumeBool();
        bool latencyAsString = provider.ConsumeBool();
        for (uint8_t key = 0; key < LATENCY_KEY_COUNT; key++) {
            if ((keyMask & (1 << key)) == 0) {
                continue;
            }
            std::string value = PickKeyValue(provider, (key == LATENCY_KEY_NEW_MODEL_INDEX) ? "5678" : "1234");
            cJSON_AddStringToObject(item, LATENCY_KEY_TAGS[key], value.c_str());
        }
        if (!latencyMissing) {
            if (latencyAsString) {
                cJSON_AddStringToObject(item, bluetooth::TAG_LATENCY_MS, to_string(latency).c_str());
            } else {
                cJSON_AddNumberToObject(item, bluetooth::TAG_LATENCY_MS, latency);
            }
        }
        cJSON_AddItemToArray(baseListJson, item);
    }
    return root;
}

std::string BuildShortName(FuzzedDataProvider &provider)
{
    uint8_t length = provider.ConsumeIntegralInRange<uint8_t>(1, SHORT_NAME_MAX_LEN);
    std::string name;
    for (uint8_t i = 0; i < length; i++) {
        name.push_back(static_cast<char>(provider.ConsumeIntegralInRange<uint8_t>('A', 'Z')));
    }
    return name;
}
}

// ParseLatencyConfig + hiecho 延迟的保存/查询/更新/清理（两个地址）。
void RunLatencyConfigPaths(FuzzedDataProvider &provider, bluetooth::AvSyncManager &avSyncManager,
    int32_t avLatency)
{
    cJSON* jsonVal = CreateLatencyJson(provider);
    g_latencySink = g_latencySink + (avSyncManager.ParseLatencyConfig(jsonVal) ? 1 : 0);
    cJSON_Delete(jsonVal);

    std::string addr = "11:22:33:44:55:66";
    bluetooth::RawAddress rawAddr(addr);
    avSyncManager.SaveHiechoAvLatency(rawAddr, avLatency);
    g_latencySink = g_latencySink + (avSyncManager.GetAvSyncLatency(rawAddr));
    avSyncManager.UpdateBtAudioLatency(rawAddr);
    avSyncManager.ClearLatencyInfoByAddr(rawAddr);
    avSyncManager.ClearLatencyInfo();

    std::string addr2 = "AA:BB:CC:DD:EE:FF";
    bluetooth::RawAddress rawAddr2(addr2);
    avSyncManager.SaveHiechoAvLatency(rawAddr2, avLatency);
    g_latencySink = g_latencySink + (avSyncManager.GetAvSyncLatency(rawAddr2));
    avSyncManager.UpdateBtAudioLatency(rawAddr2);
    avSyncManager.ClearLatencyInfoByAddr(rawAddr2);
}

// 三个 Add*/Get* 组合与设备名查找。Only a device whose name is stored in the config is passed to
// GetLatencyBase: a miss would run into the classicAdapter lookup, which constructs AdapterManager.
void RunConfigInfoPairs(FuzzedDataProvider &provider, bluetooth::AvSyncManager &avSyncManager,
    const bluetooth::RawAddress &rawAddr, int32_t avLatency)
{
    std::string hitName = BuildShortName(provider);
    std::string missName = hitName + "X";  // never equal to hitName
    std::string modelId = BuildShortName(provider);
    std::string newModelId = BuildShortName(provider);
    bluetooth::AvSyncConfigInfo &configInfo = avSyncManager.avSyncConfigInfo_;
    configInfo.AddLatencyBaseByDeviceName("", avLatency);
    configInfo.AddLatencyBaseByDeviceName(hitName, bluetooth::INVALID_LATENCY);
    configInfo.AddLatencyBaseByDeviceName(hitName, avLatency);
    configInfo.AddLatencyBaseByModelId("", avLatency);
    configInfo.AddLatencyBaseByModelId(modelId, avLatency);
    configInfo.AddLatencyBaseByNewModelId("", avLatency);
    configInfo.AddLatencyBaseByNewModelId(newModelId, avLatency);
    g_latencySink = g_latencySink + (configInfo.GetLatencyBaseByDeviceName(""));
    g_latencySink = g_latencySink + (configInfo.GetLatencyBaseByDeviceName(hitName));
    g_latencySink = g_latencySink + (configInfo.GetLatencyBaseByDeviceName(missName));
    g_latencySink = g_latencySink + (configInfo.GetLatencyBaseByModelId(""));
    g_latencySink = g_latencySink + (configInfo.GetLatencyBaseByModelId(modelId));
    g_latencySink = g_latencySink + (configInfo.GetLatencyBaseByModelId(missName));
    g_latencySink = g_latencySink + (configInfo.GetLatencyBaseByNewModelId(""));
    g_latencySink = g_latencySink + (configInfo.GetLatencyBaseByNewModelId(newModelId));
    g_latencySink = g_latencySink + (configInfo.GetLatencyBaseByNewModelId(missName));

    bluetooth::RemoteDeviceProperties *remoteProps = bluetooth::RemoteDeviceProperties::GetInstance();
    std::shared_ptr<bluetooth::BluetoothDevice> hitDevice = remoteProps->FindRemoteDevice(rawAddr);
    hitDevice->SetRemoteName(hitName);
    // hiecho entry cleared: config lookup
    g_latencySink = g_latencySink + (avSyncManager.GetAvSyncLatency(rawAddr));
    g_latencySink = g_latencySink + (configInfo.GetLatencyBase(rawAddr));
    remoteProps->FreeMemory();
}

bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
{
    HILOGI("start");
    if ((data == nullptr) || (size < FUZZ_DATA_LEN)) {
        return false;
    }
    FuzzedDataProvider provider(data, size);
    std::shared_ptr<bluetooth::AvSyncManager> avSyncManager = std::make_shared<bluetooth::AvSyncManager>();
    bluetooth::RawAddress rawAddr("11:22:33:44:55:66");
    // The value is never INVALID_LATENCY: a -1 entry would make GetAvSyncLatency fall through to the
    // config lookup and construct AdapterManager, whose SatelliteManager::Init reads the real
    // bt_satellite_control.xml preference file.
    int32_t avLatency = provider.ConsumeIntegral<int32_t>();
    if (avLatency == bluetooth::INVALID_LATENCY) {
        avLatency = bluetooth::DEFAULT_AV_LATENCY;
    }
    RunLatencyConfigPaths(provider, *avSyncManager, avLatency);
    RunConfigInfoPairs(provider, *avSyncManager, rawAddr, avLatency);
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
