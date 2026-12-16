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

#include "fake_bt_interface.h"

#include "adapter_manager.h"
#include "log.h"

namespace OHOS {
namespace Bluetooth {
namespace Test {
namespace {

// Safe defaults for every vtable slot the harness does not customise. Product
// code calls these slots through the fake like it would through the real stack;
// returning a benign value keeps a test that only exercises neighbouring logic
// from crashing on a null function pointer.
static int StubGetRemoteDeviceProperties(RawAddress*)
{
    return BT_STATUS_SUCCESS;
}

static int StubGetRemoteDeviceProperty(RawAddress*, bt_property_type_t)
{
    return BT_STATUS_SUCCESS;
}

static int StubSetRemoteDeviceProperty(RawAddress*, const bt_property_t*)
{
    return BT_STATUS_SUCCESS;
}

static int StubGetRemoteServiceRecord(const RawAddress&, const ::bluetooth::Uuid&)
{
    return BT_STATUS_SUCCESS;
}

static int StubGetRemoteServices(RawAddress*)
{
    return BT_STATUS_SUCCESS;
}

static int StubStartDiscovery(void)
{
    return BT_STATUS_SUCCESS;
}

static int StubCancelDiscovery(void)
{
    return BT_STATUS_SUCCESS;
}

static int StubCreateBond(const RawAddress*, int)
{
    return BT_STATUS_SUCCESS;
}

static int StubCreateBondOutOfBand(const RawAddress*, int, const bt_oob_data_t*, const bt_oob_data_t*)
{
    return BT_STATUS_SUCCESS;
}

static int StubRemoveBond(const RawAddress*)
{
    return BT_STATUS_SUCCESS;
}

static int StubCancelBond(const RawAddress*)
{
    return BT_STATUS_SUCCESS;
}

static int StubGetConnectionState(const RawAddress*)
{
    return BT_STATUS_SUCCESS;
}

static int StubPinReply(const RawAddress*, uint8_t, uint8_t, bt_pin_code_t*)
{
    return BT_STATUS_SUCCESS;
}

static int StubSspReply(const RawAddress*, bt_ssp_variant_t, uint8_t, uint32_t)
{
    return BT_STATUS_SUCCESS;
}

static int StubDutModeConfigure(uint8_t)
{
    return BT_STATUS_SUCCESS;
}

static int StubDutModeSend(uint16_t, uint8_t*, uint8_t)
{
    return BT_STATUS_SUCCESS;
}

static int StubLeTestMode(uint16_t, uint8_t*, uint8_t)
{
    return BT_STATUS_SUCCESS;
}

static int StubReadEnergyInfo()
{
    return BT_STATUS_SUCCESS;
}

static void StubDumpMetrics(std::string*)
{
    // no-op
}

static int StubConfigClear(void)
{
    return BT_STATUS_SUCCESS;
}

static void StubInteropDatabaseClear(void)
{
    // no-op
}

static void StubInteropDatabaseAdd(uint16_t, const RawAddress*, size_t)
{
    // no-op
}

static ::bluetooth::avrcp::ServiceInterface* StubGetAvrcpService(void)
{
    return nullptr;
}

static std::string StubObfuscateAddress(const RawAddress&)
{
    return std::string();
}

static int StubGetMetricId(const RawAddress&)
{
    return BT_STATUS_SUCCESS;
}

static int StubSetDynamicAudioBufferSize(int, int)
{
    return BT_STATUS_SUCCESS;
}

static int StubGenerateLocalOobData(tBT_TRANSPORT)
{
    return BT_STATUS_SUCCESS;
}

static void StubEnableBluetoothHighpower(uint8_t)
{
    // no-op
}

static void StubEnableFastScan(bool)
{
    // no-op
}

static void StubSetFastScan(int)
{
    // no-op
}

static int StubCreateAclConnection(const RawAddress*)
{
    return BT_STATUS_SUCCESS;
}

static void StubCleanBackgroundConnection()
{
    // no-op
}

static void StubSendAntennaStatusMsg(bool)
{
    // no-op
}

static void StubSendbleadvstartmsg()
{
    // no-op
}

static void StubSendbleadvstopmsg()
{
    // no-op
}

static int StubRegisterRangingAntSwitchCallback(void (*handler)(uint8_t macID, uint8_t antID))
{
    return BT_STATUS_SUCCESS;
}

static void StubUnregisterRangingAntSwitchCallback()
{
    // no-op
}

static void StubSendAntennaInfoQueryMsg()
{
    // no-op
}

static void StubSendBleAdvMsg(bool)
{
    // no-op
}

static bool StubGetBrAddressByBleAddress(RawAddress*, uint8_t*)
{
    return false;
}

static bool StubGetBleMacByBrMac(RawAddress*, uint8_t*)
{
    return false;
}

static void StubSendBtWearableStatusMsg(bool)
{
    // no-op
}

}  // namespace

FakeBtInterface *FakeBtInterface::current_ = nullptr;

FakeBtInterface::FakeBtInterface()
{
    BindThunks();
    interface_.size = sizeof(bt_interface_t);
}

FakeBtInterface::~FakeBtInterface()
{
    if (installed_) {
        Uninstall();
    }
    if (current_ == this) {
        current_ = nullptr;
    }
}

void FakeBtInterface::BindThunks()
{
    BindCoreThunks();
    BindAdapterThunks();
    BindRemoteThunks();
}

void FakeBtInterface::BindCoreThunks()
{
    interface_.init = &FakeBtInterface::InitThunk;
    interface_.enable = &FakeBtInterface::EnableThunk;
    interface_.disable = &FakeBtInterface::DisableThunk;
    interface_.cleanup = &FakeBtInterface::CleanupThunk;
    interface_.get_adapter_properties = &FakeBtInterface::GetAdapterPropertiesThunk;
    interface_.get_adapter_property = &FakeBtInterface::GetAdapterPropertyThunk;
    interface_.set_adapter_property = &FakeBtInterface::SetAdapterPropertyThunk;
    interface_.get_profile_interface = &FakeBtInterface::GetProfileInterfaceThunk;
    interface_.set_os_callouts = &FakeBtInterface::SetOsCalloutsThunk;
    interface_.cleanup_profiles = &FakeBtInterface::CleanupProfilesThunk;
}

void FakeBtInterface::BindAdapterThunks()
{
    interface_.get_remote_device_properties = &StubGetRemoteDeviceProperties;
    interface_.get_remote_device_property = &StubGetRemoteDeviceProperty;
    interface_.set_remote_device_property = &StubSetRemoteDeviceProperty;
    interface_.get_remote_service_record = &StubGetRemoteServiceRecord;
    interface_.get_remote_services = &StubGetRemoteServices;
    interface_.start_discovery = &StubStartDiscovery;
    interface_.cancel_discovery = &StubCancelDiscovery;
    interface_.create_bond = &StubCreateBond;
    interface_.create_bond_out_of_band = &StubCreateBondOutOfBand;
    interface_.remove_bond = &StubRemoveBond;
    interface_.cancel_bond = &StubCancelBond;
    interface_.get_connection_state = &StubGetConnectionState;
    interface_.pin_reply = &StubPinReply;
    interface_.ssp_reply = &StubSspReply;
    interface_.dut_mode_configure = &StubDutModeConfigure;
    interface_.dut_mode_send = &StubDutModeSend;
    interface_.le_test_mode = &StubLeTestMode;
    interface_.read_energy_info = &StubReadEnergyInfo;
    interface_.dumpMetrics = &StubDumpMetrics;
    interface_.config_clear = &StubConfigClear;
    interface_.interop_database_clear = &StubInteropDatabaseClear;
}

void FakeBtInterface::BindRemoteThunks()
{
    interface_.interop_database_add = &StubInteropDatabaseAdd;
    interface_.get_avrcp_service = &StubGetAvrcpService;
    interface_.obfuscate_address = &StubObfuscateAddress;
    interface_.get_metric_id = &StubGetMetricId;
    interface_.set_dynamic_audio_buffer_size = &StubSetDynamicAudioBufferSize;
    interface_.generate_local_oob_data = &StubGenerateLocalOobData;
    interface_.enable_bluetooth_highpower = &StubEnableBluetoothHighpower;
    interface_.enable_fast_scan = &StubEnableFastScan;
    interface_.setFastScan = &StubSetFastScan;
    interface_.create_acl_connection = &StubCreateAclConnection;
    interface_.clean_background_connection = &StubCleanBackgroundConnection;
    interface_.send_antenna_status_msg = &StubSendAntennaStatusMsg;
    interface_.sendbleadvstartmsg = &StubSendbleadvstartmsg;
    interface_.sendbleadvstopmsg = &StubSendbleadvstopmsg;
    interface_.register_ranging_ant_switch_callback = &StubRegisterRangingAntSwitchCallback;
    interface_.unregister_ranging_ant_switch_callback = &StubUnregisterRangingAntSwitchCallback;
    interface_.send_antenna_info_query_msg = &StubSendAntennaInfoQueryMsg;
    interface_.send_ble_adv_msg = &StubSendBleAdvMsg;
    interface_.get_br_address_by_ble_address = &StubGetBrAddressByBleAddress;
    interface_.get_ble_mac_by_br_mac = &StubGetBleMacByBrMac;
    interface_.send_bt_wearable_status_msg = &StubSendBtWearableStatusMsg;
}

bt_interface_t *FakeBtInterface::Get()
{
    return &interface_;
}

void FakeBtInterface::SetProfileInterface(const std::string &profileId, const void *profileInterface)
{
    profiles_[profileId] = profileInterface;
}

void FakeBtInterface::ClearProfileInterfaces()
{
    profiles_.clear();
}

void FakeBtInterface::SetInitResult(int result)
{
    initResult_ = result;
}

void FakeBtInterface::SetEnableResult(int result)
{
    enableResult_ = result;
}

void FakeBtInterface::SetDisableResult(int result)
{
    disableResult_ = result;
}

bt_callbacks_t *FakeBtInterface::GetCallbacks() const
{
    return callbacks_;
}

int FakeBtInterface::InitCalls() const
{
    return initCalls_;
}

int FakeBtInterface::EnableCalls() const
{
    return enableCalls_;
}

int FakeBtInterface::DisableCalls() const
{
    return disableCalls_;
}

void FakeBtInterface::Install()
{
    if (current_ != nullptr && current_ != this) {
        HILOGW("[FakeBtInterface] another fake is active, this fake takes over the stack slot");
    }
    current_ = this;
    ::OHOS::bluetooth::AdapterManager::GetInstance()->setBluetoothInterface(&interface_);
    installed_ = true;
}

void FakeBtInterface::Uninstall()
{
    auto manager = ::OHOS::bluetooth::AdapterManager::GetInstance();
    if (manager->getBluetoothInterface() == &interface_) {
        manager->setBluetoothInterface(nullptr);
    }
    if (current_ == this) {
        current_ = nullptr;
    }
    installed_ = false;
}

bool FakeBtInterface::IsInstalled() const
{
    return installed_;
}

void FakeBtInterface::Reset()
{
    callbacks_ = nullptr;
    initCalls_ = 0;
    enableCalls_ = 0;
    disableCalls_ = 0;
    initResult_ = BT_STATUS_SUCCESS;
    enableResult_ = BT_STATUS_SUCCESS;
    disableResult_ = BT_STATUS_SUCCESS;
}

int FakeBtInterface::InitThunk(bt_callbacks_t *callbacks, bool guestMode, bool isCommonCriteriaMode,
                               int configCompareResult, const char **initFlags, bool isAtv)
{
    if (current_ == nullptr) {
        return BT_STATUS_FAIL;
    }
    current_->callbacks_ = callbacks;
    current_->initCalls_++;
    return current_->initResult_;
}

int FakeBtInterface::EnableThunk()
{
    if (current_ == nullptr) {
        return BT_STATUS_FAIL;
    }
    current_->enableCalls_++;
    return current_->enableResult_;
}

int FakeBtInterface::DisableThunk()
{
    if (current_ == nullptr) {
        return BT_STATUS_FAIL;
    }
    current_->disableCalls_++;
    return current_->disableResult_;
}

void FakeBtInterface::CleanupThunk()
{
    if (current_ != nullptr) {
        current_->callbacks_ = nullptr;
    }
}

int FakeBtInterface::GetAdapterPropertiesThunk()
{
    return BT_STATUS_SUCCESS;
}

int FakeBtInterface::GetAdapterPropertyThunk(bt_property_type_t type)
{
    return BT_STATUS_SUCCESS;
}

int FakeBtInterface::SetAdapterPropertyThunk(const bt_property_t *property)
{
    return BT_STATUS_SUCCESS;
}

const void *FakeBtInterface::GetProfileInterfaceThunk(const char *profileId)
{
    if (current_ == nullptr || profileId == nullptr) {
        return nullptr;
    }
    auto it = current_->profiles_.find(std::string(profileId));
    return it == current_->profiles_.end() ? nullptr : it->second;
}

int FakeBtInterface::SetOsCalloutsThunk(bt_os_callouts_t *callouts)
{
    return BT_STATUS_SUCCESS;
}

void FakeBtInterface::CleanupProfilesThunk()
{
}

}  // namespace Test
}  // namespace Bluetooth
}  // namespace OHOS
