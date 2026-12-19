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

#ifndef TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_FUZZ_UTILS_H
#define TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_FUZZ_UTILS_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "fuzzer/FuzzedDataProvider.h"
#include "ipc_object_stub.h"
#include "ipc_proxy_reply_shapes.h"
#include "message_parcel.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {
// Reply strategies applied to the mock remote; one strategy per code is rotated inside each input.
enum class ReplyMode : uint8_t {
    NORMAL = 0,
    EMPTY,
    TRUNCATED,
    ERRCODE,
    WRONG_ORDER,
    MODE_COUNT
};

inline constexpr size_t IPC_FUZZ_STRING_MAX_LEN = 32;
inline constexpr size_t IPC_FUZZ_PAYLOAD_MAX_LEN = 64;
inline constexpr int32_t IPC_FUZZ_ERROR_CODE = -1;

// Mock servant: answers every proxy SendRequest with a reply shaped by ipc_proxy_reply_shapes.h.
// The descriptor must be the exact one the proxy writes into the request token.
class FuzzRemoteObject : public IPCObjectStub {
public:
    FuzzRemoteObject(const std::u16string &descriptor, IpcDomain domain, uint32_t seed);
    ~FuzzRemoteObject() override = default;

    int OnRemoteRequest(
        uint32_t code, MessageParcel &data, MessageParcel &reply, MessageOption &option) override;

private:
    void WriteReply(uint32_t code, MessageParcel &reply) const;

    IpcDomain domain_;
    uint32_t seed_;
};

// Process-lifetime empty remote used where an interface argument/return needs a valid IRemoteObject.
sptr<IRemoteObject> EmptyRemoteObject();

// Parameter helpers: every value is bounded so one input cannot grow product maps without limit.
std::string ConsumeAddress(FuzzedDataProvider &provider);
std::string ConsumeShortString(FuzzedDataProvider &provider);
std::vector<uint32_t> ConsumeUint32Vector(FuzzedDataProvider &provider);

// Fills a parcel with raw fuzzed bytes so stub-side readers see short/odd payloads.
void WriteFuzzedPayload(FuzzedDataProvider &provider, MessageParcel &data);

// Drives every registered code of one product stub with the same fuzzed payload.
// StubT is the concrete product stub, so the call is devirtualized and stays CFI-clean.
template <typename StubT>
void DriveStubCodes(StubT &stub, const uint32_t *codes, size_t count, FuzzedDataProvider &provider)
{
    for (size_t i = 0; i < count; ++i) {
        MessageParcel data;
        if (!data.WriteInterfaceToken(StubT::GetDescriptor())) {
            return;
        }
        WriteFuzzedPayload(provider, data);
        MessageParcel reply;
        MessageOption option;
        stub.OnRemoteRequest(codes[i], data, reply, option);
    }
}
} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS

#endif // TEST_FUZZTEST_IPC_PROXY_IPC_PROXY_FUZZ_UTILS_H
