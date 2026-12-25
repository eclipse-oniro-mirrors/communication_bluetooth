/*
 * Copyright (c) 2024-2025 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "bluetooth_ble_clientDevice.h"
#include "bluetooth_ble_common.h"
#include "bluetooth_log.h"

namespace OHOS {
namespace CJSystemapi {
namespace CJBluetoothBle {

FfiGattClientCallback::FfiGattClientCallback() {}

void FfiGattClientCallback::OnReadRemoteRssiValueResult(int rssi, int status)
{
    std::function<void(RetDataI32)> callbackCopy;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        callbackCopy = getRssiValueFunc;
    }
    if (callbackCopy != nullptr) {
        RetDataI32 res {};
        res.code = status;
        res.data = rssi;
        callbackCopy(res);
    }
}

void FfiGattClientCallback::OnCharacteristicChanged(const GattCharacteristic& characteristic)
{
    std::function<void(NativeBLECharacteristic)> callbackCopy;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        callbackCopy = bleCharacteristicChangeFunc;
    }
    NativeBLECharacteristic outCharacteristic {};

    GattCharacteristic character_ = const_cast<GattCharacteristic&>(characteristic);

    outCharacteristic.characteristicUuid = MallocCString(character_.GetUuid().ToString().c_str());
    if (character_.GetService() != nullptr) {
        outCharacteristic.serviceUuid = MallocCString(character_.GetService()->GetUuid().ToString().c_str());
    }
    size_t valueSize = 0;
    uint8_t* valueData = character_.GetValue(&valueSize).get();

    CArrUI8 arr {};
    arr.head = valueData;
    arr.size = static_cast<int64_t>(valueSize);
    outCharacteristic.characteristicValue = arr;

    outCharacteristic.properties = ConvertGattPropertiesToCJ(character_.GetProperties());
    outCharacteristic.descriptors = Convert2CArrBLEDescriptor(character_.GetDescriptors());

    if (callbackCopy != nullptr) {
        callbackCopy(outCharacteristic);
    }
    FreeNativeBLECharacteristic(outCharacteristic);
}

void FfiGattClientCallback::OnCharacteristicReadResult(const GattCharacteristic& characteristic, int ret)
{
    HILOGI("UUID: %{public}s, ret: %{public}d", characteristic.GetUuid().ToString().c_str(), ret);
    std::function<void(RetNativeBLECharacteristic)> callbackCopy;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        callbackCopy = readCharacteristicFunc;
    }
    RetNativeBLECharacteristic res {};
    res.data = ConvertBLECharacteristicToCJ(const_cast<GattCharacteristic&>(characteristic));
    res.code = ret;
    if (callbackCopy != nullptr) {
        callbackCopy(res);
    }
    FreeNativeBLECharacteristic(res.data);
}

void FfiGattClientCallback::OnCharacteristicWriteResult(const GattCharacteristic& characteristic, int ret)
{
    HILOGI("UUID: %{public}s, ret: %{public}d", characteristic.GetUuid().ToString().c_str(), ret);
    std::function<void(int32_t)> callbackCopy;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        callbackCopy = writeCharacteristicFunc;
    }
    if (callbackCopy != nullptr) {
        callbackCopy(ret);
    }
}

void FfiGattClientCallback::OnDescriptorReadResult(const GattDescriptor& descriptor, int ret)
{
    HILOGI("UUID: %{public}s, ret: %{public}d", descriptor.GetUuid().ToString().c_str(), ret);
    std::function<void(RetNativeBLEDescriptor)> callbackCopy;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        callbackCopy = readDescriptorFunc;
    }
    RetNativeBLEDescriptor res {};
    res.data = ConvertBLEDescriptorToCJ(const_cast<GattDescriptor&>(descriptor));
    res.code = ret;
    if (callbackCopy != nullptr) {
        callbackCopy(res);
    }
    FreeNativeBLEDescriptor(res.data);
}

void FfiGattClientCallback::OnDescriptorWriteResult(const GattDescriptor& descriptor, int ret)
{
    HILOGI("UUID: %{public}s, ret: %{public}d", descriptor.GetUuid().ToString().c_str(), ret);
    std::function<void(int32_t)> callbackCopy;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        callbackCopy = writeDescriptorValueFunc;
    }
    if (callbackCopy != nullptr) {
        callbackCopy(ret);
    }
}

void FfiGattClientCallback::OnConnectionStateChanged(int connectionState, int ret)
{
    std::function<void(NativeBLEConnectionChangeState)> callbackCopy;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        callbackCopy = bleConnectionStateChangeFunc;
    }
    int connectState_ = connectionState;

    NativeBLEConnectionChangeState outState {};

    outState.deviceId = MallocCString(deviceAddr_.c_str());
    outState.state = GetProfileConnectionState(connectState_);

    if (callbackCopy != nullptr) {
        callbackCopy(outState);
    }
    free(outState.deviceId);
    outState.deviceId = nullptr;
}

void FfiGattClientCallback::OnMtuUpdate(int mtu, int ret)
{
    std::function<void(int32_t)> callbackCopy;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        callbackCopy = bleMtuChangeFunc;
    }
    if (callbackCopy != nullptr) {
        callbackCopy(mtu);
    }
}
void FfiGattClientCallback::OnSetNotifyCharacteristic(const GattCharacteristic& characteristic, int status)
{
    HILOGI("UUID: %{public}s, ret: %{public}d", characteristic.GetUuid().ToString().c_str(), status);
    std::function<void(int32_t)> notificationCopy;
    std::function<void(int32_t)> indicationCopy;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        notificationCopy = characteristicChangeNotificationFunc;
        indicationCopy = characteristicChangeIndicationFunc;
    }
    if (notificationCopy != nullptr) {
        notificationCopy(status);
    }
    if (indicationCopy != nullptr) {
        indicationCopy(status);
    }
}

void FfiGattClientCallback::RegisterBLECharacteristicChangeFunc(std::function<void(NativeBLECharacteristic)> cjCallback)
{
    std::lock_guard<std::mutex> lock(mtx_);
    bleCharacteristicChangeFunc = cjCallback;
}

void FfiGattClientCallback::RegisterBLEConnectionStateChangeFunc(
    std::function<void(NativeBLEConnectionChangeState)> cjCallback)
{
    std::lock_guard<std::mutex> lock(mtx_);
    bleConnectionStateChangeFunc = cjCallback;
}

void FfiGattClientCallback::RegisterBLEMtuChangeFunc(std::function<void(int32_t)> cjCallback)
{
    std::lock_guard<std::mutex> lock(mtx_);
    bleMtuChangeFunc = cjCallback;
}

void FfiGattClientCallback::RegisterGetRemoteRssicallback(std::function<void(RetDataI32)> cjCallback)
{
    std::lock_guard<std::mutex> lock(mtx_);
    getRssiValueFunc = cjCallback;
}

void FfiGattClientCallback::RegisterReadCharacteristicCallback(
    std::function<void(RetNativeBLECharacteristic)> cjCallback)
{
    std::lock_guard<std::mutex> lock(mtx_);
    readCharacteristicFunc = cjCallback;
}

void FfiGattClientCallback::RegisterReadDescriptorCallback(std::function<void(RetNativeBLEDescriptor)> cjCallback)
{
    std::lock_guard<std::mutex> lock(mtx_);
    readDescriptorFunc = cjCallback;
}
void FfiGattClientCallback::RegisterWriteCharacteristicCallback(std::function<void(int32_t)> cjCallback)
{
    std::lock_guard<std::mutex> lock(mtx_);
    writeCharacteristicFunc = cjCallback;
}

void FfiGattClientCallback::RegisterWriteDescriptorCallback(std::function<void(int32_t)> cjCallback)
{
    std::lock_guard<std::mutex> lock(mtx_);
    writeDescriptorValueFunc = cjCallback;
}

void FfiGattClientCallback::RegisterCharacteristicChangeNotificationCallback(std::function<void(int32_t)> cjCallback)
{
    std::lock_guard<std::mutex> lock(mtx_);
    characteristicChangeNotificationFunc = cjCallback;
}

void FfiGattClientCallback::RegisterCharacteristicChangeIndicationCallback(std::function<void(int32_t)> cjCallback)
{
    std::lock_guard<std::mutex> lock(mtx_);
    characteristicChangeIndicationFunc = cjCallback;
}

} // namespace CJBluetoothBle
} // namespace CJSystemapi
} // namespace OHOS