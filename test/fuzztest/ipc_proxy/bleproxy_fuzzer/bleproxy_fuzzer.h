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

#ifndef TEST_FUZZTEST_IPC_PROXY_BLEPROXY_FUZZER_BLEPROXY_FUZZER_H
#define TEST_FUZZTEST_IPC_PROXY_BLEPROXY_FUZZER_BLEPROXY_FUZZER_H

#include <cstddef>
#include <cstdint>

#define FUZZ_PROJECT_NAME "bleproxy_fuzzer"

namespace OHOS {
namespace Bluetooth {
// List lengths used for every array argument: empty, single element, and the upper tier.
inline constexpr size_t BLE_FUZZ_LIST_COUNT_EMPTY = 0;
inline constexpr size_t BLE_FUZZ_LIST_COUNT_SINGLE = 1;
inline constexpr size_t BLE_FUZZ_LIST_COUNT_MAX = 3;
// Upper bounds on the blobs built from one input, so a single run stays cheap.
inline constexpr size_t BLE_FUZZ_IRK_MAX_LEN = 16;
inline constexpr size_t BLE_FUZZ_PAYLOAD_MAX_LEN = 64;
inline constexpr size_t BLE_FUZZ_ACTIVE_DEVICE_ID_MAX_LEN = 8;
inline constexpr uint16_t BLE_FUZZ_MANUFACTURER_ID = 0xFFFF;
} // namespace Bluetooth
} // namespace OHOS

#endif // TEST_FUZZTEST_IPC_PROXY_BLEPROXY_FUZZER_BLEPROXY_FUZZER_H
