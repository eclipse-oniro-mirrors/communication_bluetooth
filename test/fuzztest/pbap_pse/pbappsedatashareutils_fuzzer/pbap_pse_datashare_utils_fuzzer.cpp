/*
 * Copyright (c) 2024 Huawei Device Co., Ltd. All rights reserved.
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

#include <cstdint>
#include <iomanip>
#include <map>
#include <memory>
#include <string>
#include <vector>

#undef private
#define private public

#include "fuzzer/FuzzedDataProvider.h"
#include "pbap_pse_datashare_utils_fuzzer.h"
#include "permission_manager.h"
#include "pbap_pse_datashare_utils.h"
#include "bluetooth_log.h"
#include "securec.h"
#include "datashare_helper.h"
#include "datashare_script.h"

using namespace std;
using namespace OHOS::bluetooth;
namespace OHOS {

    namespace {
        constexpr int64_t MAX_CREATE_TIME = 4102444800;   // 2100-01-01: keeps std::localtime in range
        constexpr size_t MAX_ROW_TEXT_LEN = 64;
        // Columns of the call log table: display_name, phone_number, number_type, number_type_name,
        // call_direction, answer_state, create_time.
        constexpr uint8_t MAX_CALLLOG_ROWS = 3;
        constexpr uint8_t MAX_TABLE_ROWS = 2;
        constexpr size_t CALLLOG_NAME_LEN = 16;
        constexpr size_t CALLLOG_NUMBER_LEN = 20;
        constexpr size_t CALLLOG_STATE_LEN = 8;
        constexpr size_t CONTACT_TEXT_LEN = 24;
        constexpr unsigned char PRINTABLE_MIN = 0x20;
        constexpr unsigned char PRINTABLE_MAX = 0x7E;
        constexpr int32_t MAX_CONTENT_TYPE = 6;
        constexpr uint8_t MAX_ORDER_BY = 3;
        constexpr int32_t SECOND_RAW_CONTACT_ID = 2;

        // Printable text of at most maxLen characters
        std::string ConsumeRowText(FuzzedDataProvider &provider, size_t maxLen)
        {
            std::string text = provider.ConsumeRandomLengthString(MAX_ROW_TEXT_LEN);
            if (text.size() > maxLen) {
                text.resize(maxLen);
            }
            std::string printable;
            for (char c : text) {
                auto uc = static_cast<unsigned char>(c);
                printable.push_back((uc < PRINTABLE_MIN || uc > PRINTABLE_MAX) ? '?' : c);
            }
            return printable;
        }

        std::string ConsumeChoice(FuzzedDataProvider &provider, const std::vector<std::string> &choices)
        {
            uint8_t index = provider.ConsumeIntegralInRange<uint8_t>(0, static_cast<uint8_t>(choices.size() - 1));
            return choices[index];
        }

        // Scripted call log rows: display_name, phone_number, number_type, number_type_name, call_direction,
        // answer_state, create_time. Each table is present only when its switch byte says so, so that the
        // "query error, result is null" branches stay reachable.
        std::map<std::string, DataShare::Test::ScriptedTable> BuildScriptedTables(FuzzedDataProvider &provider)
        {
            std::map<std::string, DataShare::Test::ScriptedTable> tables;
            if (provider.ConsumeBool()) {
                DataShare::Test::ScriptedTable calllog;
                calllog.columns = {"display_name", "phone_number", "number_type", "number_type_name",
                    "call_direction", "answer_state", "create_time"};
                uint8_t rowCount = provider.ConsumeIntegralInRange<uint8_t>(0, MAX_CALLLOG_ROWS);
                for (uint8_t i = 0; i < rowCount; i++) {
                    std::vector<std::string> row;
                    row.push_back(ConsumeRowText(provider, CALLLOG_NAME_LEN));
                    row.push_back(ConsumeRowText(provider, CALLLOG_NUMBER_LEN));
                    row.push_back(ConsumeChoice(provider, {"1", "5", "-1"}));
                    row.push_back(ConsumeRowText(provider, CALLLOG_STATE_LEN));
                    row.push_back(ConsumeChoice(provider, {"0", "1", "2"}));
                    row.push_back(ConsumeChoice(provider, {"0", "1", "2"}));
                    int64_t createTime = provider.ConsumeIntegral<int64_t>() % MAX_CREATE_TIME;
                    row.push_back(std::to_string(createTime < 0 ? -createTime : createTime));
                    calllog.rows.push_back(row);
                }
                tables["calllog"] = calllog;
            }
            if (provider.ConsumeBool()) {
                DataShare::Test::ScriptedTable rawContact;
                rawContact.columns = {"id", "display_name"};
                uint8_t rowCount = provider.ConsumeIntegralInRange<uint8_t>(0, MAX_TABLE_ROWS);
                for (uint8_t i = 0; i < rowCount; i++) {
                    rawContact.rows.push_back({ConsumeChoice(provider, {"1", "2", "100"}),
                        ConsumeRowText(provider, CONTACT_TEXT_LEN)});
                }
                tables["raw_contact"] = rawContact;
            }
            if (provider.ConsumeBool()) {
                DataShare::Test::ScriptedTable contactData;
                contactData.columns = {"raw_contact_id", "detail_info"};
                uint8_t rowCount = provider.ConsumeIntegralInRange<uint8_t>(0, MAX_TABLE_ROWS);
                for (uint8_t i = 0; i < rowCount; i++) {
                    contactData.rows.push_back({ConsumeChoice(provider, {"1", "2"}), ConsumeRowText(provider, 16)});
                }
                tables["contact_data"] = contactData;
            }
            if (provider.ConsumeBool()) {
                DataShare::Test::ScriptedTable contact;
                contact.columns = {"id"};
                uint8_t rowCount = provider.ConsumeIntegralInRange<uint8_t>(0, MAX_TABLE_ROWS);
                for (uint8_t i = 0; i < rowCount; i++) {
                    contact.rows.push_back({"1"});
                }
                tables["contact"] = contact;
            }
            return tables;
        }

        // Helper entry points that never hand a DataShare object to the telephony vCard library
        void CallHelperEntryPoints(const std::shared_ptr<PbabPseDataShareUtils> &utils, const std::string &uriStr)
        {
            utils->CreateDataShareHelper(uriStr);
            std::string callLogUri = uriStr;
            utils->GetCallLogDataShareHelper(callLogUri);
            utils->GetContactDataShareHelper();
            DataShare::DataSharePredicates predicates;
            int32_t queryTableType = QUERY_TABLE_TYPE_CONTACT;
            std::vector<std::string> columns = {"contact_id", "raw_contact_id"};
            utils->GetQueryResultCount(queryTableType, callLogUri, predicates, columns);
            queryTableType = QUERY_TABLE_TYPE_CALLLOG;
            utils->GetQueryResultCount(queryTableType, callLogUri, predicates, columns);
            int32_t contentType = PbapContentType::FAVORITES;
            utils->GenerateCallLogParamByType(contentType, predicates);
            contentType = INCOMING_CALL_HISTORY;
            utils->GenerateCallLogParamByType(contentType, predicates);
            contentType = OUTGOING_CALL_HISTORY;
            utils->GenerateCallLogParamByType(contentType, predicates);
            contentType = MISSED_CALL_HISTORY;
            utils->GenerateCallLogParamByType(contentType, predicates);
            contentType = COMBINED_CALL_HISTORY;
            utils->GenerateCallLogParamByType(contentType, predicates);
        }

        // Every query path of the utils over whatever helper is installed
        void CallQueryPaths(const std::shared_ptr<PbabPseDataShareUtils> &utils, int32_t contentType,
            int32_t vcardType, int32_t number, int32_t offset, const std::string &numberStr, uint8_t orderBy,
            int64_t timeStamp)
        {
            utils->ComposeCallLogVcard(contentType, vcardType, number, offset);
            utils->GetContactsSize(contentType);
            utils->GetCallHistorySize(contentType);
            utils->GetNewMissedCallNum();
            utils->GetCallHistorySizeByTime(contentType, timeStamp);
            std::vector<std::string> names = {"testName"};
            utils->GetCallHistoryList(names, contentType);
            utils->GetContactNameList(names, orderBy);
            utils->GetContactNamesByNumber(numberStr, names);
            std::vector<int32_t> rawContactIds = {1, SECOND_RAW_CONTACT_ID};
            utils->QueryRawContactIdsByNumber(numberStr, rawContactIds);
            utils->QueryNameByRawContactId(1, names);
        }
        // Phase 2..4: install the scripted DataShare helper, run the same query paths over it, then release.
        void RunScriptedHelper(FuzzedDataProvider &provider, const std::shared_ptr<PbabPseDataShareUtils> &utils,
            int32_t contentType, int32_t vcardType, int32_t number, int32_t offset, const std::string &numberStr,
            uint8_t orderBy, int64_t timeStamp)
        {
            utils->ReleaseCallLogDataShareHelper();
            utils->ReleaseContactDataShareHelper();
            std::map<std::string, DataShare::Test::ScriptedTable> tables = BuildScriptedTables(provider);
            DataShare::Test::SetScriptedTables(tables);
            utils->mCallLogDataShareHelper_ = std::make_shared<DataShare::DataShareHelper>();
            utils->lastUrl_ = "datashare:///com.ohos.calllogability/calls/calllog";
            utils->mCallDataShareHelper_ = std::make_shared<DataShare::DataShareHelper>();
            CallQueryPaths(utils, contentType, vcardType, number, offset, numberStr, orderBy, timeStamp);
            utils->ReleaseCallLogDataShareHelper();
            utils->ReleaseContactDataShareHelper();
        }
    }

    bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
    {
        HILOGI("start");
        FuzzedDataProvider provider(data, size);
        std::shared_ptr<PbabPseDataShareUtils> pbabPseDataShareUtils = std::make_shared<PbabPseDataShareUtils>();

        // Phase 1: no DataShare helper can be created, every query path returns early
        int32_t number = provider.ConsumeIntegral<int32_t>();
        int32_t offset = provider.ConsumeIntegral<int32_t>();
        int32_t shareType = provider.ConsumeIntegral<int32_t>();
        std::string orderByStr = "testOrder";
        pbabPseDataShareUtils->CreatContactPredicates(number, offset, orderByStr, shareType);
        std::shared_ptr<DataShare::DataShareResultSet> resultSet = std::make_shared<DataShare::DataShareResultSet>();
        std::string fieldName = "testFieldName";
        std::string out = "1";
        pbabPseDataShareUtils->GetValue(resultSet, fieldName, out);
        int64_t out64 = provider.ConsumeIntegral<int32_t>();
        pbabPseDataShareUtils->GetValue(resultSet, fieldName, out64);
        int32_t out32 = provider.ConsumeIntegral<int32_t>();
        pbabPseDataShareUtils->GetValue(resultSet, fieldName, out32);
        int32_t contentType = provider.ConsumeIntegralInRange<int32_t>(0, MAX_CONTENT_TYPE);
        int32_t vcardType = provider.ConsumeIntegralInRange<int32_t>(0, MAX_CONTENT_TYPE);
        pbabPseDataShareUtils->ComposeCallLogVcard(contentType, vcardType, number, offset);
        pbabPseDataShareUtils->CreateOneCallLog(vcardType, resultSet);
        std::string name = "testName";
        std::string numberStr = std::to_string(number);
        pbabPseDataShareUtils->ComposeOwnerVcard(vcardType, name, numberStr);
        pbabPseDataShareUtils->GetCallLogTimePara(resultSet);
        pbabPseDataShareUtils->ToRfc2455Format(resultSet);
        pbabPseDataShareUtils->GetContactsSize(contentType);
        pbabPseDataShareUtils->GetCallHistorySize(contentType);
        pbabPseDataShareUtils->GetNewMissedCallNum();
        int64_t timeStamp = provider.ConsumeIntegral<int64_t>();
        pbabPseDataShareUtils->GetCallHistorySizeByTime(contentType, timeStamp);
        CallHelperEntryPoints(pbabPseDataShareUtils, "testUri");
        std::vector<std::string> names = {"testName"};
        pbabPseDataShareUtils->GetCallHistoryList(names, contentType);
        pbabPseDataShareUtils->GetNameListBySet(names, resultSet);
        uint8_t orderBy = provider.ConsumeIntegralInRange<uint8_t>(0, MAX_ORDER_BY);
        pbabPseDataShareUtils->GetContactNameList(names, orderBy);
        pbabPseDataShareUtils->GetContactNamesByNumber(numberStr, names);
        std::vector<int32_t> rawContactIds = {1, SECOND_RAW_CONTACT_ID};
        pbabPseDataShareUtils->QueryRawContactIdsByNumber(numberStr, rawContactIds);
        int32_t rawContactId = 1;
        pbabPseDataShareUtils->QueryNameByRawContactId(rawContactId, names);

        // Phase 2..4: scripted helper paths
        RunScriptedHelper(provider, pbabPseDataShareUtils, contentType, vcardType, number, offset, numberStr,
            orderBy, timeStamp);
        return true;
    }
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (data == nullptr || size == 0) {
        HILOGI("invalid data");
        return 0;
    }
    /* Run your code on data */
    OHOS::Bluetooth::PermissionManager::SetAllGranted();
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}
