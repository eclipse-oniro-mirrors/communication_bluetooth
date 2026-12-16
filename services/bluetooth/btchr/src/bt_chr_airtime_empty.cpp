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

#include "bt_chr_airtime.h"

namespace OHOS {
namespace bluetooth {

void BtChrUe2g4BleConnInterval(const std::string &, uint16_t) {}
void BtChrUe2g4BleLinkDisconnected(const std::string &) {}

void BtChrUe2g4A2dpStart(const std::string &) {}
void BtChrUe2g4A2dpActive(const std::string &, int, int, int) {}
void BtChrUe2g4A2dpSinkCodec(const std::string &, int, int) {}
void BtChrUe2g4A2dpStop(const std::string &) {}
void BtChrUe2g4A2dpFail(const std::string &, int, int) {}

void BtChrUe2g4ScoStart(const std::string &) {}
void BtChrUe2g4ScoActive(const std::string &, int, int, int) {}
void BtChrUe2g4ScoStop(const std::string &, int, int) {}
void BtChrUe2g4ScoFail(const std::string &, int, int) {}

void BtChrUe2g4BrHidStart(const std::string &) {}
void BtChrUe2g4BrHidActive(const std::string &) {}
void BtChrUe2g4BrHidReportData(const std::string &, int) {}
void BtChrUe2g4BrHidStop(const std::string &, int) {}
void BtChrUe2g4BrHidFail(const std::string &, int) {}

void BtChrUe2g4BrSocketStart(int32_t, const std::string &, int, int) {}
void BtChrUe2g4BrSocketActive(int32_t, const std::string &) {}
void BtChrUe2g4BrSocketData(int32_t, int) {}
void BtChrUe2g4BrSocketStop(int32_t, int) {}
void BtChrUe2g4BrSocketFail(int32_t, const std::string &, int, int) {}

void BtChrUe2g4BleHogpStart(const std::string &) {}
void BtChrUe2g4BleHogpActive(const std::string &) {}
void BtChrUe2g4BleHogpReportData(const std::string &, int) {}
void BtChrUe2g4BleHogpStop(const std::string &, int) {}
void BtChrUe2g4BleHogpFail(const std::string &, int) {}

void BtChrUe2g4BleGattStart(const std::string &, const std::string &) {}
void BtChrUe2g4BleGattActive(const std::string &) {}
void BtChrUe2g4BleGattTx(const std::string &, int) {}
void BtChrUe2g4BleGattRx(const std::string &, int) {}
void BtChrUe2g4BleGattStop(const std::string &, int) {}
void BtChrUe2g4BleGattFail(const std::string &, int, int) {}

void BtChrUe2g4BleAdvStart(int, int, int, int, const std::string &) {}
void BtChrUe2g4BleAdvActive(int) {}
void BtChrUe2g4BleAdvStop(int) {}
void BtChrUe2g4BleAdvFail(int, int) {}

void BtChrUe2g4BleGattPkgNameSet(const std::string &, const std::string &) {}
void BtChrUe2g4BleAdvPkgNameSet(int, const std::string &) {}

}  // namespace bluetooth
}  // namespace OHOS
