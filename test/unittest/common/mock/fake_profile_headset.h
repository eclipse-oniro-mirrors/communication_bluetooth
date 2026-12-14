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

#ifndef TEST_UNITTEST_COMMON_MOCK_FAKE_PROFILE_HEADSET_H
#define TEST_UNITTEST_COMMON_MOCK_FAKE_PROFILE_HEADSET_H

#include "bluetooth_headset_interface.h"

namespace OHOS {
namespace Bluetooth {
namespace Test {

/**
 * Fake of ::bluetooth::headset::Interface (HFP AG).
 *
 * Product code obtains the interface through
 * bt_interface_t::get_profile_interface(BT_PROFILE_HANDSFREE_ID) and calls
 * Init()/Connect()/... on it. The fake captures the Callbacks* registered by
 * Init() so a test can drive phone/call events itself, and returns a
 * configurable result for every method.
 *
 * Keep at most one fake alive at a time: the helper state is process-wide.
 */
class FakeHeadsetInterface : public ::bluetooth::headset::Interface {
public:
    FakeHeadsetInterface()
    {
        Current() = this;
    }

    ~FakeHeadsetInterface() override
    {
        if (Current() == this) {
            Current() = nullptr;
        }
    }

    FakeHeadsetInterface(const FakeHeadsetInterface &) = delete;
    FakeHeadsetInterface &operator=(const FakeHeadsetInterface &) = delete;

    ::bluetooth::headset::Callbacks *GetCallbacks() const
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

    bt_status_t Init(::bluetooth::headset::Callbacks *callbacks, int maxHfClients,
                     bool inbandRingingEnabled) override
    {
        callbacks_ = callbacks;
        initCalls_++;
        return result_;
    }

    bt_status_t Connect(::RawAddress *bdAddr) override
    {
        return result_;
    }

    bt_status_t Disconnect(::RawAddress *bdAddr) override
    {
        return result_;
    }

    bt_status_t ConnectAudio(::RawAddress *bdAddr) override
    {
        return result_;
    }

    bt_status_t DisconnectAudio(::RawAddress *bdAddr) override
    {
        return result_;
    }

    bt_status_t isNoiseReductionSupported(::RawAddress *bdAddr) override
    {
        return result_;
    }

    bt_status_t isVoiceRecognitionSupported(::RawAddress *bdAddr) override
    {
        return result_;
    }

    bt_status_t StartVoiceRecognition(::RawAddress *bdAddr) override
    {
        return result_;
    }

    bt_status_t StopVoiceRecognition(::RawAddress *bdAddr) override
    {
        return result_;
    }

    bt_status_t VolumeControl(::bluetooth::headset::bthf_volume_type_t type, int volume, ::RawAddress *bdAddr) override
    {
        return result_;
    }

    bt_status_t DeviceStatusNotification(::bluetooth::headset::bthf_network_state_t ntkState,
                                         ::bluetooth::headset::bthf_service_type_t svcType,
                                         int signal, int battChg, ::RawAddress *bdAddr) override
    {
        return result_;
    }

    bt_status_t CopsResponse(const char *cops, ::RawAddress *bdAddr) override
    {
        return result_;
    }

    bt_status_t CindResponse(int svc, int numActive, int numHeld,
                             ::bluetooth::headset::bthf_call_state_t callSetupState,
                             int signal, int roam, int battChg, ::RawAddress *bdAddr) override
    {
        return result_;
    }

    bt_status_t FormattedAtResponse(const char *rsp, ::RawAddress *bdAddr) override
    {
        return result_;
    }

    bt_status_t AtResponse(::bluetooth::headset::bthf_at_response_t responseCode, int errorCode,
                           ::RawAddress *bdAddr) override
    {
        return result_;
    }

    bt_status_t ClccResponse(int index, ::bluetooth::headset::bthf_call_direction_t dir,
                             ::bluetooth::headset::bthf_call_state_t state,
                             ::bluetooth::headset::bthf_call_mode_t mode,
                             ::bluetooth::headset::bthf_call_mpty_type_t mpty, const char *number,
                             ::bluetooth::headset::bthf_call_addrtype_t type, ::RawAddress *bdAddr) override
    {
        return result_;
    }

    bt_status_t PhoneStateChange(int numActive, int numHeld, ::bluetooth::headset::bthf_call_state_t callSetupState,
                                 const char *number, ::bluetooth::headset::bthf_call_addrtype_t type, const char *name,
                                 ::RawAddress *bdAddr) override
    {
        return result_;
    }

    void Cleanup() override
    {
        callbacks_ = nullptr;
    }

    bt_status_t SetScoAllowed(bool value) override
    {
        return result_;
    }

    bt_status_t SendBsir(bool value, ::RawAddress *bdAddr) override
    {
        return result_;
    }

    bt_status_t SetActiveDevice(::RawAddress *activeDeviceAddr) override
    {
        return result_;
    }

private:
    static FakeHeadsetInterface *&Current()
    {
        static FakeHeadsetInterface *current = nullptr;
        return current;
    }

    ::bluetooth::headset::Callbacks *callbacks_ = nullptr;
    bt_status_t result_ = BT_STATUS_SUCCESS;
    int initCalls_ = 0;
};

}  // namespace Test
}  // namespace Bluetooth
}  // namespace OHOS

#endif  // TEST_UNITTEST_COMMON_MOCK_FAKE_PROFILE_HEADSET_H
