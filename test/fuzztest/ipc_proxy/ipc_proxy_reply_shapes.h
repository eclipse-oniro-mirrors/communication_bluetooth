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


#ifndef TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_H
#define TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_H

#include "ipc_proxy_reply_shapes_types.h"
#include "ipc_proxy_reply_shapes_part1.h"
#include "ipc_proxy_reply_shapes_part2.h"
#include "ipc_proxy_reply_shapes_part3.h"
#include "ipc_proxy_reply_shapes_part4.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {
struct ReplyTablePart {
    const ReplyEntry *entries;
    size_t size;
};

inline constexpr ReplyTablePart IPC_REPLY_TABLE_PARTS[] = {
    {IPC_REPLY_TABLE_PART1, IPC_REPLY_TABLE_PART1_SIZE},
    {IPC_REPLY_TABLE_PART2, IPC_REPLY_TABLE_PART2_SIZE},
    {IPC_REPLY_TABLE_PART3, IPC_REPLY_TABLE_PART3_SIZE},
    {IPC_REPLY_TABLE_PART4, IPC_REPLY_TABLE_PART4_SIZE},
};
inline constexpr size_t IPC_REPLY_TABLE_PARTS_COUNT =
    sizeof(IPC_REPLY_TABLE_PARTS) / sizeof(IPC_REPLY_TABLE_PARTS[0]);
} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS

#endif // TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_REPLY_SHAPES_H
