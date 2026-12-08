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

#ifndef LOG_TAG
#define LOG_TAG "bt_fuzz_c_adapter"
#endif

#include "c_adapter_fuzz_utils.h"

#include <algorithm>
#include <cstring>
#include <unistd.h>

#include "bluetooth_access_token_mock.h"
#include "bluetooth_log.h"

namespace OHOS {
namespace Bluetooth {
namespace CAdapterFuzz {
namespace {

constexpr size_t UUID_HYPHEN_BYTE_1 = 4;
constexpr size_t UUID_HYPHEN_BYTE_2 = 6;
constexpr size_t UUID_HYPHEN_BYTE_3 = 8;
constexpr size_t UUID_HYPHEN_BYTE_4 = 10;
constexpr size_t UUID_VERSION_BYTE_INDEX = 6;
constexpr size_t UUID_VARIANT_BYTE_INDEX = 8;
constexpr uint8_t UUID_CLOCK_SEQ_MASK = 0x3F;
constexpr uint8_t UUID_CLOCK_SEQ_VALUE = 0x80;
constexpr uint8_t UUID_VERSION_MASK = 0x0F;
constexpr uint8_t UUID_VERSION_VALUE = 0x40;
constexpr char HEX_DIGITS[] = "0123456789abcdef";
constexpr int HEX_SHIFT = 4;
constexpr int HEX_MASK = 0x0F;
constexpr int ENABLE_WAIT_SECONDS = 2;
constexpr int MAX_CHAIN_DEPTH = 4;
constexpr int ATTR_NUMBER = 3;
constexpr int CHAR_PROPERTIES = 0x02;
constexpr int CHAR_PERMISSIONS = 0x02;
constexpr int DESC_PERMISSIONS = 0x02;
constexpr int MAX_INVALID_UUID_INDEX = 3;
constexpr int INVALID_UUID_POOL_SIZE = MAX_INVALID_UUID_INDEX + 1;
constexpr int ADDRESS_POOL_INDEX_MAX = 3;
constexpr int MAX_APP_TYPE = 2;
constexpr int MAX_ADV_TYPE = 4;
constexpr int MAX_ADV_FILTER_POLICY = 2;
constexpr int MAX_UINT8_VALUE = 0xFF;
constexpr uint8_t RPA_ADDR_TOP_NIBBLE_MASK = 0xC0;
constexpr uint8_t RPA_ADDR_TOP_NIBBLE_VALUE = 0x40;

constexpr size_t UUID_POOL_SERVICE_INDEX = 0;
constexpr size_t UUID_POOL_CHAR_INDEX = 1;
constexpr size_t UUID_POOL_DESC_INDEX = 2;

const char UUID_POOL[UUID_POOL_SIZE][UUID_STRING_SIZE] = {
    "0000fff0-0000-1000-8000-00805f9b34fb",
    "12345678-1234-5678-1234-56789abcdef0",
    "0000ffe1-0000-1000-8000-00805f9b34fb",
    "f000aa01-0451-4000-b000-000000000000",
};

const char INVALID_UUID_POOL[INVALID_UUID_POOL_SIZE][INVALID_UUID_LEN_SHORT + 1] = {
    "",
    "zz",
    "12",
    "00",
};

const char ADDRESS_POOL[][ADDR_STRING_LEN] = {
    "00:11:22:33:44:55",
    "AA:BB:CC:DD:EE:FF",
    "12:34:56:78:9A:BC",
};

const char FILTER_NAME[] = "fuzzDev";
const char ACTIVE_DEVICE_ID[] = "fuzzdev";
const char SPP_NAME[] = "fuzzSpp";

BtGattCallbacks g_gattCallbacks {};
BtGattServerCallbacks g_serverCallbacks {};
BtGattClientCallbacks g_clientCallbacks {};
BtGapCallBacks g_gapCallbacks {};
BtSocketConnectionCallback g_socketCallbacks {};
BleScanCallbacks g_scanCallbacks {};
bool g_gapRegistered = false;
int32_t g_registeredServerId = -1;
bool g_partialAdvIdReport = false;
constexpr int ADV_IDS_PARTIAL = MAX_BLE_ADV_NUM / 2;
int g_chainDepth = 0;
int32_t g_scannerId = -1;

void AppendByteHex(std::string &text, uint8_t value)
{
    text.push_back(HEX_DIGITS[(value >> HEX_SHIFT) & HEX_MASK]);
    text.push_back(HEX_DIGITS[value & HEX_MASK]);
}

std::string BuildUuidText(const uint8_t *bytes)
{
    std::string text;
    text.reserve(UUID_STRING_LEN);
    for (size_t i = 0; i < UUID_BYTE_COUNT; i++) {
        if (i == UUID_HYPHEN_BYTE_1 || i == UUID_HYPHEN_BYTE_2 ||
            i == UUID_HYPHEN_BYTE_3 || i == UUID_HYPHEN_BYTE_4) {
            text.push_back('-');
        }
        AppendByteHex(text, bytes[i]);
    }
    return text;
}

void OnAdvEnable(int advId, int status)
{
    HILOGI("advEnableCb advId: %{public}d status: %{public}d", advId, status);
}

void OnAdvDisable(int advId, int status)
{
    HILOGI("advDisableCb advId: %{public}d status: %{public}d", advId, status);
}

void OnAdvData(int advId, int status)
{
    HILOGI("advDataCb advId: %{public}d status: %{public}d", advId, status);
}

void OnAdvUpdate(int advId, int status)
{
    HILOGI("advUpdateCb advId: %{public}d status: %{public}d", advId, status);
}

void OnSecurityRespond(const BdAddr *bdAddr)
{
    HILOGI("securityRespondCb addr: %{public}s", bdAddr == nullptr ? "null" : "valid");
}

void OnAdvEnableEx(int advId, int status)
{
    HILOGI("onEnableExCb advId: %{public}d status: %{public}d", advId, status);
}

void OnAdvDisableEx(int advId, int status)
{
    HILOGI("onDisableExCb advId: %{public}d status: %{public}d", advId, status);
}

void OnAdvChange(int advId, int status)
{
    HILOGI("advChangeCb advId: %{public}d status: %{public}d", advId, status);
}

// Invoked synchronously by CheckAdvIdInUse: echo a bounded id list so the caller's
// validation loop is exercised with both in-use and free handles.
void OnAdvIdReachMax(int *buffer, int maxBufferSize, int *bufferSize)
{
    if (buffer == nullptr || bufferSize == nullptr || maxBufferSize <= 0) {
        return;
    }
    // Report every slot as in-use by default: lying to CheckAdvIdInUse would make the
    // product orphan live advertisements. The partial list is only enabled around the
    // driver's own handle-table exercise, where the slots hold driver-owned callbacks.
    int reported = g_partialAdvIdReport ? ADV_IDS_PARTIAL : maxBufferSize;
    if (reported > maxBufferSize) {
        reported = maxBufferSize;
    }
    for (int i = 0; i < reported; i++) {
        buffer[i] = i;
    }
    *bufferSize = reported;
}

void OnScanResult(BtScanResultData *scanResult)
{
    HILOGI("scanResultCb result: %{public}s", scanResult == nullptr ? "null" : "valid");
}

void OnScanStateChange(int32_t resultCode, bool isStartScan)
{
    HILOGI("scanStateChangeCb code: %{public}d start: %{public}d", resultCode, isStartScan);
}

void OnLpDeviceInfo(BtUuid *uuid, int32_t type, uint8_t *data, uint32_t dataSize)
{
    HILOGI("lpDeviceInfoCb type: %{public}d size: %{public}u", type, dataSize);
}

void OnServerRegistered(int status, int serverId, BtUuid *appUuid)
{
    HILOGI("registerServerCb status: %{public}d serverId: %{public}d", status, serverId);
    if (status != OHOS_BT_STATUS_SUCCESS || appUuid == nullptr || g_chainDepth >= MAX_CHAIN_DEPTH) {
        return;
    }
    g_registeredServerId = serverId;
    g_chainDepth++;
    std::string text = UUID_POOL[UUID_POOL_SERVICE_INDEX];
    BtUuid serviceUuid = MakeBtUuid(text);
    int ret = BleGattsAddService(serverId, serviceUuid, true, ATTR_NUMBER);
    HILOGI("registerServerCb chain add service ret: %{public}d", ret);
    g_chainDepth--;
}

void OnServerConnected(int connId, int serverId, const BdAddr *bdAddr)
{
    HILOGI("connectServerCb connId: %{public}d serverId: %{public}d", connId, serverId);
}

void OnServerDisconnected(int connId, int serverId, const BdAddr *bdAddr)
{
    HILOGI("disconnectServerCb connId: %{public}d serverId: %{public}d", connId, serverId);
}

void OnServiceAdded(int status, int serverId, BtUuid *uuid, int srvcHandle)
{
    HILOGI("serviceAddCb status: %{public}d serverId: %{public}d handle: %{public}d",
        status, serverId, srvcHandle);
    if (status != OHOS_BT_STATUS_SUCCESS || uuid == nullptr || g_chainDepth >= MAX_CHAIN_DEPTH) {
        return;
    }
    g_chainDepth++;
    std::string text = UUID_POOL[UUID_POOL_CHAR_INDEX];
    BtUuid charUuid = MakeBtUuid(text);
    int ret = BleGattsAddCharacteristic(serverId, srvcHandle, charUuid, CHAR_PROPERTIES, CHAR_PERMISSIONS);
    HILOGI("serviceAddCb chain add characteristic ret: %{public}d", ret);
    g_chainDepth--;
}

void OnIncludeServiceAdded(int status, int serverId, int srvcHandle, int includeSrvcHandle)
{
    HILOGI("includeServiceAddCb status: %{public}d serverId: %{public}d", status, serverId);
}

void OnCharacteristicAdded(int status, int serverId, BtUuid *uuid, int srvcHandle, int characteristicHandle)
{
    HILOGI("characteristicAddCb status: %{public}d handle: %{public}d", status, characteristicHandle);
    if (status != OHOS_BT_STATUS_SUCCESS || uuid == nullptr || g_chainDepth >= MAX_CHAIN_DEPTH) {
        return;
    }
    g_chainDepth++;
    std::string text = UUID_POOL[UUID_POOL_DESC_INDEX];
    BtUuid descUuid = MakeBtUuid(text);
    int ret = BleGattsAddDescriptor(serverId, srvcHandle, descUuid, DESC_PERMISSIONS);
    HILOGI("characteristicAddCb chain add descriptor ret: %{public}d", ret);
    g_chainDepth--;
}

void OnDescriptorAdded(int status, int serverId, BtUuid *uuid, int srvcHandle, int descriptorHandle)
{
    HILOGI("descriptorAddCb status: %{public}d handle: %{public}d", status, descriptorHandle);
    if (status != OHOS_BT_STATUS_SUCCESS || uuid == nullptr || g_chainDepth >= MAX_CHAIN_DEPTH) {
        return;
    }
    g_chainDepth++;
    int ret = BleGattsStartService(serverId, srvcHandle);
    HILOGI("descriptorAddCb chain start service ret: %{public}d", ret);
    g_chainDepth--;
}

void OnServiceStart(int status, int serverId, int srvcHandle)
{
    HILOGI("serviceStartCb status: %{public}d handle: %{public}d", status, srvcHandle);
}

void OnServiceStop(int status, int serverId, int srvcHandle)
{
    HILOGI("serviceStopCb status: %{public}d handle: %{public}d", status, srvcHandle);
}

void OnServiceDelete(int status, int serverId, int srvcHandle)
{
    HILOGI("serviceDeleteCb status: %{public}d handle: %{public}d", status, srvcHandle);
}

void OnRequestRead(BtReqReadCbPara readPara)
{
    HILOGI("requestReadCb connId: %{public}d handle: %{public}d", readPara.connId, readPara.attrHandle);
}

void OnRequestWrite(BtReqWriteCbPara writePara)
{
    HILOGI("requestWriteCb connId: %{public}d length: %{public}d", writePara.connId, writePara.length);
}

void OnResponseConfirmation(int status, int handle)
{
    HILOGI("responseConfirmationCb status: %{public}d handle: %{public}d", status, handle);
}

void OnIndicationSent(int connId, int status)
{
    HILOGI("indicationSentCb connId: %{public}d status: %{public}d", connId, status);
}

void OnMtuChange(int connId, int mtu)
{
    HILOGI("mtuChangeCb connId: %{public}d mtu: %{public}d", connId, mtu);
}

void OnClientConnectionState(int clientId, int connectionState, int status)
{
    HILOGI("ConnectionStateCb clientId: %{public}d state: %{public}d", clientId, connectionState);
}

void OnClientConnectParaUpdate(int clientId, int interval, int latency, int timeout, int status)
{
    HILOGI("connectParaUpdateCb clientId: %{public}d interval: %{public}d", clientId, interval);
}

void OnClientSearchServiceComplete(int clientId, int status)
{
    HILOGI("searchServiceCompleteCb clientId: %{public}d status: %{public}d", clientId, status);
}

void OnClientReadCharacteristic(int clientId, BtGattReadData *readData, int status)
{
    HILOGI("readCharacteristicCb clientId: %{public}d status: %{public}d", clientId, status);
}

void OnClientWriteCharacteristic(int clientId, BtGattCharacteristic *characteristic, int status)
{
    HILOGI("writeCharacteristicCb clientId: %{public}d status: %{public}d", clientId, status);
}

void OnClientReadDescriptor(int clientId, BtGattReadData *readData, int status)
{
    HILOGI("readDescriptorCb clientId: %{public}d status: %{public}d", clientId, status);
}

void OnClientWriteDescriptor(int clientId, BtGattDescriptor *descriptor, int status)
{
    HILOGI("writeDescriptorCb clientId: %{public}d status: %{public}d", clientId, status);
}

void OnClientConfigureMtu(int clientId, int mtuSize, int status)
{
    HILOGI("configureMtuSizeCb clientId: %{public}d mtu: %{public}d", clientId, mtuSize);
}

void OnClientRegisterNotification(int clientId, int status)
{
    HILOGI("registerNotificationCb clientId: %{public}d status: %{public}d", clientId, status);
}

void OnClientNotification(int clientId, BtGattReadData *notifyData, int status)
{
    HILOGI("notificationCb clientId: %{public}d status: %{public}d", clientId, status);
}

void OnClientServiceChange(int clientId)
{
    HILOGI("serviceChangeCb clientId: %{public}d", clientId);
}

void OnGapStateChange(int transport, int status)
{
    HILOGI("stateChangeCallback transport: %{public}d status: %{public}d", transport, status);
}

void OnGapAclStateChange(const BdAddr *bdAddr, GapAclState state, unsigned int reason)
{
    HILOGI("aclStateChangedCallback state: %{public}d reason: %{public}u",
        static_cast<int>(state), reason);
}

void OnGapScanModeChange(int mode)
{
    HILOGI("scanModeChangedCallback mode: %{public}d", mode);
}

void OnGapPairStatusChange(const BdAddr *bdAddr, int status)
{
    HILOGI("pairStatusChangedCallback status: %{public}d", status);
}

void OnGapDeviceNameChange(const unsigned char *deviceName, unsigned char length)
{
    HILOGI("deviceNameChangedCallback length: %{public}d", length);
}

void OnGapDeviceAddrChange(const BdAddr *bdAddr)
{
    HILOGI("deviceAddrChangedCallback addr: %{public}s", bdAddr == nullptr ? "null" : "valid");
}

void OnGapPairRequested(const BdAddr *bdAddr, int transport)
{
    HILOGI("pairRequestedCallback transport: %{public}d", transport);
}

void OnGapPairConfirmed(const BdAddr *bdAddr, int transport, int reqType, int number)
{
    HILOGI("pairConfirmedCallback number: %{public}d", number);
}

void OnGapDiscoveryStateChange(int status)
{
    HILOGI("discoveryStateChangedCallback status: %{public}d", status);
}

void OnGapDiscoveryResult(const BdAddr *bdAddr)
{
    HILOGI("discoveryResultCallback addr: %{public}s", bdAddr == nullptr ? "null" : "valid");
}

void OnGapRemoteUuidChange(const BdAddr *bdAddr, BtUuid uuid)
{
    HILOGI("remoteUuidChangedCallback len: %{public}d", static_cast<int>(uuid.uuidLen));
}

void OnGapRemoteNameChange(const BdAddr *bdAddr, const unsigned char *deviceName, unsigned char length)
{
    HILOGI("remoteNameChangedCallback length: %{public}d", length);
}

void OnGapRemoteAliasChange(const BdAddr *bdAddr, const unsigned char *alias, unsigned char length)
{
    HILOGI("remoteAliasChangedCallback length: %{public}d", length);
}

void OnGapRemoteCodChange(const BdAddr *bdAddr, int cod)
{
    HILOGI("remoteCodChangedCallback cod: %{public}d", cod);
}

void OnGapRemoteBatteryLevelChange(const BdAddr *bdAddr, int batteryLevel)
{
    HILOGI("remoteBatteryLevelChangedCallback level: %{public}d", batteryLevel);
}

void OnGapReadRemoteRssiEvent(const BdAddr *bdAddr, int rssi, int status)
{
    HILOGI("readRemoteRssiEventCallback rssi: %{public}d", rssi);
}

void OnGapIsAcceptConnOnSafeMode(const BdAddr *bdAddr, bool *res)
{
    HILOGI("isAcceptConnOnSafeModeCallback addr: %{public}s", bdAddr == nullptr ? "null" : "valid");
    if (res != nullptr) {
        *res = true;
    }
}

void OnSocketConnState(const BdAddr *bdAddr, BtUuid uuid, int status, int result)
{
    HILOGI("connStateCb status: %{public}d result: %{public}d", status, result);
}

void OnSocketBleConnState(const BdAddr *bdAddr, int psm, int status, int result)
{
    HILOGI("bleConnStateCb psm: %{public}d status: %{public}d", psm, status);
}

void InitGattCallbacks()
{
    g_gattCallbacks.advEnableCb = OnAdvEnable;
    g_gattCallbacks.advDisableCb = OnAdvDisable;
    g_gattCallbacks.advDataCb = OnAdvData;
    g_gattCallbacks.advUpdateCb = OnAdvUpdate;
    g_gattCallbacks.securityRespondCb = OnSecurityRespond;
    g_gattCallbacks.onEnableExCb = OnAdvEnableEx;
    g_gattCallbacks.onDisableExCb = OnAdvDisableEx;
    g_gattCallbacks.advChangeCb = OnAdvChange;
    g_gattCallbacks.advIdReachMaxCb = OnAdvIdReachMax;
}

void InitServerCallbacks()
{
    g_serverCallbacks.registerServerCb = OnServerRegistered;
    g_serverCallbacks.connectServerCb = OnServerConnected;
    g_serverCallbacks.disconnectServerCb = OnServerDisconnected;
    g_serverCallbacks.serviceAddCb = OnServiceAdded;
    g_serverCallbacks.includeServiceAddCb = OnIncludeServiceAdded;
    g_serverCallbacks.characteristicAddCb = OnCharacteristicAdded;
    g_serverCallbacks.descriptorAddCb = OnDescriptorAdded;
    g_serverCallbacks.serviceStartCb = OnServiceStart;
    g_serverCallbacks.serviceStopCb = OnServiceStop;
    g_serverCallbacks.serviceDeleteCb = OnServiceDelete;
    g_serverCallbacks.requestReadCb = OnRequestRead;
    g_serverCallbacks.requestWriteCb = OnRequestWrite;
    g_serverCallbacks.responseConfirmationCb = OnResponseConfirmation;
    g_serverCallbacks.indicationSentCb = OnIndicationSent;
    g_serverCallbacks.mtuChangeCb = OnMtuChange;
}

void InitClientCallbacks()
{
    g_clientCallbacks.ConnectionStateCb = OnClientConnectionState;
    g_clientCallbacks.connectParaUpdateCb = OnClientConnectParaUpdate;
    g_clientCallbacks.searchServiceCompleteCb = OnClientSearchServiceComplete;
    g_clientCallbacks.readCharacteristicCb = OnClientReadCharacteristic;
    g_clientCallbacks.writeCharacteristicCb = OnClientWriteCharacteristic;
    g_clientCallbacks.readDescriptorCb = OnClientReadDescriptor;
    g_clientCallbacks.writeDescriptorCb = OnClientWriteDescriptor;
    g_clientCallbacks.configureMtuSizeCb = OnClientConfigureMtu;
    g_clientCallbacks.registerNotificationCb = OnClientRegisterNotification;
    g_clientCallbacks.notificationCb = OnClientNotification;
    g_clientCallbacks.serviceChangeCb = OnClientServiceChange;
}

void InitGapCallbacks()
{
    g_gapCallbacks.stateChangeCallback = OnGapStateChange;
    g_gapCallbacks.aclStateChangedCallbak = OnGapAclStateChange;
    g_gapCallbacks.scanModeChangedCallback = OnGapScanModeChange;
    g_gapCallbacks.pairStatusChangedCallback = OnGapPairStatusChange;
    g_gapCallbacks.deviceNameChangedCallback = OnGapDeviceNameChange;
    g_gapCallbacks.deviceAddrChangedCallback = OnGapDeviceAddrChange;
    g_gapCallbacks.pairRequestedCallback = OnGapPairRequested;
    g_gapCallbacks.pairConfiremedCallback = OnGapPairConfirmed;
    g_gapCallbacks.discoveryStateChangedCallback = OnGapDiscoveryStateChange;
    g_gapCallbacks.discoveryResultCallback = OnGapDiscoveryResult;
    g_gapCallbacks.remoteUuidChangedCallback = OnGapRemoteUuidChange;
    g_gapCallbacks.remoteNameChangedCallback = OnGapRemoteNameChange;
    g_gapCallbacks.remoteAliasChangedCallback = OnGapRemoteAliasChange;
    g_gapCallbacks.remoteCodChangedCallback = OnGapRemoteCodChange;
    g_gapCallbacks.remoteBatteryLevelChangedCallback = OnGapRemoteBatteryLevelChange;
    g_gapCallbacks.readRemoteRssiEventCallback = OnGapReadRemoteRssiEvent;
    g_gapCallbacks.isAcceptConnOnSafeModeCallback = OnGapIsAcceptConnOnSafeMode;
}

void InitSocketCallbacks()
{
    g_socketCallbacks.connStateCb = OnSocketConnState;
    g_socketCallbacks.bleConnStateCb = OnSocketBleConnState;
}

void InitAllCallbacks()
{
    InitGattCallbacks();
    InitServerCallbacks();
    InitClientCallbacks();
    InitGapCallbacks();
    InitSocketCallbacks();
    g_scanCallbacks.scanResultCb = OnScanResult;
    g_scanCallbacks.scanStateChangeCb = OnScanStateChange;
    g_scanCallbacks.lpDeviceInfoCb = OnLpDeviceInfo;
}

void FillBytes(FuzzedDataProvider &provider, unsigned char *dest, size_t maxLen, size_t &outLen)
{
    size_t len = provider.ConsumeIntegralInRange<size_t>(0, maxLen);
    auto bytes = provider.ConsumeBytes<unsigned char>(len);
    outLen = bytes.size();
    for (size_t i = 0; i < outLen; i++) {
        dest[i] = bytes[i];
    }
}

}  // namespace

BtGattCallbacks &GattCallbacks()
{
    return g_gattCallbacks;
}

BtGattServerCallbacks &ServerCallbacks()
{
    return g_serverCallbacks;
}

BtGattClientCallbacks &ClientCallbacks()
{
    return g_clientCallbacks;
}

BtGapCallBacks &GapCallbacks()
{
    return g_gapCallbacks;
}

BtSocketConnectionCallback &SocketCallbacks()
{
    return g_socketCallbacks;
}

BleScanCallbacks &ScanCallbacks()
{
    return g_scanCallbacks;
}

void Initialize(bool enableRadio)
{
    BluetoothAccessTokenMock::SetNativeTokenInfo();
    InitAllCallbacks();
    int ret = InitBtStack();
    HILOGI("InitBtStack ret: %{public}d", ret);
    if (!enableRadio) {
        return;
    }
    if (IsBleEnabled()) {
        HILOGI("ble already enabled");
        return;
    }
    bool bleRet = EnableBle();
    bool btRet = EnableBt();
    HILOGI("EnableBle ret: %{public}d EnableBt ret: %{public}d", bleRet, btRet);
    if (bleRet || btRet) {
        unsigned int remain = sleep(ENABLE_WAIT_SECONDS);
    HILOGI("sleep remaining: %{public}u", remain);
    }
}

void RegisterAllCallbacks()
{
    int gattRet = BleGattRegisterCallbacks(&g_gattCallbacks);
    int serverRet = BleGattsRegisterCallbacks(&g_serverCallbacks);
    HILOGI("register callbacks gatt: %{public}d server: %{public}d", gattRet, serverRet);
    if (!g_gapRegistered) {
        int gapRet = GapRegisterCallbacks(&g_gapCallbacks);
        HILOGI("register gap callbacks ret: %{public}d", gapRet);
        g_gapRegistered = true;
    }
    g_scannerId = -1;
    g_registeredServerId = -1;
    int scannerRet = BleRegisterScanCallbacks(&g_scanCallbacks, &g_scannerId);
    HILOGI("register scan callbacks ret: %{public}d scannerId: %{public}d", scannerRet, g_scannerId);
}

void UnregisterAllCallbacks()
{
    if (g_scannerId >= 0) {
        int ret = BleDeregisterScanCallbacks(g_scannerId);
        HILOGI("deregister scan callbacks ret: %{public}d", ret);
        g_scannerId = -1;
    }
}

int32_t CurrentScannerId()
{
    return g_scannerId;
}

int32_t LastRegisteredServerId()
{
    return g_registeredServerId;
}

void SetPartialAdvIdReport(bool partial)
{
    g_partialAdvIdReport = partial;
}

void ExerciseAdvHelpersOnce()
{
    // Runs before the radio is enabled: no adv queue task can exist yet, which is the only
    // state in which the unlocked adv-handle helpers are safe to call directly.
    AdvOwnAddrParams ownAddr {};
    const uint8_t rpaAddr[BD_ADDR_LEN] = {RPA_ADDR_TOP_NIBBLE_VALUE, 0x11, 0x22, 0x33, 0x44, 0x55};
    for (size_t i = 0; i < BD_ADDR_LEN; i++) {
        ownAddr.addr[i] = rpaAddr[i];
    }
    ownAddr.addrType = BLE_ADDR_RANDOM;
    InitAllCallbacks();
    int registerRet = BleGattRegisterCallbacks(&g_gattCallbacks);
    HILOGI("adv helpers register gatt callbacks ret: %{public}d", registerRet);
    int allocated = -1;
    for (int i = 0; i < MAX_BLE_ADV_NUM; i++) {
        allocated = AllocateAdvHandle();
    }
    SetPartialAdvIdReport(true);
    CheckAdvIdInUse();
    int reused = CheckAndAllocateAdvHandle();
    SetPartialAdvIdReport(false);
    bool timerRet = StartAdvAddrTimer(0, &ownAddr);
    ClearGlobalResource();
    HILOGI("adv helpers allocated: %{public}d reused: %{public}d timer: %{public}d",
        allocated, reused, timerRet);
}

void ClearAdvState()
{
    for (int advId = 0; advId < MAX_BLE_ADV_NUM; advId++) {
        int ret = BleStopAdv(advId);
        HILOGD("cleanup BleStopAdv(%{public}d) ret: %{public}d", advId, ret);
    }
    // With the radio on, BleStopAdv only queues the stop. Clearing the callback table here
    // would make the queued stop find a null callback and leave the advertisement running,
    // so the table is only reset while the radio is off (no queue task can be in flight).
    if (!IsBleEnabled()) {
        ClearGlobalResource();
    }
}

std::string MakeUuidString(FuzzedDataProvider &provider)
{
    std::array<uint8_t, UUID_BYTE_COUNT> bytes {};
    auto consumed = provider.ConsumeBytes<uint8_t>(UUID_BYTE_COUNT);
    for (size_t i = 0; i < consumed.size() && i < UUID_BYTE_COUNT; i++) {
        bytes[i] = consumed[i];
    }
    bytes[UUID_VERSION_BYTE_INDEX] = (bytes[UUID_VERSION_BYTE_INDEX] & UUID_VERSION_MASK) | UUID_VERSION_VALUE;
    bytes[UUID_VARIANT_BYTE_INDEX] = (bytes[UUID_VARIANT_BYTE_INDEX] & UUID_CLOCK_SEQ_MASK) | UUID_CLOCK_SEQ_VALUE;
    return BuildUuidText(bytes.data());
}

std::string MakeInvalidUuidString(FuzzedDataProvider &provider)
{
    size_t index = provider.ConsumeIntegralInRange<size_t>(0, MAX_INVALID_UUID_INDEX);
    return std::string(INVALID_UUID_POOL[index]);
}

BtUuid MakeBtUuid(std::string &storage)
{
    BtUuid uuid;
    uuid.uuidLen = static_cast<unsigned char>(storage.size());
    uuid.uuid = storage.data();
    return uuid;
}

BdAddr MakeBdAddr(FuzzedDataProvider &provider)
{
    BdAddr addr {};
    auto bytes = provider.ConsumeBytes<unsigned char>(BD_ADDR_LEN);
    for (size_t i = 0; i < bytes.size() && i < BD_ADDR_LEN; i++) {
        addr.addr[i] = bytes[i];
    }
    return addr;
}

BdAddr MakeRpaAddr(FuzzedDataProvider &provider)
{
    BdAddr addr = MakeBdAddr(provider);
    addr.addr[0] = (addr.addr[0] & ~RPA_ADDR_TOP_NIBBLE_MASK) | RPA_ADDR_TOP_NIBBLE_VALUE;
    return addr;
}

void FillAdvParams(FuzzedDataProvider &provider, BleAdvParams &params)
{
    params.minInterval = provider.ConsumeIntegralInRange<int>(0, MAX_INTERVAL);
    params.maxInterval = params.minInterval + provider.ConsumeIntegralInRange<int>(0, MAX_INTERVAL);
    params.advType = static_cast<BleAdvType>(provider.ConsumeIntegralInRange<int>(0, MAX_ADV_TYPE));
    params.ownAddrType = provider.ConsumeIntegral<uint8_t>();
    params.peerAddrType = provider.ConsumeIntegral<uint8_t>();
    params.peerAddr = MakeBdAddr(provider);
    params.channelMap = provider.ConsumeIntegralInRange<int>(0, MAX_CHANNEL_MAP);
    params.advFilterPolicy =
        static_cast<BleAdvFilter>(provider.ConsumeIntegralInRange<int>(0, MAX_ADV_FILTER_POLICY));
    params.txPower = provider.ConsumeIntegralInRange<int>(-MAX_DURATION, MAX_DURATION);
    params.duration = provider.ConsumeIntegralInRange<int>(0, MAX_DURATION);
    params.appType = static_cast<BleApplicationType>(provider.ConsumeIntegralInRange<int>(0, MAX_APP_TYPE));
}

void FillRawData(FuzzedDataProvider &provider, StartAdvRawData &rawData,
    std::array<uint8_t, MAX_ADV_DATA_LEN> &advStorage, std::array<uint8_t, MAX_ADV_DATA_LEN> &rspStorage)
{
    size_t advLen = provider.ConsumeIntegralInRange<size_t>(0, MAX_ADV_DATA_LEN);
    auto advBytes = provider.ConsumeBytes<uint8_t>(advLen);
    std::copy(advBytes.begin(), advBytes.end(), advStorage.begin());
    size_t rspLen = provider.ConsumeIntegralInRange<size_t>(0, MAX_ADV_DATA_LEN);
    auto rspBytes = provider.ConsumeBytes<uint8_t>(rspLen);
    std::copy(rspBytes.begin(), rspBytes.end(), rspStorage.begin());
    rawData.advData = advBytes.empty() ? nullptr : advStorage.data();
    rawData.advDataLen = static_cast<unsigned int>(advBytes.size());
    rawData.rspData = rspBytes.empty() ? nullptr : rspStorage.data();
    rawData.rspDataLen = static_cast<unsigned int>(rspBytes.size());
    rawData.advIncludeDeviceName = provider.ConsumeBool();
    rawData.rspIncludeDeviceName = provider.ConsumeBool();
}

void FillScanConfigs(FuzzedDataProvider &provider, BleScanConfigs &configs)
{
    configs.reportDelayMillis = provider.ConsumeIntegral<long>();
    configs.scanMode = provider.ConsumeIntegralInRange<int>(0, MAX_UINT8_VALUE);
    configs.legacy = provider.ConsumeBool();
    configs.phy = provider.ConsumeIntegralInRange<int>(0, MAX_UINT8_VALUE);
}

void FillFilterUuid(FuzzedDataProvider &provider, ScanFilterStorage &storage, uint32_t index,
    BleScanNativeFilter &filter)
{
    bool invalidUuid = provider.ConsumeBool();
    std::string uuidText = invalidUuid ? MakeInvalidUuidString(provider) : MakeUuidString(provider);
    std::copy(uuidText.begin(), uuidText.end(), storage.serviceUuids[index].begin());
    storage.serviceUuids[index][uuidText.size()] = 0;
    filter.serviceUuid = storage.serviceUuids[index].data();
    filter.serviceUuidLength = static_cast<unsigned int>(uuidText.size());
    bool useUuidMask = !invalidUuid && provider.ConsumeBool();
    if (!useUuidMask) {
        filter.serviceUuidMask = nullptr;
        return;
    }
    std::string maskText = MakeUuidString(provider);
    std::copy(maskText.begin(), maskText.end(), storage.serviceUuidMasks[index].begin());
    storage.serviceUuidMasks[index][maskText.size()] = 0;
    filter.serviceUuidMask = storage.serviceUuidMasks[index].data();
}

void FillFilterServiceData(FuzzedDataProvider &provider, ScanFilterStorage &storage, uint32_t index,
    BleScanNativeFilter &filter)
{
    if (!provider.ConsumeBool()) {
        filter.serviceData = nullptr;
        filter.serviceDataLength = 0;
        filter.serviceDataMask = nullptr;
        return;
    }
    size_t dataLen = 0;
    FillBytes(provider, storage.serviceDatas[index].data(), SCAN_DATA_LEN, dataLen);
    filter.serviceData = storage.serviceDatas[index].data();
    filter.serviceDataLength = static_cast<unsigned int>(dataLen);
    if (!provider.ConsumeBool()) {
        filter.serviceDataMask = nullptr;
        return;
    }
    size_t maskLen = 0;
    FillBytes(provider, storage.serviceDataMasks[index].data(), SCAN_DATA_LEN, maskLen);
    filter.serviceDataMask = storage.serviceDataMasks[index].data();
}

void FillFilterManufactureData(FuzzedDataProvider &provider, ScanFilterStorage &storage, uint32_t index,
    BleScanNativeFilter &filter)
{
    if (!provider.ConsumeBool()) {
        filter.manufactureData = nullptr;
        filter.manufactureDataLength = 0;
        filter.manufactureDataMask = nullptr;
        filter.manufactureId = 0;
        return;
    }
    size_t dataLen = 0;
    FillBytes(provider, storage.manufactureDatas[index].data(), SCAN_DATA_LEN, dataLen);
    filter.manufactureData = storage.manufactureDatas[index].data();
    filter.manufactureDataLength = static_cast<unsigned int>(dataLen);
    if (!provider.ConsumeBool()) {
        filter.manufactureDataMask = nullptr;
    } else {
        size_t maskLen = 0;
        FillBytes(provider, storage.manufactureDataMasks[index].data(), SCAN_DATA_LEN, maskLen);
        filter.manufactureDataMask = storage.manufactureDataMasks[index].data();
    }
    filter.manufactureId = provider.ConsumeIntegral<uint16_t>();
}

void FillScanFilters(FuzzedDataProvider &provider, ScanFilterStorage &storage)
{
    storage.count = provider.ConsumeIntegralInRange<uint32_t>(0, MAX_FILTER_COUNT);
    for (uint32_t i = 0; i < storage.count; i++) {
        BleScanNativeFilter &filter = storage.filters[i];
        filter.address = provider.ConsumeBool() ?
            const_cast<char *>(ADDRESS_POOL[i % ADDRESS_POOL_INDEX_MAX]) : nullptr;
        filter.deviceName = provider.ConsumeBool() ? const_cast<char *>(FILTER_NAME) : nullptr;
        FillFilterUuid(provider, storage, i, filter);
        FillFilterServiceData(provider, storage, i, filter);
        FillFilterManufactureData(provider, storage, i, filter);
        filter.advIndReport = provider.ConsumeBool();
        filter.filterIndex = provider.ConsumeIntegral<uint8_t>();
    }
}

void FillLpParam(FuzzedDataProvider &provider, LpParamStorage &storage)
{
    FillScanConfigs(provider, storage.scanConfig);
    FillScanFilters(provider, storage.filters);
    storage.activeDeviceCount = provider.ConsumeIntegralInRange<uint32_t>(0, MAX_ACTIVE_DEVICE_COUNT);
    static_assert(sizeof(ACTIVE_DEVICE_ID) == OHOS_ACTIVE_DEVICE_ID_LEN, "active device id size mismatch");
    for (uint32_t i = 0; i < storage.activeDeviceCount; i++) {
        std::copy(ACTIVE_DEVICE_ID, ACTIVE_DEVICE_ID + OHOS_ACTIVE_DEVICE_ID_LEN,
            storage.activeDevices[i].deviceId);
        storage.activeDevices[i].status = provider.ConsumeIntegral<int>();
        storage.activeDevices[i].timeOut = provider.ConsumeIntegral<int>();
    }
    StartAdvRawData rawData {};
    FillRawData(provider, rawData, storage.advData, storage.rspData);
    std::string uuidText = MakeUuidString(provider);
    std::copy(uuidText.begin(), uuidText.end(), storage.uuidText.begin());
    storage.uuidText[uuidText.size()] = 0;
    storage.param.scanConfig = &storage.scanConfig;
    storage.param.filter = storage.filters.filters.data();
    storage.param.filterSize = storage.filters.count;
    FillAdvParams(provider, storage.param.advParam);
    storage.param.rawData = rawData;
    storage.param.uuid.uuidLen = static_cast<unsigned char>(uuidText.size());
    storage.param.uuid.uuid = storage.uuidText.data();
    storage.param.activeDeviceInfo = storage.activeDevices.data();
    storage.param.activeDeviceSize = storage.activeDeviceCount;
    storage.param.advHandle = provider.ConsumeIntegralInRange<int>(0, MAX_BLE_ADV_NUM);
    storage.param.duration = provider.ConsumeIntegralInRange<int>(0, MAX_DURATION);
    storage.param.deliveryMode = provider.ConsumeIntegralInRange<int>(0, MAX_UINT8_VALUE);
}

}  // namespace CAdapterFuzz
}  // namespace Bluetooth
}  // namespace OHOS
