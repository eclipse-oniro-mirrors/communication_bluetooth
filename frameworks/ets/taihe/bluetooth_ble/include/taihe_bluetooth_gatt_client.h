/*
 * Copyright (C) 2025 Huawei Device Co., Ltd.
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

#ifndef TAIHE_BLUETOOTH_GATT_CLIENT_H_
#define TAIHE_BLUETOOTH_GATT_CLIENT_H_

#include <vector>

#include "bluetooth_gatt_client.h"
#include "bluetooth_log.h"
#include "ohos.bluetooth.ble.impl.hpp"
#include "ohos.bluetooth.ble.proj.hpp"
#include "taihe_bluetooth_gatt_client_callback.h"
#include "taihe/runtime.hpp"

namespace OHOS {
namespace Bluetooth {
class GattClientDeviceImpl {
public:
    void Connect();
    void Disconnect();
    void Close();
    uintptr_t ReadCharacteristicValuePromise(const ohos::bluetooth::ble::BLECharacteristic &characteristic);
    void ReadCharacteristicValueAsync(const ohos::bluetooth::ble::BLECharacteristic &characteristic,
        uintptr_t callback);
    uintptr_t ReadDescriptorValuePromise(const ohos::bluetooth::ble::BLEDescriptor &bleDescriptor);
    void ReadDescriptorValueAsync(const ohos::bluetooth::ble::BLEDescriptor &bleDescriptor, uintptr_t callback);

    uintptr_t SetCharacteristicChangeIndicationPromise(const ohos::bluetooth::ble::BLECharacteristic &characteristic,
        bool enable);
    void SetCharacteristicChangeIndicationAsync(const ohos::bluetooth::ble::BLECharacteristic &characteristic,
        bool enable, uintptr_t callback);

    void SetBLEMtuSize(int mtu);
    taihe::string GetDeviceNameSync();
    uintptr_t RefreshServicesPromise();
    static int GattStatusFromService(int status);

    uintptr_t ReadPhyPromise();
    uintptr_t SetPhyPromise(::ohos::bluetooth::ble::PhyValue const& phyValue);
    uintptr_t WriteCharacteristicValueWithContextPromise(
        ::ohos::bluetooth::ble::BLECharacteristic const& characteristic,
        ::ohos::bluetooth::ble::GattWriteType writeType);
    uintptr_t WriteDescriptorValuePromise(::ohos::bluetooth::ble::BLEDescriptor const& descriptor);
    void WriteDescriptorValueAsync(::ohos::bluetooth::ble::BLEDescriptor const& descriptor, uintptr_t callback);
    ::taihe::array<::ohos::bluetooth::ble::GattService> GetServicesSync();

    void OnBlePhyUpdate(::taihe::callback_view<void(::ohos::bluetooth::ble::PhyValue const& data)> callback);
    void OffBlePhyUpdate(
        ::taihe::optional_view<::taihe::callback<void(::ohos::bluetooth::ble::PhyValue const& data)>> callback);

    uintptr_t SetCharacteristicChangeNotificationPromise(
        ::ohos::bluetooth::ble::BLECharacteristic const& characteristic, bool enable);
    void SetCharacteristicChangeNotificationAsync(
        ::ohos::bluetooth::ble::BLECharacteristic const& characteristic, bool enable, uintptr_t callback);

    uintptr_t GetRssiValuePromise();
    void GetRssiValueAsync(uintptr_t callback);
    uintptr_t SetBLEMtuPromise(int32_t mtu);
    void SetBLEMtuAsync(int32_t mtu, uintptr_t callback);

    uintptr_t WriteCharacteristicValuePromise(
        ::ohos::bluetooth::ble::BLECharacteristic const& characteristic,
        ::ohos::bluetooth::ble::GattWriteType writeType);
    void WriteCharacteristicValueAsync(
        ::ohos::bluetooth::ble::BLECharacteristic const& characteristic,
        ::ohos::bluetooth::ble::GattWriteType writeType, uintptr_t callback);
    uintptr_t WriteCharacteristicValueCongestionPromise(
        ::ohos::bluetooth::ble::BLECharacteristic const& characteristic,
        ::ohos::bluetooth::ble::GattWriteType writeType, bool isCongestionReportEnabled);

    void OnCongestionChange(
        ::taihe::callback_view<void(::ohos::bluetooth::ble::CongestionChangeState const& data)> callback);
    void OffCongestionChange(
        ::taihe::optional_view<::taihe::callback<
            void(::ohos::bluetooth::ble::CongestionChangeState const& data)>> callback);

    void OnBLEMtuChange(::taihe::callback_view<void(int32_t data)> callback);
    void OffBLEMtuChange(::taihe::optional_view<::taihe::callback<void(int32_t data)>> callback);

    void OnServiceChange(::taihe::callback_view<void(::ohos::bluetooth::ble::UndefinedType const& data)> callback);
    void OffServiceChange(
        ::taihe::optional_view<::taihe::callback<void(::ohos::bluetooth::ble::UndefinedType const& data)>> callback);

    void OnBLECharacteristicChange(
        ::taihe::callback_view<void(::ohos::bluetooth::ble::BLECharacteristic const& data)> callback);
    void OffBLECharacteristicChange(
        ::taihe::optional_view<::taihe::callback<
            void(::ohos::bluetooth::ble::BLECharacteristic const& data)>> callback);

    uintptr_t UpdateConnectionParamPromise(::ohos::bluetooth::ble::ConnectionParam param);
    void UpdateConnectionParamAsync(::ohos::bluetooth::ble::ConnectionParam param, uintptr_t callback);

    void OnBLEConnectionStateChange(
        ::taihe::callback_view<void(::ohos::bluetooth::ble::BLEConnectionChangeState const& data)> callback);
    void OffBLEConnectionStateChange(
        ::taihe::optional_view<::taihe::callback<
            void(::ohos::bluetooth::ble::BLEConnectionChangeState const& data)>> callback);

    ::ohos::bluetooth::constant::ProfileConnectionState GetConnectedState();

    std::shared_ptr<GattClient> &GetClient()
    {
        return client_;
    }

    std::shared_ptr<TaiheGattClientCallback> GetCallback()
    {
        return callback_;
    }

    std::shared_ptr<BluetoothRemoteDevice> GetDevice()
    {
        return device_;
    }

    explicit GattClientDeviceImpl(taihe::string_view deviceId)
        : GattClientDeviceImpl(deviceId, false, GATT_TRANSPORT_TYPE_LE)
    {
    }

    GattClientDeviceImpl(taihe::string_view deviceId, bool autoConnect, int transport)
    {
        HILOGI("enter");
        std::string remoteAddr = std::string(deviceId);
        device_ = std::make_shared<BluetoothRemoteDevice>(remoteAddr, 1);
        client_ = std::make_shared<GattClient>(*device_);
        client_->Init();
        callback_ = std::make_shared<TaiheGattClientCallback>();
        callback_->SetDeviceAddr(remoteAddr);
        autoConnect_ = autoConnect;
        transport_ = transport;
    }
    ~GattClientDeviceImpl() = default;

    static const std::vector<std::pair<int, int>> g_gattStatusSrvToTaihe;
private:
    std::shared_ptr<GattClient> client_ = nullptr;
    std::shared_ptr<TaiheGattClientCallback> callback_;
    std::shared_ptr<BluetoothRemoteDevice> device_ = nullptr;
    bool autoConnect_ = false;
    int transport_ = GATT_TRANSPORT_TYPE_LE;
};
}  // namespace Bluetooth
}  // namespace OHOS
#endif /* TAIHE_BLUETOOTH_GATT_CLIENT_H_ */
