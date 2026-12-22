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

#ifndef TEST_UNITTEST_COMMON_MOCK_FAKE_PROFILE_A2DP_H
#define TEST_UNITTEST_COMMON_MOCK_FAKE_PROFILE_A2DP_H

#include <vector>

#include "bt_av.h"

namespace OHOS {
namespace Bluetooth {
namespace Test {

/**
 * Fake of btav_source_interface_t.
 *
 * The table can be returned from FakeBtInterface::SetProfileInterface(
 * BT_PROFILE_ADVANCED_AUDIO_ID, fake.Get()) so product code initialises against
 * the fake, and the captured callbacks let a test drive peer events such as a
 * connection state change without a real headset.
 *
 * The C thunks resolve their instance through a process-wide pointer, so keep
 * at most one A2DP fake of each role alive at a time; IsActive() lets a test
 * assert the ownership before driving callbacks.
 */
class FakeA2dpSourceInterface {
public:
    FakeA2dpSourceInterface()
    {
        Bind();
        Current() = this;
    }

    ~FakeA2dpSourceInterface()
    {
        if (Current() == this) {
            Current() = nullptr;
        }
    }

    FakeA2dpSourceInterface(const FakeA2dpSourceInterface &) = delete;
    FakeA2dpSourceInterface &operator=(const FakeA2dpSourceInterface &) = delete;

    btav_source_interface_t *Get()
    {
        return &table_;
    }

    btav_source_callbacks_t *GetCallbacks() const
    {
        return callbacks_;
    }

    int InitCalls() const
    {
        return initCalls_;
    }

    bool IsActive() const
    {
        return Current() == this;
    }

    void SetResult(bt_status_t result)
    {
        result_ = result;
    }

    void FireConnectionState(const RawAddress &address, btav_connection_state_t state)
    {
        if (callbacks_ != nullptr && callbacks_->connection_state_cb != nullptr) {
            callbacks_->connection_state_cb(address, state);
        }
    }

    void FireAudioState(const RawAddress &address, btav_audio_state_t state)
    {
        if (callbacks_ != nullptr && callbacks_->audio_state_cb != nullptr) {
            callbacks_->audio_state_cb(address, state);
        }
    }

private:
    static FakeA2dpSourceInterface *&Current()
    {
        static FakeA2dpSourceInterface *current = nullptr;
        return current;
    }

    static bt_status_t InitThunk(btav_source_callbacks_t *callbacks, int maxConnectedAudioDevices,
                                 const std::vector<btav_a2dp_codec_config_t> &codecPriorities,
                                 const std::vector<btav_a2dp_codec_config_t> &offloadingPreference)
    {
        if (Current() == nullptr) {
            return BT_STATUS_FAIL;
        }
        Current()->callbacks_ = callbacks;
        Current()->initCalls_++;
        return Current()->result_;
    }

    static bt_status_t ConnectThunk(const RawAddress &address)
    {
        return Current() == nullptr ? BT_STATUS_FAIL : Current()->result_;
    }

    static bt_status_t DisconnectThunk(const RawAddress &address)
    {
        return Current() == nullptr ? BT_STATUS_FAIL : Current()->result_;
    }

    static bt_status_t SetSilenceDeviceThunk(const RawAddress &address, bool silence)
    {
        return Current() == nullptr ? BT_STATUS_FAIL : Current()->result_;
    }

    static bt_status_t SetActiveDeviceThunk(const RawAddress &address)
    {
        return Current() == nullptr ? BT_STATUS_FAIL : Current()->result_;
    }

    static bt_status_t ConfigCodecThunk(const RawAddress &address,
                                        std::vector<btav_a2dp_codec_config_t> codecPreferences)
    {
        return Current() == nullptr ? BT_STATUS_FAIL : Current()->result_;
    }

    static void CleanupThunk()
    {
        if (Current() != nullptr) {
            Current()->callbacks_ = nullptr;
        }
    }

