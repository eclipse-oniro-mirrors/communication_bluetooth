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

#ifndef GATT_SYNC_RESULT_H
#define GATT_SYNC_RESULT_H

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>

#include "gatt_data.h"

namespace OHOS {
namespace bluetooth {
// Caches the completion state and GATT status reported by one stack callback, so the
// caller thread can wait for the callback and read its result.
class GattSyncResult {
public:
    void Complete(int status)
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            status_ = status;
            done_ = true;
        }
        cv_.notify_one();
    }

    bool WaitDone(uint32_t timeoutMs)
    {
        std::unique_lock<std::mutex> lock(mutex_);
        return cv_.wait_for(lock, std::chrono::milliseconds(timeoutMs), [this] { return done_; });
    }

    int GetStatus() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return status_;
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    bool done_ = false;
    int status_ = GATT_SUCCESS;
};
}  // namespace bluetooth
}  // namespace OHOS

#endif  // GATT_SYNC_RESULT_H
