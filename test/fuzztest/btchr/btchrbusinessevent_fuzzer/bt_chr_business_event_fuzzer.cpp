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

#include "bt_chr_business_event_fuzzer.h"

#include <cstdint>
#include <string>

#include "bt_chr_base.h"
#include "bt_chr_business_event.h"
#include "bt_chr_car_key.h"
#include "bluetooth_log.h"
#include "btcommon/timer_manager.h"
#include "../../bt_utils/fuzztest_utils.h"
#include "fuzzer/FuzzedDataProvider.h"

namespace OHOS {
namespace bluetooth {
namespace {
constexpr size_t FUZZ_STRING_MAX_LEN = 32;
constexpr size_t FUZZ_ADDR_POOL_SIZE = 4;
// Lowercase addresses: the handler keys the map with GetLowercaseAddr() but the watch Fill helpers look
// the raw peer address up again, so lowercase input keeps both sides equal.
const char *const FUZZ_ADDR_POOL[FUZZ_ADDR_POOL_SIZE] = {
    "11:22:33:44:55:66",
    "aa:bb:cc:dd:ee:ff",
    "00:11:22:33:44:55",
    "12:34:56:78:9a:bc",
};
constexpr int32_t FUZZ_GROUP_COUNT = 3;
constexpr int32_t FUZZ_GROUPS_PER_INPUT = 2;
// Bound the base value before adding the table index so the harness itself cannot overflow int32.
constexpr int32_t FUZZ_PARAM_VALUE_MIN = -1000000;
constexpr int32_t FUZZ_PARAM_VALUE_MAX = 1000000;
// SetCardChrInfo action 0 = DELETE and 1 = ADD persist car_key_card.xml. Keep every generated action in
// the invalid (default) branch; the guard below is a second line of defence against future edits.
constexpr int32_t FUZZ_CAR_KEY_INVALID_ACTION_MIN = 2;
constexpr int32_t FUZZ_CAR_KEY_INVALID_ACTION_RANGE = 7;
// Every BtChrAssignIntParam branch in bt_chr_business_event.cpp (ERRCODE is handled by the three
// exception shortcuts below and is therefore not part of the assignment table).
const char *const FUZZ_INT_PARAMS[] = {
    "DISCONNECTREASON", "DISCONNECTRSSI", "BTCONNECTSCENE", "PAIRSTATUS", "ISPASSIVE",
    "ENCRYPTIONSTATUS", "BTCONMTUINITIATOR", "BTCONMTURESULT", "NEEDHFP", "HFPSTATUS",
    "HFPINITIATOR", "HFPERRORREASON", "NEEDA2DP", "A2DPINITIATOR", "A2DPSTATUS",
    "A2DPERRORREASON", "HIDSTATUS", "HIDERRORREASON", "SDPINITIATOR", "SDPERRORREASON",
    "GATTSERVICEINITIATOR", "SMPTYPE", "SMPSTATUS", "GATTCSTATUS", "GATTSTATUS",
    "GATTCONNECTERRORREASON", "REMOVEPAIRRESULT", "REMOVEPAIRINITIATOR", "CONNECTSTATUS",
    "FAILERRORCODE", "DELETEKEYRESULT", "DISCONNECTRESULT", "DISCONNECTERRORCODE",
};
constexpr int32_t FUZZ_INT_PARAM_COUNT = static_cast<int32_t>(sizeof(FUZZ_INT_PARAMS) / sizeof(FUZZ_INT_PARAMS[0]));
// Every BtChrAssignStringParam branch.
const char *const FUZZ_STRING_PARAMS[] = {
    "PKGNAME", "ACLCONNECTIONTIME", "ACLCONNECTEDTIME", "ACLDISCONNECTTIME", "ENCRYPTIONENDTIME",
    "HFPCONNECTIONTIME", "HFPCONNECTEDTIME", "HFPDISCONNECTTIME", "A2DPCONNECTIONTIME",
    "A2DPCONNECTEDTIME", "A2DPDISCONNECTTIME", "HIDCONNECTTIME", "HIDCONNECTEDTIME",
    "HIDDISCONNECTEDTIME", "SMPCONNECTIONTIME", "SMPCONNECTEDTIME", "SMPDISCONNECTTIME",
    "GATTCONNECTTIME", "GATTCONNECTEDTIME", "GATTDISCONNECTEDTIME", "REMOVEPAIRTIME", "DELETEKEYTIME",
};
constexpr int32_t FUZZ_STRING_PARAM_COUNT =
    static_cast<int32_t>(sizeof(FUZZ_STRING_PARAMS) / sizeof(FUZZ_STRING_PARAMS[0]));

std::string ConsumeOptionalString(FuzzedDataProvider &provider)
{
    return provider.ConsumeRandomLengthString(FUZZ_STRING_MAX_LEN);
}

// ---- the full int/string parameter assignment table ----
void FuzzParamTable(const std::string &addr, FuzzedDataProvider &provider)
{
    int32_t value = provider.ConsumeIntegralInRange<int32_t>(FUZZ_PARAM_VALUE_MIN, FUZZ_PARAM_VALUE_MAX);
    std::string text = ConsumeOptionalString(provider);
    // A non-watch event keeps the map entry alive until the end-of-input cleanup; ERRCODE takes the
    // dedicated A2DP/HID/HFP exception branches in the next group.
    BtChrBusinessEvent businessEvent;
    for (int32_t i = 0; i < FUZZ_INT_PARAM_COUNT; i++) {
        (void)BtChrBusinessEventHandler(CHR_BT_EXCEPTION_NEW, addr, FUZZ_INT_PARAMS[i], value + i);
        BtChrAssignIntParam(FUZZ_INT_PARAMS[i], value + i, &businessEvent);
    }
    for (int32_t i = 0; i < FUZZ_STRING_PARAM_COUNT; i++) {
        std::string paramValue = text + std::to_string(i);
        (void)BtChrBusinessEventHandler(CHR_BT_EXCEPTION_NEW, addr, FUZZ_STRING_PARAMS[i], paramValue);
        BtChrAssignStringParam(FUZZ_STRING_PARAMS[i], paramValue, &businessEvent);
    }
    // unknown names are no-ops in both assignment helpers and in the handler
    BtChrAssignIntParam("FUZZ_UNKNOWN_INT", value, &businessEvent);
    BtChrAssignStringParam("FUZZ_UNKNOWN_STRING", text, &businessEvent);
    (void)BtChrBusinessEventHandler(CHR_BT_EXCEPTION_NEW, addr, "FUZZ_UNKNOWN_PARAM", value);
}

// ---- watch connect / remove-pair short and long fill paths ----
void FuzzWatchStateMachine(const std::string &addr, FuzzedDataProvider &provider)
{
    std::string pkgName = ConsumeOptionalString(provider);
    if (pkgName.empty()) {
        pkgName = "com.fuzz.btchr";
    }
    const std::string secondAddr = (addr == FUZZ_ADDR_POOL[0]) ? FUZZ_ADDR_POOL[1] : FUZZ_ADDR_POOL[0];
    BtChrBusinessEvent localEvent;

    // insert a non-final param so the map survives, then DISCONNECTREASON=0 takes the short path and erases
    (void)BtChrBusinessEventHandler(CHR_BT_WATCH_CONNECT, addr, "PKGNAME", pkgName);
    (void)BtChrBusinessEventHandler(CHR_BT_WATCH_CONNECT, addr, "DISCONNECTREASON", 0);
    // DISCONNECTREASON != 0 takes the long fill path and also erases
    (void)BtChrBusinessEventHandler(CHR_BT_WATCH_CONNECT, addr, "PKGNAME", pkgName);
    (void)BtChrBusinessEventHandler(CHR_BT_WATCH_CONNECT, addr, "DISCONNECTREASON", 1);

    // remove-pair success and failure both fill params but do not erase; the next connect call erases
    (void)BtChrBusinessEventHandler(CHR_BT_WATCH_REMOVE_PAIR, secondAddr, "PKGNAME", pkgName);
    (void)BtChrBusinessEventHandler(CHR_BT_WATCH_REMOVE_PAIR, secondAddr, "REMOVEPAIRRESULT", CHR_REMOVE_PAIR_SUCCESS);
    (void)BtChrBusinessEventHandler(CHR_BT_WATCH_CONNECT, secondAddr, "DISCONNECTREASON", 0);
    (void)BtChrBusinessEventHandler(CHR_BT_WATCH_REMOVE_PAIR, secondAddr, "PKGNAME", pkgName);
    (void)BtChrBusinessEventHandler(CHR_BT_WATCH_REMOVE_PAIR, secondAddr, "REMOVEPAIRRESULT", CHR_OTHER_ERROR);
    (void)BtChrBusinessEventHandler(CHR_BT_WATCH_CONNECT, secondAddr, "DISCONNECTREASON", 0);

    // BtChrFillWatchConnectParam / BtChrFillWatchRemovePairParam take the empty-map early return;
    // BtChrFillWatchConnectParams has no map check and always assembles the 47-param event cache.
    BtChrFillWatchConnectParams(secondAddr, CHR_BT_WATCH_CONNECT, localEvent);
    (void)BtChrFillWatchConnectParam(secondAddr, CHR_BT_WATCH_CONNECT, "DISCONNECTREASON");
    (void)BtChrFillWatchRemovePairParam(secondAddr, CHR_BT_WATCH_REMOVE_PAIR, "REMOVEPAIRRESULT");
    (void)BtChrBusinessFillAllParam(secondAddr, CHR_BT_EXCEPTION_NEW, "PKGNAME");
}

// ---- exception shortcuts plus the read-only car-key paths ----
void FuzzExceptionAndCarKey(const std::string &addr, FuzzedDataProvider &provider)
{
    int32_t value = provider.ConsumeIntegral<int32_t>();
    std::string text = ConsumeOptionalString(provider);
    (void)BtChrBusinessEventHandler(CHR_A2DP_CONNECT_EXCEPTION, addr, "ERRCODE", value);
    (void)BtChrBusinessEventHandler(CHR_HID_EXCEPTION, addr, "ERRCODE", value);
    (void)BtChrBusinessEventHandler(CHR_HFP_RFCOMM_EXCEPTION, addr, "ERRCODE", value);
    // empty peer address returns before touching the map
    (void)BtChrBusinessEventHandler(CHR_BT_EXCEPTION_NEW, "", "ERRCODE", value);

    // car key: only the invalid-action branch, the read-only card cache init and the wallet predicate;
    // ADD/DELETE/GetChrData/RecordWalletChr/CarKeyProcessLogReport are deliberately not called.
    int32_t action = FUZZ_CAR_KEY_INVALID_ACTION_MIN +
        provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_CAR_KEY_INVALID_ACTION_RANGE);
    if (action < FUZZ_CAR_KEY_INVALID_ACTION_MIN) {
        action = FUZZ_CAR_KEY_INVALID_ACTION_MIN; // defensive: never let ADD/DELETE become reachable
    }
    CarKey::SetCardChrInfo(addr, action);
    CarKey::InitCardInfo();
    BtChrEventParam specialParam("ENCRYPTIONSTATUS", value);
    (void)CarKey::IsWalletDftEvent(CHR_BLE_DISCONNECT, specialParam);
    BtChrEventParam normalParam("PKGNAME", text);
    (void)CarKey::IsWalletDftEvent(CHR_BT_EXCEPTION_NEW, normalParam);
}

using FuzzGroupFunc = void (*)(const std::string &, FuzzedDataProvider &);
}  // namespace

bool DoSomethingInterestingWithMyAPI(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    uint8_t addrIndex = provider.ConsumeIntegralInRange<uint8_t>(0, static_cast<uint8_t>(FUZZ_ADDR_POOL_SIZE - 1));
    const std::string addr = FUZZ_ADDR_POOL[addrIndex];
    const FuzzGroupFunc groups[FUZZ_GROUP_COUNT] = {
        FuzzParamTable, FuzzWatchStateMachine, FuzzExceptionAndCarKey,
    };
    int32_t first = provider.ConsumeIntegralInRange<int32_t>(0, FUZZ_GROUP_COUNT - 1);
    const int32_t indexes[FUZZ_GROUPS_PER_INPUT] = {first, (first + 1) % FUZZ_GROUP_COUNT};
    for (int32_t i = 0; i < FUZZ_GROUPS_PER_INPUT; i++) {
        groups[indexes[i]](addr, provider);
    }

    // A DISCONNECTREASON=0 watch-connect call inserts if needed and always erases the business map for
    // the address; fixed pool + this sweep keeps g_btChrBusinessEventMap bounded across inputs.
    for (size_t i = 0; i < FUZZ_ADDR_POOL_SIZE; i++) {
        (void)BtChrBusinessEventHandler(CHR_BT_WATCH_CONNECT, FUZZ_ADDR_POOL[i], "DISCONNECTREASON", 0);
    }
    BtChrBaseReleaseAll({});
    return true;
}
}  // namespace bluetooth
}  // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < OHOS::FUZZ_DATA_LEN) {
        return 0;
    }
    OHOS::bluetooth::DoSomethingInterestingWithMyAPI(data, size);
    utility::CloseAllTimer();
    return 0;
}
