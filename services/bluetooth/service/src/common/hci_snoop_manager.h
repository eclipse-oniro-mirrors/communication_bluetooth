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

#ifndef HCI_SNOOP_MANAGER_H
#define HCI_SNOOP_MANAGER_H

#include <cstdint>
#include <mutex>

#include "interface_adapter_manager.h"

namespace OHOS {
namespace bluetooth {
/**
 * @brief Single-session bookkeeping for the HCI snoop live stream (bt-hci-sniffing).
 *
 * Ownership: a session belongs to the (uid, pid) that started it.
 *   - start while a session is active                 -> BT_ERR_SNOOP_SESSION_IN_PROGRESS (2900020)
 *   - stop by a caller that does not own the session  -> BT_ERR_SNOOP_INITIATED_BY_ANOTHER (2900021)
 *
 * The local "active" bit is only a cache. The stack can stop the stream on its own
 * (protocol error, stack shutdown, ...), so every entry point reconciles the cache with
 * BluetoothHwInterface::HwIsSnoopStreamCaptureActive() first. A session whose stack side
 * is gone is dropped and its retained writer is closed, which delivers EOF to the
 * application, and is then treated as "no session" (start is allowed, stop is idempotent).
 *
 * Data path: this class creates a socketpair, hands one end to the stack via
 * BluetoothHwInterface::HwStartSnoopStreamCapture() and returns the other end to the
 * application. The stack encodes HCI packets as btsnoop and writes them in real time.
 *
 * Descriptor ownership: the stack gets a dup() and closes its copy on stop; this class
 * keeps the original and closes it too, which delivers EOF and lets the session be torn
 * down even when the stack fails to stop.
 *
 * Adapter state: this class observes BR/EDR turn-off and releases the session itself,
 * so the server does not need a snoop-specific cleanup hook.
 */
class HciSnoopManager final : public IAdapterStateObserver {
public:
    static HciSnoopManager *GetInstance(void);

    /**
     * @brief Starts a capture session.
     *
     * A stale local session whose stack side already stopped is dropped first, so a
     * protocol-stack failure does not block the next start with 2900020.
     *
     * @param[out] appFd Descriptor to be sent to the caller; the caller owns it and must
     *                   close it after writing it into the IPC reply.
     * @param ownerUid   Uid of the calling application (session owner).
     * @param ownerPid   Pid of the calling application.
     * @return BT_NO_ERROR on success, otherwise a BtErrCode (2900020 when busy).
     */
    int32_t StartCapture(int &appFd, int32_t ownerUid, int32_t ownerPid);

    /**
     * @brief Stops the capture session. Only the owner may stop a live session.
     *
     * The caller's uid and pid must both match the session owner; another process of the
     * same application is not the owner.
     *
     * If the stack already stopped the stream, the stale session is dropped and this
     * reports BT_NO_ERROR for any caller (there is no live session left to own).
     *
     * @return BT_NO_ERROR on success and also when no session exists (idempotent);
     *         BT_ERR_SNOOP_INITIATED_BY_ANOTHER (2900021) when a live session belongs to
     *         another caller.
     */
    int32_t StopCapture(int32_t callerUid, int32_t callerPid);

    /**
     * @brief Releases the session unconditionally (no ownership check).
     *
     * Called when the adapter goes down: the application side must observe EOF instead of
     * waiting forever on a session that can no longer produce data.
     */
    void OnAdapterDisabled(void);

    /**
     * @brief Whether a live session is currently active.
     *
     * Reconciles with the stack first, so a stack-side stop is reflected immediately and
     * the retained writer is closed (the application observes EOF).
     */
    bool IsActive(void);

    /**
     * @brief Checks whether the given process has the HCI snoop privilege.
     *
     * The caller (BluetoothHostServer) must call this before StartCapture/StopCapture;
     * a denied check is surfaced as BT_ERR_ACCESS_DENIED (204) by the caller.
     */
    bool IsCallerPrivileged(int32_t pid);

    // IAdapterStateObserver: release the session when BR/EDR turns off.
    void OnStateChange(const BTTransport transport, const BTStateID state) override;
    void OnBluetoothStateChanged(int state) override;

private:
    HciSnoopManager();
    ~HciSnoopManager() override;
    HciSnoopManager(const HciSnoopManager &) = delete;
    HciSnoopManager &operator=(const HciSnoopManager &) = delete;

    // Registers this object with IAdapterManager once, after the adapter manager exists.
    bool EnsureStateObserverRegisteredLocked(void);

    // Stops the stack capture and closes the retained stack end (callers hold mutex_).
    void CloseSessionLocked(void);

    // Clears the cached session and closes the retained stack end (callers hold mutex_).
    void ResetSessionLocked(void);

    // Reconciles the cached session with the stack. Returns true when a live session
    // remains; a stale session is dropped and its retained writer is closed so the
    // application observes EOF. Callers hold mutex_.
    bool ReconcileSessionLocked(void);

    mutable std::mutex mutex_ {};
    bool stateObserverRegistered_ = false;
    bool active_ = false;
    int32_t ownerUid_ = -1;
    int32_t ownerPid_ = -1;
    int stackFd_ = -1;  // stack end retained for forced EOF; -1 when idle
};
}  // namespace bluetooth
}  // namespace OHOS
#endif  // HCI_SNOOP_MANAGER_H