    void Bind()
    {
        table_.size = sizeof(btav_source_interface_t);
        table_.init = &FakeA2dpSourceInterface::InitThunk;
        table_.connect = &FakeA2dpSourceInterface::ConnectThunk;
        table_.disconnect = &FakeA2dpSourceInterface::DisconnectThunk;
        table_.set_silence_device = &FakeA2dpSourceInterface::SetSilenceDeviceThunk;
        table_.set_active_device = &FakeA2dpSourceInterface::SetActiveDeviceThunk;
        table_.config_codec = &FakeA2dpSourceInterface::ConfigCodecThunk;
        table_.cleanup = &FakeA2dpSourceInterface::CleanupThunk;
    }

    btav_source_interface_t table_ {};
    btav_source_callbacks_t *callbacks_ = nullptr;
    bt_status_t result_ = BT_STATUS_SUCCESS;
    int initCalls_ = 0;
};

/**
 * Fake of btav_sink_interface_t, same idea (and same one-active-instance rule as
 * the source variant).
 */
class FakeA2dpSinkInterface {
public:
    FakeA2dpSinkInterface()
    {
        Bind();
        Current() = this;
    }

    ~FakeA2dpSinkInterface()
    {
        if (Current() == this) {
            Current() = nullptr;
        }
    }

    FakeA2dpSinkInterface(const FakeA2dpSinkInterface &) = delete;
    FakeA2dpSinkInterface &operator=(const FakeA2dpSinkInterface &) = delete;

    btav_sink_interface_t *Get()
    {
        return &table_;
    }

    btav_sink_callbacks_t *GetCallbacks() const
    {
        return callbacks_;
    }

    int InitCalls() const
    {
        return initCalls_;
    }

    bool IsActive() const
    {
        return Current() == this;
    }

    void SetResult(bt_status_t result)
    {
        result_ = result;
    }

    void FireConnectionState(const RawAddress &address, btav_connection_state_t state)
    {
        if (callbacks_ != nullptr && callbacks_->connection_state_cb != nullptr) {
            callbacks_->connection_state_cb(address, state);
        }
    }

private:
    static FakeA2dpSinkInterface *&Current()
    {
        static FakeA2dpSinkInterface *current = nullptr;
        return current;
    }

    static bt_status_t InitThunk(btav_sink_callbacks_t *callbacks, int maxConnectedAudioDevices)
    {
        if (Current() == nullptr) {
            return BT_STATUS_FAIL;
        }
        Current()->callbacks_ = callbacks;
        Current()->initCalls_++;
        return Current()->result_;
    }

    static bt_status_t ConnectThunk(const RawAddress &address)
    {
        return Current() == nullptr ? BT_STATUS_FAIL : Current()->result_;
    }

    static bt_status_t DisconnectThunk(const RawAddress &address)
    {
        return Current() == nullptr ? BT_STATUS_FAIL : Current()->result_;
    }

    static bt_status_t SetActiveDeviceThunk(const RawAddress &address)
    {
        return Current() == nullptr ? BT_STATUS_FAIL : Current()->result_;
    }

    static void SetAudioFocusStateThunk(int focusState)
    {
    }

    static void SetAudioTrackGainThunk(float gain)
    {
    }

    static void CleanupThunk()
    {
        if (Current() != nullptr) {
            Current()->callbacks_ = nullptr;
        }
    }

    void Bind()
    {
        table_.size = sizeof(btav_sink_interface_t);
        table_.init = &FakeA2dpSinkInterface::InitThunk;
        table_.connect = &FakeA2dpSinkInterface::ConnectThunk;
        table_.disconnect = &FakeA2dpSinkInterface::DisconnectThunk;
        table_.cleanup = &FakeA2dpSinkInterface::CleanupThunk;
        table_.set_audio_focus_state = &FakeA2dpSinkInterface::SetAudioFocusStateThunk;
        table_.set_audio_track_gain = &FakeA2dpSinkInterface::SetAudioTrackGainThunk;
        table_.set_active_device = &FakeA2dpSinkInterface::SetActiveDeviceThunk;
    }

    btav_sink_interface_t table_ {};
    btav_sink_callbacks_t *callbacks_ = nullptr;
    bt_status_t result_ = BT_STATUS_SUCCESS;
    int initCalls_ = 0;
};

}  // namespace Test
}  // namespace Bluetooth
}  // namespace OHOS

#endif  // TEST_UNITTEST_COMMON_MOCK_FAKE_PROFILE_A2DP_H
