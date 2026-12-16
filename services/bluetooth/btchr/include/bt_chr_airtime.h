/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

#ifndef BT_CHR_AIRTIME_H
#define BT_CHR_AIRTIME_H

#include <cstdint>
#include <string>

// CAR_BLUETOOTH_UE 域 2.4G airtime 事件，定义见 hisysevent_car_ue.yaml
#define CHR_UE_BT_2G4_A2DP_AIRTIME "BT_2G4_A2DP_AIRTIME"
#define CHR_UE_BT_2G4_SCO_AIRTIME "BT_2G4_SCO_AIRTIME"
#define CHR_UE_BT_2G4_BR_HID_AIRTIME "BT_2G4_BR_HID_AIRTIME"
#define CHR_UE_BT_2G4_BR_SOCKET_AIRTIME "BT_2G4_BR_SOCKET_AIRTIME"
#define CHR_UE_BT_2G4_BLE_HOGP_AIRTIME "BT_2G4_BLE_HOGP_AIRTIME"
#define CHR_UE_BT_2G4_BLE_GATT_AIRTIME "BT_2G4_BLE_GATT_AIRTIME"
#define CHR_UE_BT_2G4_BLE_ADV_AIRTIME "BT_2G4_BLE_ADV_AIRTIME"

namespace OHOS {
namespace bluetooth {

// 仅车机产品（bluetooth_car_policy_feature_switch）编译 bt_chr_airtime.cpp，
// 其他产品链接 bt_chr_airtime_empty.cpp 的空实现，保留符号供协议栈调用。
void BtChrUe2g4BleConnInterval(const std::string &addr, uint16_t interval);
void BtChrUe2g4BleLinkDisconnected(const std::string &addr);

void BtChrUe2g4A2dpStart(const std::string &addr);
void BtChrUe2g4A2dpActive(const std::string &addr, int codecIndex, int bitrateBps, int role);
void BtChrUe2g4A2dpSinkCodec(const std::string &addr, int codecIndex, int bitrateBps);
void BtChrUe2g4A2dpStop(const std::string &addr);
void BtChrUe2g4A2dpFail(const std::string &addr, int status, int failScene);

void BtChrUe2g4ScoStart(const std::string &addr);
void BtChrUe2g4ScoActive(const std::string &addr, int codec, int pktType, int tScoUs);
void BtChrUe2g4ScoStop(const std::string &addr, int hciStatus, int failScene);
void BtChrUe2g4ScoFail(const std::string &addr, int hciStatus, int failScene);

void BtChrUe2g4BrHidStart(const std::string &addr);
void BtChrUe2g4BrHidActive(const std::string &addr);
void BtChrUe2g4BrHidReportData(const std::string &addr, int len);
void BtChrUe2g4BrHidStop(const std::string &addr, int status);
void BtChrUe2g4BrHidFail(const std::string &addr, int status);

void BtChrUe2g4BrSocketStart(int32_t handle, const std::string &addr, int channel, int serviceType);
void BtChrUe2g4BrSocketActive(int32_t handle, const std::string &addr);
void BtChrUe2g4BrSocketData(int32_t handle, int len);
void BtChrUe2g4BrSocketStop(int32_t handle, int status);
void BtChrUe2g4BrSocketFail(int32_t handle, const std::string &addr, int status, int failScene);

void BtChrUe2g4BleHogpStart(const std::string &addr);
void BtChrUe2g4BleHogpActive(const std::string &addr);
void BtChrUe2g4BleHogpReportData(const std::string &addr, int len);
void BtChrUe2g4BleHogpStop(const std::string &addr, int status);
void BtChrUe2g4BleHogpFail(const std::string &addr, int status);

void BtChrUe2g4BleGattStart(const std::string &addr, const std::string &pkgName);
void BtChrUe2g4BleGattActive(const std::string &addr);
void BtChrUe2g4BleGattTx(const std::string &addr, int len);
void BtChrUe2g4BleGattRx(const std::string &addr, int len);
void BtChrUe2g4BleGattStop(const std::string &addr, int status);
void BtChrUe2g4BleGattFail(const std::string &addr, int status, int failScene);

void BtChrUe2g4BleAdvStart(int advertiserId, int advInterval, int advType, int payloadLenB, const std::string &pkgName);
void BtChrUe2g4BleAdvActive(int advertiserId);
void BtChrUe2g4BleAdvStop(int advertiserId);
void BtChrUe2g4BleAdvFail(int advertiserId, int failScene);

void BtChrUe2g4BleGattPkgNameSet(const std::string &addr, const std::string &pkgName);
void BtChrUe2g4BleAdvPkgNameSet(int advertiserId, const std::string &pkgName);

}
}
#endif
