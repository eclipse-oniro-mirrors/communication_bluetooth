/**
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

#ifndef C_ADAPTER_FUZZ_UTILS_H
#define C_ADAPTER_FUZZ_UTILS_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

#include "fuzzer/FuzzedDataProvider.h"
#include "ohos_bt_def.h"
#include "ohos_bt_gap.h"
#include "ohos_bt_gatt.h"
#include "ohos_bt_gatt_client.h"
#include "ohos_bt_gatt_server.h"
#include "ohos_bt_socket.h"
#include "ohos_bt_spp.h"

namespace OHOS {
namespace Bluetooth {
namespace CAdapterFuzz {

// A shorter input cannot drive any API with a meaningful payload.
constexpr size_t MIN_INPUT_LEN = 8;
constexpr size_t UUID_STRING_LEN = 36;
constexpr size_t UUID_STRING_SIZE = UUID_STRING_LEN + 1;
constexpr size_t UUID_BYTE_COUNT = 16;
constexpr size_t BD_ADDR_LEN = 6;
constexpr size_t ADDR_STRING_LEN = 18;
// Table of UUID strings accepted by IsValidUuid (36 chars, dashes at 8/13/18/23).
constexpr size_t UUID_POOL_SIZE = 4;
// Bounds shared by the drivers.
constexpr int MAX_BLE_ADV_NUM = 7;
constexpr int MAX_GATT_APPLICATION = 10;
constexpr int MAX_GATT_SERVICE = 10;
constexpr int MAX_ADV_DATA_LEN = 512;
constexpr int MAX_FILTER_COUNT = 3;
constexpr int MAX_ACTIVE_DEVICE_COUNT = 3;
constexpr int MAX_SCAN_DATA_LEN = 64;
constexpr int FILTER_NAME_LEN = 8;
constexpr int MAX_CHARACTERISTIC_VALUE_LEN = 64;
constexpr int MAX_SCAN_UUID_LEN = UUID_STRING_SIZE;
constexpr int MAX_DURATION = 0xFFFF;
constexpr int MAX_INTERVAL = 0xFFFF;
constexpr int MAX_CHANNEL_MAP = 0x07;
constexpr int INVALID_UUID_LEN_SHORT = 2;
// Scan filter field lengths; every length stays inside the matching storage array.
constexpr uint32_t SCAN_DATA_LEN = 8;

// Callback structures live for the whole process: c_adapter keeps raw pointers to them
// (BleGattRegisterCallbacks/BleGattsRegisterCallbacks/GapRegisterCallbacks) and only the
// scan callback has a matching deregister API.
BtGattCallbacks &GattCallbacks();
BtGattServerCallbacks &ServerCallbacks();
BtGattClientCallbacks &ClientCallbacks();
BtGapCallBacks &GapCallbacks();
BtSocketConnectionCallback &SocketCallbacks();
BleScanCallbacks &ScanCallbacks();

// Best effort stack bring-up, mirroring test/unittest/gatt_c/gatt_c_test.cpp. A fuzz
// process without the bluetooth system ability simply keeps the radio off and the drivers
// then cover the NOT_READY paths.
void Initialize(bool enableRadio);
void RegisterAllCallbacks();
void UnregisterAllCallbacks();
int32_t CurrentScannerId();
int32_t LastRegisteredServerId();
void SetPartialAdvIdReport(bool partial);
void ExerciseAdvHelpersOnce();
void ClearAdvState();
void StopAdvIds(const int32_t *ids, int32_t count);

std::string MakeUuidString(FuzzedDataProvider &provider);
std::string MakeInvalidUuidString(FuzzedDataProvider &provider);
BtUuid MakeBtUuid(std::string &storage);
BdAddr MakeBdAddr(FuzzedDataProvider &provider);
BdAddr MakeRpaAddr(FuzzedDataProvider &provider);
void FillAdvParams(FuzzedDataProvider &provider, BleAdvParams &params);
void FillRawData(FuzzedDataProvider &provider, StartAdvRawData &rawData,
    std::array<uint8_t, MAX_ADV_DATA_LEN> &advStorage, std::array<uint8_t, MAX_ADV_DATA_LEN> &rspStorage);
void FillScanConfigs(FuzzedDataProvider &provider, BleScanConfigs &configs);

// Storage for one BleScanNativeFilter array. Pointers inside the filters reference members
// of this object, so it must outlive the API call.
struct ScanFilterStorage {
    std::array<BleScanNativeFilter, MAX_FILTER_COUNT> filters {};
    std::array<std::array<unsigned char, MAX_SCAN_UUID_LEN>, MAX_FILTER_COUNT> serviceUuids {};
    std::array<std::array<unsigned char, MAX_SCAN_UUID_LEN>, MAX_FILTER_COUNT> serviceUuidMasks {};
    std::array<std::array<unsigned char, MAX_SCAN_DATA_LEN>, MAX_FILTER_COUNT> serviceDatas {};
    std::array<std::array<unsigned char, MAX_SCAN_DATA_LEN>, MAX_FILTER_COUNT> serviceDataMasks {};
    std::array<std::array<unsigned char, MAX_SCAN_DATA_LEN>, MAX_FILTER_COUNT> manufactureDatas {};
    std::array<std::array<unsigned char, MAX_SCAN_DATA_LEN>, MAX_FILTER_COUNT> manufactureDataMasks {};
    std::array<std::array<char, ADDR_STRING_LEN>, MAX_FILTER_COUNT> addresses {};
    std::array<char, FILTER_NAME_LEN> name {};
    uint32_t count = 0;
};

void FillScanFilters(FuzzedDataProvider &provider, ScanFilterStorage &storage);

// Storage for BtLpDeviceParam and everything its pointers reference.
struct LpParamStorage {
    BleScanConfigs scanConfig {};
    ScanFilterStorage filters {};
    std::array<BtActiveDeviceInfo, MAX_ACTIVE_DEVICE_COUNT> activeDevices {};
    std::array<uint8_t, MAX_ADV_DATA_LEN> advData {};
    std::array<uint8_t, MAX_ADV_DATA_LEN> rspData {};
    std::array<char, UUID_STRING_SIZE> uuidText {};
    BtLpDeviceParam param {};
    uint32_t activeDeviceCount = 0;
};

void FillLpParam(FuzzedDataProvider &provider, LpParamStorage &storage);

}  // namespace CAdapterFuzz
}  // namespace Bluetooth
}  // namespace OHOS

#endif  // C_ADAPTER_FUZZ_UTILS_H
