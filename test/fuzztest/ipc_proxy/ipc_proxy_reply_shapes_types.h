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


#ifndef TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_TYPES_H
#define TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_TYPES_H

#include <cstddef>
#include <cstdint>

#include "bluetooth_service_ipc_interface_code.h"
#include "bluetooth_service_profile_interface_code.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {
// Longest reply-read sequence found in the proxy layer; +1 keeps the END sentinel.
inline constexpr uint8_t IPC_REPLY_SHAPE_MAX_FIELDS = 4 + 1;

inline constexpr size_t IPC_DOMAIN_COUNT = 19;

// One domain per proxy that owns an IPC code namespace.
enum class IpcDomain : uint8_t {
    A2DP_SINK,
    A2DP_SRC,
    AUDIO_MANAGER,
    AVRCP_CT,
    AVRCP_TG,
    BLE_ADVERTISER,
    BLE_CENTRAL,
    GATT_CLIENT,
    GATT_SERVER,
    HFP_AG,
    HFP_HF,
    HID_DEVICE,
    HID_HOST,
    HOST,
    MAP_MSE,
    OPP,
    PAN,
    PBAP_PSE,
    SOCKET,
};

// Field kinds mirror the reply.ReadXxx calls found in frameworks/inner/ipc/src/*_proxy.cpp.
enum class ReplyField : uint8_t {
    END,
    BOOL,
    FILE_DESCRIPTOR,
    INT32,
    INT64,
    PARCEL_A2DP_CODEC_INFO,
    PARCEL_A2DP_CODEC_STATUS,
    PARCEL_A2DP_OFFLOAD_CODEC_STATUS,
    PARCEL_BATTERY_INFO,
    PARCEL_GATT_DEVICE,
    PARCEL_GATT_SERVICE,
    PARCEL_HFP_HF_CALL,
    PARCEL_OPP_TRANSFER_INFO,
    PARCEL_RAW_ADDRESS,
    PARCEL_REMOTE_DEVICE_INFO,
    REMOTE_OBJECT,
    STRING,
    UINT32,
    UINT32_VECTOR,
    UINT64,
    UINT8,
};

struct ReplyEntry {
    IpcDomain domain;
    uint32_t code;
    ReplyField fields[IPC_REPLY_SHAPE_MAX_FIELDS];
};
} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS

#endif // TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_TYPES_H
