/*
 * Copyright (C) 2026 Huawei Device Co., Ltd.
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

#ifndef LOG_TAG
#define LOG_TAG "bt_service_hci_snoop"
#endif

#include "hci_snoop_manager.h"

#include <cerrno>
#include <sys/socket.h>
#include <unistd.h>

#include "bluetooth_errorcode.h"
#include "bluetooth_log.h"
#include "common/bluetooth_hw_interface.h"
#ifdef BLUETOOTH_OS_ACCOUNT
#include "account_error_no.h"
#include "authorization_client.h"
#endif

namespace OHOS {
namespace bluetooth {
namespace {
constexpr int SNOOP_SOCKET_PAIR_SIZE = 2;
constexpr int SNOOP_APP_END_INDEX = 0;    // handed to the application over IPC
constexpr int SNOOP_STACK_END_INDEX = 1;  // retained here, a dup goes to the stack
#ifdef BLUETOOTH_OS_ACCOUNT
// Formal privilege for monitoring raw Bluetooth HCI packets.
constexpr const char *SNOOP_CAPTURE_PRIVILEGE = "ohos.privilege.monitor_raw_bluetooth_packets";
#endif
}  // namespace

HciSnoopManager *HciSnoopManager::GetInstance(void)
{
    static HciSnoopManager instance;
    return &instance;
}

HciSnoopManager::HciSnoopManager() = default;

HciSnoopManager::~HciSnoopManager() = default;

bool HciSnoopManager::EnsureStateObserverRegisteredLocked(void)
{
    if (stateObserverRegistered_) {
        return true;
    }
    IAdapterManager *adapterManager = IAdapterManager::GetInstance();
    if (adapterManager == nullptr) {
        HILOGE("adapter manager is nullptr, snoop cleanup observer not registered");
        return false;
    }
    if (!adapterManager->RegisterStateObserver(*this)) {
        HILOGE("register adapter state observer for snoop cleanup failed");
        return false;
    }
    stateObserverRegistered_ = true;
    HILOGI("adapter state observer registered for snoop cleanup");
    return true;
}

void HciSnoopManager::OnStateChange(const BTTransport transport, const BTStateID state)
{
    if (transport != BTTransport::ADAPTER_BREDR || state != BTStateID::STATE_TURN_OFF) {
        return;
    }
    HILOGI("BR/EDR turned off, release snoop capture session");
    OnAdapterDisabled();
}

void HciSnoopManager::OnBluetoothStateChanged(int state)
{
    // Cleanup is driven by OnStateChange(BREDR, STATE_TURN_OFF); this switch callback
    // duplicates that transition, so keep the interface override as a no-op.
    (void)state;
}

bool HciSnoopManager::IsCallerPrivileged(int32_t pid)
{
#ifdef BLUETOOTH_OS_ACCOUNT
    bool isAuthorized = false;
    ErrCode result = AccountSA::AuthorizationClient::GetInstance().CheckAuthorization(
        SNOOP_CAPTURE_PRIVILEGE, pid, isAuthorized);
    if (result != ERR_OK) {
        HILOGE("check snoop privilege failed, ret=%{public}d, pid=%{public}d", result, pid);
        return false;
    }
    if (!isAuthorized) {
        HILOGE("snoop privilege is not authorized, pid=%{public}d", pid);
    }
    return isAuthorized;
#else
    HILOGE("account authorization is unavailable, reject snoop capture");
    return false;
#endif
}

int32_t HciSnoopManager::StartCapture(int &appFd, int32_t ownerUid, int32_t ownerPid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!EnsureStateObserverRegisteredLocked()) {
        HILOGE("snoop cleanup observer is unavailable, reject start");
        return Bluetooth::BT_ERR_INTERNAL_ERROR;
    }
    // The stack can stop the stream on its own; do not let a stale local session
    // reject a new start with 2900020 forever.
    if (ReconcileSessionLocked()) {
        HILOGE("another snoop capture session is in progress (owner uid=%{public}d pid=%{public}d, "
            "caller uid=%{public}d pid=%{public}d)", ownerUid_, ownerPid_, ownerUid, ownerPid);
        return Bluetooth::BT_ERR_SNOOP_SESSION_IN_PROGRESS;
    }

    int fds[SNOOP_SOCKET_PAIR_SIZE] = {-1, -1};
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, fds) != 0) {
        HILOGE("socketpair failed, errno=%{public}d", errno);
        return Bluetooth::BT_ERR_INTERNAL_ERROR;
    }

    // The stack shares this process, so pass it a dup: each side owns its own fd number.
    int stackFd = dup(fds[SNOOP_STACK_END_INDEX]);
    if (stackFd < 0) {
        HILOGE("dup failed, errno=%{public}d", errno);
        close(fds[SNOOP_APP_END_INDEX]);
        close(fds[SNOOP_STACK_END_INDEX]);
        return Bluetooth::BT_ERR_INTERNAL_ERROR;
    }

    int32_t ret = BluetoothHwInterface::GetInstance()->HwStartSnoopStreamCapture(stackFd);
    if (ret != Bluetooth::BT_NO_ERROR) {
        HILOGE("stack refused the snoop stream, ret=%{public}d", ret);
        close(stackFd);
        close(fds[SNOOP_APP_END_INDEX]);
        close(fds[SNOOP_STACK_END_INDEX]);
        return Bluetooth::BT_ERR_INTERNAL_ERROR;
    }

    active_ = true;
    ownerUid_ = ownerUid;
    ownerPid_ = ownerPid;
    stackFd_ = fds[SNOOP_STACK_END_INDEX];
    appFd = fds[SNOOP_APP_END_INDEX];
    HILOGI("snoop capture started, owner uid=%{public}d pid=%{public}d", ownerUid, ownerPid);
    return Bluetooth::BT_NO_ERROR;
}

int32_t HciSnoopManager::StopCapture(int32_t callerUid, int32_t callerPid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!ReconcileSessionLocked()) {
        HILOGI("no live snoop capture session, stop is a no-op success");
        return Bluetooth::BT_NO_ERROR;
    }
    // Ownership is the exact (uid, pid) pair that started the session. Another process of
    // the same application must not stop it, so both fields are checked.
    if (callerUid != ownerUid_ || callerPid != ownerPid_) {
        HILOGE("session was initiated by another caller (owner uid=%{public}d pid=%{public}d, "
            "caller uid=%{public}d pid=%{public}d)", ownerUid_, ownerPid_, callerUid, callerPid);
        return Bluetooth::BT_ERR_SNOOP_INITIATED_BY_ANOTHER;
    }
    CloseSessionLocked();
    HILOGI("snoop capture stopped by owner uid=%{public}d pid=%{public}d", callerUid, callerPid);
    return Bluetooth::BT_NO_ERROR;
}

void HciSnoopManager::OnAdapterDisabled(void)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!active_) {
        return;
    }
    HILOGI("adapter is going down, clean up snoop capture session (uid=%{public}d pid=%{public}d)",
        ownerUid_, ownerPid_);
    CloseSessionLocked();
}

bool HciSnoopManager::IsActive(void)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return ReconcileSessionLocked();
}

bool HciSnoopManager::ReconcileSessionLocked(void)
{
    if (!active_) {
        return false;
    }

    if (BluetoothHwInterface::GetInstance()->HwIsSnoopStreamCaptureActive()) {
        return true;
    }

    // The stack stopped on its own (protocol error, stack shutdown, ...). It is already
    // gone, so only the local state and the retained writer need to be released; closing
    // the writer delivers EOF to the application.
    HILOGW("stack stopped the snoop stream, drop stale session (owner uid=%{public}d pid=%{public}d)",
        ownerUid_, ownerPid_);
    ResetSessionLocked();
    return false;
}

void HciSnoopManager::CloseSessionLocked(void)
{
    BluetoothHwInterface::GetInstance()->HwStopSnoopStreamCapture();
    if (BluetoothHwInterface::GetInstance()->HwIsSnoopStreamCaptureActive()) {
        HILOGE("stack still reports snoop capture active after stop");
    }
    ResetSessionLocked();
}

void HciSnoopManager::ResetSessionLocked(void)
{
    if (stackFd_ >= 0) {
        close(stackFd_);
        stackFd_ = -1;
    }
    active_ = false;
    ownerUid_ = -1;
    ownerPid_ = -1;
}
}  // namespace bluetooth
}  // namespace OHOS
