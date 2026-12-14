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

#ifndef TEST_UNITTEST_COMMON_MOCK_FAKE_HWIF_INTERFACE_H
#define TEST_UNITTEST_COMMON_MOCK_FAKE_HWIF_INTERFACE_H

#include "bluetooth_hw_interface.h"
#include "hw_bt_hwif.h"

namespace OHOS {
namespace Bluetooth {
namespace Test {

/**
 * Factory for a bthwif_interface_t table whose fields the test fills in.
 *
 * Product code reads the HDI table through
 * BluetoothHwInterface::GetInstance()->GetBtHwInterface(); the table is usually
 * filled by the vendor library. The fake starts from a zeroed table with only
 * `size` and `Init` bound, so entries the test does not override stay null
 * instead of exposing whatever the device firmware installed.
 */
class FakeHwInterface {
public:
    FakeHwInterface()
    {
        table_.size = sizeof(bthwif_interface_t);
        table_.Init = &FakeHwInterface::InitThunk;
        Current() = this;
    }

    ~FakeHwInterface()
    {
        if (installed_) {
            Uninstall();
        }
    }

    FakeHwInterface(const FakeHwInterface &) = delete;
    FakeHwInterface &operator=(const FakeHwInterface &) = delete;

    bthwif_interface_t *Get()
    {
        return &table_;
    }

    void Install()
    {
        Current() = this;
        ::OHOS::bluetooth::BluetoothHwInterface::GetInstance()->SetBtHwInterface(&table_);
        installed_ = true;
    }

    void Uninstall()
    {
        auto hw = ::OHOS::bluetooth::BluetoothHwInterface::GetInstance();
        if (hw->GetBtHwInterface() == &table_) {
            hw->SetBtHwInterface(nullptr);
        }
        if (Current() == this) {
            Current() = nullptr;
        }
        installed_ = false;
    }

    void Reset()
    {
        table_ = bthwif_interface_t {};
        table_.size = sizeof(bthwif_interface_t);
        table_.Init = &FakeHwInterface::InitThunk;
        initCalls_ = 0;
    }

    bool IsInstalled() const
    {
        return installed_;
    }

    int InitCalls() const
    {
        return initCalls_;
    }

private:
    static FakeHwInterface *&Current()
    {
        static FakeHwInterface *current = nullptr;
        return current;
    }

    static bt_status_t InitThunk(BthwifCallbacks *callbacks)
    {
        if (Current() != nullptr) {
            Current()->initCalls_++;
        }
        return BT_STATUS_SUCCESS;
    }

    bthwif_interface_t table_ {};
    int initCalls_ = 0;
    bool installed_ = false;
};

}  // namespace Test
}  // namespace Bluetooth
}  // namespace OHOS

#endif  // TEST_UNITTEST_COMMON_MOCK_FAKE_HWIF_INTERFACE_H
