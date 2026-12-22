/**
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

#ifndef LOG_TAG
#define LOG_TAG "bt_fuzz_c_adapter_gatts"
#endif

#include "c_adapter_gatt_server_fuzzer.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

#include "c_adapter_fuzz_utils.h"
#include "bluetooth_log.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "ohos_bt_gatt_server.h"

namespace OHOS {
namespace Bluetooth {
namespace CAdapterFuzz {
namespace {

constexpr int OP_COUNT = 10;
constexpr int OPS_PER_INPUT = 4;
constexpr int SERVER_ID_LIMIT = MAX_GATT_APPLICATION;
constexpr int SERVICE_HANDLE_LIMIT = MAX_GATT_SERVICE;
constexpr int INVALID_SERVER_ID = -1;
constexpr int INVALID_SERVICE_HANDLE = -1;
constexpr int INVALID_CONN_ID = -1;
constexpr int ATTR_NUMBER_MAX = MAX_GATT_SERVICE;
constexpr int PROPERTIES_MAX = 0xFF;
constexpr int PERMISSIONS_MAX = 0xFF;
constexpr int SEC_ACT_MAX = 3;
constexpr int VALUE_LEN_MAX = MAX_CHARACTERISTIC_VALUE_LEN;
constexpr int EX_ATTR_COUNT = 3;
constexpr int EX_UUID_LEN = 16;
constexpr int EX_VALUE_LEN = 4;

std::string MakeServerUuid(FuzzedDataProvider &provider)
{
    return MakeUuidString(provider);
}

int RegisterServer(FuzzedDataProvider &provider)
{
    std::string text = MakeServerUuid(provider);
    BtUuid appUuid = MakeBtUuid(text);
    // The return value is only a status code; the real server id arrives in registerServerCb.
    int status = BleGattsRegister(appUuid);
    int serverId = status == OHOS_BT_STATUS_SUCCESS ? LastRegisteredServerId() : INVALID_SERVER_ID;
    HILOGI("BleGattsRegister status: %{public}d serverId: %{public}d", status, serverId);
    return serverId;
}

void OpAddService(FuzzedDataProvider &provider, int serverId)
{
    std::string text = provider.ConsumeBool() ? MakeUuidString(provider) : MakeInvalidUuidString(provider);
    BtUuid uuid = MakeBtUuid(text);
    bool isPrimary = provider.ConsumeBool();
    int number = provider.ConsumeIntegralInRange<int>(0, ATTR_NUMBER_MAX);
    int ret = BleGattsAddService(serverId, uuid, isPrimary, number);
    int invalidRet = BleGattsAddService(INVALID_SERVER_ID, uuid, isPrimary, number);
    HILOGI("BleGattsAddService ret: %{public}d invalid: %{public}d", ret, invalidRet);
}

void OpAddCharacteristic(FuzzedDataProvider &provider, int serverId)
{
    std::string text = provider.ConsumeBool() ? MakeUuidString(provider) : MakeInvalidUuidString(provider);
    BtUuid uuid = MakeBtUuid(text);
    int handle = provider.ConsumeIntegralInRange<int>(0, SERVICE_HANDLE_LIMIT);
    int properties = provider.ConsumeIntegralInRange<int>(0, PROPERTIES_MAX);
    int permissions = provider.ConsumeIntegralInRange<int>(0, PERMISSIONS_MAX);
    int ret = BleGattsAddCharacteristic(serverId, handle, uuid, properties, permissions);
    int invalidRet = BleGattsAddCharacteristic(serverId, INVALID_SERVICE_HANDLE, uuid, properties, permissions);
    HILOGI("BleGattsAddCharacteristic ret: %{public}d invalid: %{public}d", ret, invalidRet);
}

void OpAddDescriptor(FuzzedDataProvider &provider, int serverId)
{
    std::string text = provider.ConsumeBool() ? MakeUuidString(provider) : MakeInvalidUuidString(provider);
    BtUuid uuid = MakeBtUuid(text);
    int handle = provider.ConsumeIntegralInRange<int>(0, SERVICE_HANDLE_LIMIT);
    int permissions = provider.ConsumeIntegralInRange<int>(0, PERMISSIONS_MAX);
    int ret = BleGattsAddDescriptor(serverId, handle, uuid, permissions);
    HILOGI("BleGattsAddDescriptor ret: %{public}d", ret);
}

void OpServiceControl(FuzzedDataProvider &provider, int serverId)
{
    int handle = provider.ConsumeIntegralInRange<int>(0, SERVICE_HANDLE_LIMIT - 1);
    int startRet = BleGattsStartService(serverId, handle);
    int stopRet = BleGattsStopService(serverId, handle);
    int deleteRet = BleGattsDeleteService(serverId, handle);
    int clearRet = BleGattsClearServices(serverId);
    int includeRet = BleGattsAddIncludedService(serverId, handle, handle);
    int invalidRet = BleGattsStartService(serverId, INVALID_SERVICE_HANDLE);
    HILOGI("service start: %{public}d stop: %{public}d delete: %{public}d clear: %{public}d include: %{public}d",
        startRet, stopRet, deleteRet, clearRet, includeRet);
    HILOGI("service invalid start: %{public}d", invalidRet);
}

void OpSendResponse(FuzzedDataProvider &provider, int serverId)
{
    std::array<char, VALUE_LEN_MAX> value {};
    auto bytes = provider.ConsumeBytes<char>(VALUE_LEN_MAX);
    for (size_t i = 0; i < bytes.size(); i++) {
        value[i] = bytes[i];
    }
    GattsSendRspParam param {};
    param.connectId = provider.ConsumeIntegral<int>();
    param.status = provider.ConsumeIntegral<int>();
    param.attrHandle = provider.ConsumeIntegral<int>();
    param.valueLen = static_cast<int>(bytes.size());
    param.value = bytes.empty() ? nullptr : value.data();
    int ret = BleGattsSendResponse(serverId, &param);
    int nullRet = BleGattsSendResponse(serverId, nullptr);
    HILOGI("BleGattsSendResponse ret: %{public}d null: %{public}d", ret, nullRet);
}

void OpSendIndication(FuzzedDataProvider &provider, int serverId)
{
    std::array<char, VALUE_LEN_MAX> value {};
    auto bytes = provider.ConsumeBytes<char>(VALUE_LEN_MAX);
    for (size_t i = 0; i < bytes.size(); i++) {
        value[i] = bytes[i];
    }
    GattsSendIndParam param {};
    param.connectId = provider.ConsumeIntegral<int>();
    param.attrHandle = provider.ConsumeIntegral<int>();
    param.confirm = provider.ConsumeBool() ? 1 : 0;
    param.valueLen = static_cast<int>(bytes.size());
    param.value = bytes.empty() ? nullptr : value.data();
    int ret = BleGattsSendIndication(serverId, &param);
    int nullRet = BleGattsSendIndication(serverId, nullptr);
    HILOGI("BleGattsSendIndication ret: %{public}d null: %{public}d", ret, nullRet);
}

void OpConnectAndSecurity(FuzzedDataProvider &provider, int serverId)
{
    BdAddr addr = MakeBdAddr(provider);
    int secAct = provider.ConsumeIntegralInRange<int>(0, SEC_ACT_MAX);
    // A real connect would page a random peer; keep it on the validation path while BLE is on.
    int connectServerId = IsBleEnabled() ? INVALID_SERVER_ID : serverId;
    int connRet = BleGattsConnect(connectServerId, addr);
    int discRet = BleGattsDisconnect(connectServerId, addr, INVALID_CONN_ID);
    int secRet = BleGattsSetEncryption(addr, static_cast<BleSecAct>(secAct));
    int invalidConnRet = BleGattsConnect(INVALID_SERVER_ID, addr);
    HILOGI("gatts connect: %{public}d disconnect: %{public}d security: %{public}d invalid: %{public}d",
        connRet, discRet, secRet, invalidConnRet);
}

void OpExtendedService(FuzzedDataProvider &provider, int serverId)
{
    std::array<BleGattAttr, EX_ATTR_COUNT> attrs {};
    std::array<std::array<unsigned char, EX_VALUE_LEN>, EX_ATTR_COUNT> values {};
    for (int i = 0; i < EX_ATTR_COUNT; i++) {
        attrs[i].attrType = OHOS_BLE_ATTRIB_TYPE_CHAR;
        attrs[i].permission = provider.ConsumeIntegral<unsigned int>();
        attrs[i].uuidType = OHOS_UUID_TYPE_128_BIT;
        for (int j = 0; j < EX_VALUE_LEN; j++) {
            values[i][j] = provider.ConsumeIntegral<unsigned char>();
        }
        attrs[i].uuid[0] = 0;
        attrs[i].value = values[i].data();
        attrs[i].valLen = EX_VALUE_LEN;
        attrs[i].properties = provider.ConsumeIntegral<unsigned char>();
    }
    BleGattService service {};
    service.attrNum = EX_ATTR_COUNT;
    service.attrList = attrs.data();
    int handle = INVALID_SERVICE_HANDLE;
    int startRet = BleGattsStartServiceEx(&handle, &service);
    int stopRet = BleGattsStopServiceEx(handle);
    HILOGI("gatts extended start: %{public}d stop: %{public}d", startRet, stopRet);
}

void CleanupServer(int serverId)
{
    if (serverId < 0) {
        return;
    }
    for (int handle = 0; handle < SERVICE_HANDLE_LIMIT; handle++) {
        int ret = BleGattsDeleteService(serverId, handle);
        HILOGD("cleanup delete service handle: %{public}d ret: %{public}d", handle, ret);
    }
    int unregisterRet = BleGattsUnRegister(serverId);
    HILOGI("BleGattsUnRegister ret: %{public}d", unregisterRet);
}

}  // namespace

void RunServerOps(FuzzedDataProvider &provider)
{
    int serverId = RegisterServer(provider);
    using OpHandler = std::function<void(FuzzedDataProvider &)>;
    const std::array<OpHandler, OP_COUNT> ops = {
        [serverId](FuzzedDataProvider &p) { OpAddService(p, serverId); },
        [serverId](FuzzedDataProvider &p) { OpAddCharacteristic(p, serverId); },
        [serverId](FuzzedDataProvider &p) { OpAddDescriptor(p, serverId); },
        [serverId](FuzzedDataProvider &p) { OpServiceControl(p, serverId); },
        [serverId](FuzzedDataProvider &p) { OpSendResponse(p, serverId); },
        [serverId](FuzzedDataProvider &p) { OpSendIndication(p, serverId); },
        [serverId](FuzzedDataProvider &p) { OpConnectAndSecurity(p, serverId); },
        [serverId](FuzzedDataProvider &p) { OpExtendedService(p, serverId); },
        [](FuzzedDataProvider &p) { OpServiceControl(p, INVALID_SERVER_ID); },
        [](FuzzedDataProvider &p) { OpAddService(p, INVALID_SERVER_ID); },
    };
    int first = provider.ConsumeIntegralInRange<int>(0, OP_COUNT - 1);
    for (int i = 0; i < OPS_PER_INPUT; i++) {
        ops[(first + i) % OP_COUNT](provider);
    }
    CleanupServer(serverId);
}

bool FuzzCAdapterGattServer(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < MIN_INPUT_LEN) {
        return false;
    }
    FuzzedDataProvider provider(data, size);
    RegisterAllCallbacks();
    RunServerOps(provider);
    UnregisterAllCallbacks();
    return true;
}

}  // namespace CAdapterFuzz
}  // namespace Bluetooth
}  // namespace OHOS

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    OHOS::Bluetooth::CAdapterFuzz::Initialize(true);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    OHOS::Bluetooth::CAdapterFuzz::FuzzCAdapterGattServer(data, size);
    return 0;
}
