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

#ifndef INTERFACE_PROFILE_PBAP_PCE_H
#define INTERFACE_PROFILE_PBAP_PCE_H

#include "interface_profile.h"
#include "bt_def.h"
#include "raw_address.h"

namespace OHOS {
namespace bluetooth {
enum PbapPceConnFailReason {
    PBAP_PCE_CONN_FAIL_NONE = 0,
    PBAP_PCE_CONN_FAIL_SDP = 1,
    PBAP_PCE_CONN_FAIL_TIMEOUT,
    PBAP_PCE_CONN_FAIL_REJECT,
    PBAP_PCE_CONN_FAIL_UNAVAILABLE,
    PBAP_PCE_CONN_FAIL_TRANSPORT,
};

enum PbapPceSyncFailReason {
    PBAP_PCE_SYNC_FAIL_NONE = 0,
    PBAP_PCE_SYNC_FAIL_OBEX_ERR = 1,
    PBAP_PCE_SYNC_FAIL_DISCONNECT,
    PBAP_PCE_SYNC_FAIL_DB_TIMEOUT,
    PBAP_PCE_SYNC_FAIL_LOCAL_SESSION,
};

enum class PbapPceSyncEvent {
    STARTED,
    FINISHED,
};

/**
 * @brief obsever for pbap client
 * when pbap client occur event, call these
 * @since 6
 */
class IPbapPceObserver {
public:
    /**
     * @brief  ConnectionState Changed
     *
     * @param  device     bluetooth address
     * @param  state      changed status
     * @since 6
     */
    virtual void OnConnectionStateChanged(const RawAddress &device, int state, int cause) = 0;

    /**
     * @brief Called OnSyncStateChange
     *
     * @param device remote device
     * @param syncState phonebook sync state
     * @since 6
     */
    virtual void OnSyncStateChange(const RawAddress &device, int syncState) = 0;

    /**
     * @brief Called when a connection attempt fails, before the DISCONNECTED state change.
     *
     * @param device remote device
     * @param reason PbapPceConnFailReason
     */
    virtual void OnConnectFailed(const RawAddress &device, int reason)
    {}

    /**
     * @brief Internal download lifecycle notification, separate from the app-facing sync state.
     *        STARTED is sent before queuing the download; FINISHED is also sent while disconnecting.
     *
     * @param device remote device
     * @param event download lifecycle event
     * @param failReason only used for FINISHED; PBAP_PCE_SYNC_FAIL_NONE means success
     */
    virtual void OnSyncEvent(const RawAddress &device, PbapPceSyncEvent event, int failReason)
    {}

    /**
     * @brief constructor
     * @details constructor
     * @return
     * @since 6
     */
    IPbapPceObserver()
    {}

    /**
     * @brief deconstructor
     * @details deconstructor
     * @return
     * @since 6
     */
    virtual ~IPbapPceObserver(){};
};

/**
 * @brief pbap pce service
 * pbap pce service
 */
class IProfilePbapPce : public IProfile {
public:
    /**
     * @brief register observer
     * @details register observer for the service of phone book client
     * @param observer reference to a PbapClientObserver
     * @return void
     * @since 6
     */
    virtual void RegisterObserver(IPbapPceObserver &observer) = 0;

    /**
     * @brief deregister observer
     * @details deregister observer for the service of phone book client
     * @param observer reference to a PbapClientObserver
     * @return void
     * @since 6
     */
    virtual void DeregisterObserver(IPbapPceObserver &observer) = 0;

    /**
     * @brief get the remote devices
     * @details get the remote device with the specified states
     * @param states states
     * @return std::vector remote devices
     * @since 6
     */
    virtual std::vector<RawAddress> GetDevicesByStates(const std::vector<int> &states) = 0;

    /**
     * @brief get the state of device
     * @details get the state with the specified remote device
     * @param device  remote device
     * @return int @c not -1 state of the specified remote device
     *             @c -1 device is not exist
     * @since 6
     */
    virtual int GetDeviceState(const RawAddress &device) = 0;

    /**
     * @brief set the strategy of device
     * @details set the strategy with the specified remote device
     * @param device  remote device
     * @param strategy  specified strategy
     * @return int @c 0  success
     *             @c other failure
     * @since 6
     */
    virtual int SetConnectionStrategy(const RawAddress &device, int strategy) = 0;

    /**
     * @brief get the strategy of device
     * @details get the strategy with the specified remote device
     * @param device  remote device
     * @return int @c  strategy
     * @since 6
     */
    virtual int GetConnectionStrategy(const RawAddress &device) = 0;

    /**
     * @brief Pull phone book. please call after Connected.
     *
     * @param device device
     * @param param app parameter
     * @return int @c 0 ok
     *             @c -1 fail
     * @since 6
     */
    virtual int PullPhoneBook(const RawAddress &device) = 0;

    /**
     * @brief is downloading.
     *
     * @param device device
     * @return bool @c true is downloading 
                    @c false 未下载
     * @since 6
     */

    virtual bool IsDownloading(const RawAddress &device) = 0;

    /**
     * @brief abort downloading.
     *
     * @param device device
     * @return int @c 0 ok
     *             @c -1 fail
     * @since 6
     */
    virtual int AbortDownloading(const RawAddress &device) = 0;

    virtual int32_t GetPhoneBookSyncState(const RawAddress &device) = 0;
};
}  // namespace bluetooth
}  // namespace OHOS

#endif  // INTERFACE_PROFILE_PBAP_PCE_H