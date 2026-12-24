/*
 * Copyright (C) 2024 Huawei Device Co., Ltd.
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

#ifndef BT_HICOLLIE_ADAPTER_H
#define BT_HICOLLIE_ADAPTER_H

#include "xcollie/xcollie.h"
#include "xcollie/xcollie_define.h"

namespace OHOS {
namespace Bluetooth {
class BtHicollieAdapter {
public:
    static constexpr uint32_t TIMEOUT_SECOND_DEFAULT = 30;

    BtHicollieAdapter(const std::string &name, uint32_t timeout = TIMEOUT_SECOND_DEFAULT,
        uint32_t flags = HiviewDFX::XCOLLIE_FLAG_LOG | HiviewDFX::XCOLLIE_FLAG_RECOVERY)
    {
        timerId_ = HiviewDFX::XCollie::GetInstance().SetTimer(name, timeout, nullptr, nullptr, flags);
    }

    ~BtHicollieAdapter()
    {
        HiviewDFX::XCollie::GetInstance().CancelTimer(timerId_);
    }

private:
    int timerId_;
};
}  // namespace Bluetooth
}  // namespace OHOS
#endif  // BT_HICOLLIE_ADAPTER_H
