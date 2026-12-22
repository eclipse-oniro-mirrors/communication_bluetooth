/*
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

#ifndef BLUETOOTH_TEST_PARCEL_FAILURE_INJECTION_H
#define BLUETOOTH_TEST_PARCEL_FAILURE_INJECTION_H

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <vector>

#include <gtest/gtest.h>

#include "parcel.h"

namespace OHOS {
namespace Bluetooth {
namespace ParcelFailureInjection {

// A Parcel starts with a 64-byte buffer and doubles the capacity until it reaches 4 KiB. Keeping
// the budget a power of two lets a prefilled parcel run exactly up to that budget, so the next
// write that needs more capacity is rejected by the allocator.
constexpr size_t MIN_WRITE_BUDGET = 64;
constexpr size_t MAX_WRITE_BUDGET = 4096;

class BudgetAllocator : public Allocator {
public:
    explicit BudgetAllocator(size_t budget) : budget_(budget) {}
    ~BudgetAllocator() override = default;

    void *Alloc(size_t size) override
    {
        return std::malloc(size);
    }

    void *Realloc(void *data, size_t newSize) override
    {
        if (newSize > budget_) {
            return nullptr;
        }
        return std::realloc(data, newSize);
    }

    void Dealloc(void *data) override
    {
        std::free(data);
    }

private:
    size_t budget_;
};

// Walks Marshalling() through every write guard: the parcel is prefilled with 1..budget-1 bytes
// under a fixed capacity budget, so each field in turn becomes the first one that cannot fit.
template <typename T>
void ExpectWriteFailureArms(T &target)
{
    Parcel fullParcel;
    ASSERT_TRUE(target.Marshalling(fullParcel));
    const size_t totalSize = fullParcel.GetDataSize();
    ASSERT_GT(totalSize, 0U);
    ASSERT_LT(totalSize, MAX_WRITE_BUDGET);
    size_t budget = MIN_WRITE_BUDGET;
    while (budget < totalSize) {
        budget <<= 1;
    }
    std::vector<uint8_t> prefix(budget, 0);
    for (size_t prefill = 1; prefill < budget; ++prefill) {
        Parcel parcel(new BudgetAllocator(budget));
        ASSERT_TRUE(parcel.WriteUnpadBuffer(prefix.data(), prefill));
        const size_t written = parcel.GetWritePosition();
        const bool marshalled = target.Marshalling(parcel);
        if (written + totalSize <= budget) {
            EXPECT_TRUE(marshalled) << "prefill " << prefill << ", budget " << budget;
        } else {
            EXPECT_FALSE(marshalled) << "prefill " << prefill << ", budget " << budget;
        }
    }
}

// Walks Unmarshalling() through every read guard: a full marshalled buffer is truncated to every
// length below its size, and each truncated parcel must be rejected. A parser may still accept a
// parcel whose last few bytes are only padding (SkipBytes tolerates it), so the caller can pass
// the number of trailing bytes that are allowed to be dropped; parsers with a lenient last field
// (for example a string vector that reads missing entries as empty) pass that field's size.
template <typename T>
void ExpectReadFailureArms(T &target, size_t lenientTailBytes = 0)
{
    Parcel fullParcel;
    ASSERT_TRUE(target.Marshalling(fullParcel));
    const size_t totalSize = fullParcel.GetDataSize();
    ASSERT_GT(totalSize, 0U);
    const size_t strictLimit = lenientTailBytes < totalSize ? totalSize - lenientTailBytes : 0;
    const uint8_t *rawData = reinterpret_cast<const uint8_t *>(fullParcel.GetData());
    ASSERT_NE(rawData, nullptr);
    for (size_t length = 0; length < totalSize; ++length) {
        Parcel truncatedParcel;
        if (length > 0) {
            ASSERT_TRUE(truncatedParcel.WriteBuffer(rawData, length));
            ASSERT_TRUE(truncatedParcel.SetDataSize(length));
        }
        std::unique_ptr<T> restored(T::Unmarshalling(truncatedParcel));
        if (length < strictLimit) {
            EXPECT_EQ(restored.get(), nullptr) << "truncated length " << length << " of " << totalSize;
        }
    }
}

// Runs both failure sweeps; suits classes whose only failure guards are parcel read/write calls.
template <typename T>
void ExpectParcelFailureArms(T &target)
{
    ExpectWriteFailureArms(target);
    ExpectReadFailureArms(target);
}

template <typename T>
void ExpectUnmarshallingRejected(Parcel &parcel)
{
    std::unique_ptr<T> restored(T::Unmarshalling(parcel));
    EXPECT_EQ(restored.get(), nullptr);
}

}  // namespace ParcelFailureInjection
}  // namespace Bluetooth
}  // namespace OHOS

#endif  // BLUETOOTH_TEST_PARCEL_FAILURE_INJECTION_H
