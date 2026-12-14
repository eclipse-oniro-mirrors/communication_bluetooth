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

#ifndef TEST_UNITTEST_COMMON_MOCK_FAKE_BT_INTERFACE_H
#define TEST_UNITTEST_COMMON_MOCK_FAKE_BT_INTERFACE_H

#include <cstdint>
#include <map>
#include <string>

#include "hardware/bluetooth.h"

namespace OHOS {
namespace Bluetooth {
namespace Test {

/**
 * Reusable fake of the stack entry vtable (bt_interface_t).
 *
 * Product code reaches the stack through
 * AdapterManager::GetInstance()->getBluetoothInterface(), and reaches profiles
 * through that vtable's get_profile_interface(). A test installs this fake,
 * registers the profile fakes it needs, and can capture the callbacks product
 * code registers during init() so the test can drive "peer" events itself.
 *
 * Call Install() before product code is expected to read the vtable: until the
 * fake is installed the thunks return failures instead of capturing callbacks.
 * Every vtable slot is bound to a benign default, so product code that walks an
 * un-customised slot does not crash on a null function pointer.
 *
 * Only one fake can be active per process: the C thunks look the instance up
 * through a process-wide pointer. Uninstall() only clears the slot when the
 * fake still owns it, and Call Reset() between test cases.
 */
class FakeBtInterface {
public:
    FakeBtInterface();
    ~FakeBtInterface();

    FakeBtInterface(const FakeBtInterface &) = delete;
    FakeBtInterface &operator=(const FakeBtInterface &) = delete;

    /** The vtable handed to product code. Never null. */
    bt_interface_t *Get();

    /** Register the pointer returned for a profile id such as BT_PROFILE_HANDSFREE_ID. */
    void SetProfileInterface(const std::string &profileId, const void *profileInterface);
    void ClearProfileInterfaces();

    void SetInitResult(int result);
    void SetEnableResult(int result);
    void SetDisableResult(int result);

    /** Callbacks product code passed to init(); null until init() is called. */
    bt_callbacks_t *GetCallbacks() const;
    int InitCalls() const;
    int EnableCalls() const;
    int DisableCalls() const;

    /** Install into AdapterManager. Must be paired with Uninstall(). */
    void Install();
    void Uninstall();
    bool IsInstalled() const;

    /** Clear captured state and results, keep registered profile interfaces. */
    void Reset();

private:
    static FakeBtInterface *current_;

    static int InitThunk(bt_callbacks_t *callbacks, bool guestMode, bool isCommonCriteriaMode,
                         int configCompareResult, const char **initFlags, bool isAtv);
    static int EnableThunk();
    static int DisableThunk();
    static void CleanupThunk();
    static int GetAdapterPropertiesThunk();
    static int GetAdapterPropertyThunk(bt_property_type_t type);
    static int SetAdapterPropertyThunk(const bt_property_t *property);
    static const void *GetProfileInterfaceThunk(const char *profileId);
    static int SetOsCalloutsThunk(bt_os_callouts_t *callouts);
    static void CleanupProfilesThunk();

    void BindThunks();
    void BindCoreThunks();
    void BindAdapterThunks();
    void BindRemoteThunks();

    bt_interface_t interface_ {};
    bt_callbacks_t *callbacks_ = nullptr;
    std::map<std::string, const void *> profiles_;
    int initResult_ = BT_STATUS_SUCCESS;
    int enableResult_ = BT_STATUS_SUCCESS;
    int disableResult_ = BT_STATUS_SUCCESS;
    int initCalls_ = 0;
    int enableCalls_ = 0;
    int disableCalls_ = 0;
    bool installed_ = false;
};

}  // namespace Test
}  // namespace Bluetooth
}  // namespace OHOS

#endif  // TEST_UNITTEST_COMMON_MOCK_FAKE_BT_INTERFACE_H
