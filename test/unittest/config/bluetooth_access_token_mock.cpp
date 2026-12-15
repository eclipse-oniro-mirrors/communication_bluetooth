/*
 * Copyright (c) 2024 Huawei Device Co., Ltd. All rights reserved.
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
#include "bluetooth_access_token_mock.h"

#include <dirent.h>

#include <algorithm>
#include <string>
#include <vector>

#include "accesstoken_kit.h"
#include "nativetoken_kit.h"
#include "token_setproc.h"

__attribute__((weak)) int GetFfrtQueueId(void)
{
    return -1;
}

namespace OHOS {
namespace Bluetooth {
namespace {
// The bluetooth service only grants ACCESS_BLUETOOTH (a user_grant permission) to a
// caller whose token carries it; the synthetic native token below has no HAP permission
// record, so on images whose access-token service still enforces the user_grant rule the
// native caller is rejected. Act as an installed system HAP that already holds the Bluetooth
// permissions; otherwise keep the native token behaviour.
constexpr const char *HAP_BUNDLE_CANDIDATES[] = {
    "com.ohos.bluetooth",
    "com.ohos.settings",
};
constexpr const char *HAP_BUNDLE_ROOT = "/data/app/el1/bundle/public";
constexpr const char *HAP_SETTINGS_SUFFIX = ".settings";
constexpr int32_t HAP_USER_ID = 100;
constexpr int32_t HAP_INST_INDEX = 0;

// The settings HAP is a system app whose Bluetooth permissions are granted on commercial
// images; find it by its installed bundle directory instead of hard-coding a vendor name.
std::vector<std::string> CollectHapBundles()
{
    std::vector<std::string> bundles;
    const std::string suffix = HAP_SETTINGS_SUFFIX;
    DIR *dir = opendir(HAP_BUNDLE_ROOT);
    if (dir != nullptr) {
        struct dirent *entry = nullptr;
        while ((entry = readdir(dir)) != nullptr) {
            std::string name = entry->d_name;
            if (name.size() > suffix.size() &&
                name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0) {
                bundles.emplace_back(name);
            }
        }
        closedir(dir);
        dir = nullptr;
    }
    std::sort(bundles.begin(), bundles.end());
    for (const auto *bundle : HAP_BUNDLE_CANDIDATES) {
        bundles.emplace_back(bundle);
    }
    return bundles;
}
} // namespace

void BluetoothAccessTokenMock::SetHapTokenInfo()
{
    // The HAP token lookup is only allowed for privileged (root) callers, so establish the
    // native token first; it is also the fallback when no suitable HAP token exists.
    // The installed settings HAP is preferred because it is a system app whose Bluetooth
    // permissions are granted; the common bundle names cover images that keep the standard
    // settings bundle. The service-side permission check is authoritative, so do not
    // pre-filter candidates with a client-side VerifyAccessToken query.
    SetNativeTokenInfo();
    for (const auto &bundle : CollectHapBundles()) {
        auto tokenIdEx = Security::AccessToken::AccessTokenKit::GetHapTokenIDEx(
            HAP_USER_ID, bundle.c_str(), HAP_INST_INDEX);
        if (tokenIdEx.tokenIdExStruct.tokenID == 0) {
            continue;
        }
        // Use the full token id (including tokenAttr), so TokenIdKit::IsSystemAppByFullTokenID()
        // recognises a system HAP on the service side.
        SetSelfTokenID(tokenIdEx.tokenIDEx);
        return;
    }
}

void BluetoothAccessTokenMock::SetNativeTokenInfo()
{
    constexpr int permissionNum = 3;
    const char *perms[permissionNum] = {
        "ohos.permission.MANAGE_BLUETOOTH",
        "ohos.permission.ACCESS_BLUETOOTH",
        "ohos.permission.GET_BLUETOOTH_LOCAL_MAC"
    };
    NativeTokenInfoParams infoInstance = {
        .dcapsNum = 0,
        .permsNum = permissionNum,
        .aclsNum = 0,
        .dcaps = nullptr,
        .perms = perms,
        .acls = nullptr,
        .processName = "bluetooth_unittest",
        .aplStr = "system_basic",
    };
    uint64_t tokenId = GetAccessTokenId(&infoInstance);
    SetSelfTokenID(tokenId);
    Security::AccessToken::AccessTokenKit::ReloadNativeTokenInfo();
}
} // namespace OHOS
} // namespace bluetooth
