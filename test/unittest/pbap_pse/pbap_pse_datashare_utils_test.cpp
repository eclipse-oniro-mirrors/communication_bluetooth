/*
 * Copyright (c) 2023-2023 Huawei Device Co., Ltd. All rights reserved.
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

#include <gtest/gtest.h>
#include <map>
#include <set>
#include <cstdlib>
#include "bluetooth_log.h"
#include "pbap_pse_datashare_utils.h"
#include "datashare_result_set.h"
#include "../map_mse/service/data_share_helper_impl_test.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace bluetooth {
using namespace std;

constexpr int32_t DECIMAL_BASE = 10;

class PbapPseFakeResultSet : public DataShare::DataShareResultSet {
public:
    std::vector<std::string> columns_;
    std::vector<std::map<std::string, std::string>> rows_;
    std::set<std::string> failedStringColumns_;
    int rowIndex_ = -1;
    int GetColumnIndex(const std::string &name, int &index) override
    {
        for (size_t i = 0; i < columns_.size(); ++i) {
            if (columns_[i] == name) {
                index = static_cast<int>(i);
                return DataShare::E_OK;
            }
        }
        return -1;
    }
    int GetString(int columnIndex, std::string &value) override
    {
        if (rowIndex_ < 0 || rowIndex_ >= static_cast<int>(rows_.size()) || columnIndex < 0 ||
            columnIndex >= static_cast<int>(columns_.size())) { return -1; }
        const std::string &name = columns_[columnIndex];
        auto iter = rows_[rowIndex_].find(name);
        if (iter == rows_[rowIndex_].end() || failedStringColumns_.count(name) != 0) { return -1; }
        value = iter->second;
        return DataShare::E_OK;
    }
    int GetLong(int columnIndex, int64_t &value) override
    {
        std::string text;
        if (GetString(columnIndex, text) != DataShare::E_OK) { return -1; }
        char *end = nullptr;
        long long parsed = std::strtoll(text.c_str(), &end, DECIMAL_BASE);
        if (end == text.c_str() || *end != 0) { return -1; }
        value = parsed;
        return DataShare::E_OK;
    }
    int GetInt(int columnIndex, int &value) override
    {
        int64_t parsed = 0;
        if (GetLong(columnIndex, parsed) != DataShare::E_OK) { return -1; }
        value = static_cast<int>(parsed);
        return DataShare::E_OK;
    }
    int GoToFirstRow() override
    {
        rowIndex_ = rows_.empty() ? -1 : 0;
        return rows_.empty() ? -1 : DataShare::E_OK;
    }
    int GoToNextRow() override
    {
        if (rowIndex_ < 0 || rowIndex_ + 1 >= static_cast<int>(rows_.size())) {
            rowIndex_ = static_cast<int>(rows_.size());
            return -1;
        }
        ++rowIndex_;
        return DataShare::E_OK;
    }
    int Close() override
    {
        rowIndex_ = -1;
        return DataShare::E_OK;
    }
    int GetRowCount(int &count) override
    {
        count = static_cast<int>(rows_.size());
        return DataShare::E_OK;
    }
    int GetAllColumnNames(std::vector<std::string> &names) override
    {
        names = columns_;
        return DataShare::E_OK;
    }
    int GetBlob(int, std::vector<uint8_t> &) override { return -1; }
    int GetDouble(int, double &) override { return -1; }
    int IsColumnNull(int, bool &isNull) override
    {
        isNull = false;
        return DataShare::E_OK;
    }
    int GetDataType(int, DataShare::DataType &dataType) override
    {
        dataType = DataShare::DataType::TYPE_STRING;
        return DataShare::E_OK;
    }
    int GetRowIndex(int &position) const override
    {
        position = rowIndex_;
        return DataShare::E_OK;
    }
    int GoTo(int offset) override { return GoToRow(rowIndex_ + offset); }
    int GoToRow(int position) override
    {
        if (position < 0 || position >= static_cast<int>(rows_.size())) {
            return -1;
        }
        rowIndex_ = position;
        return DataShare::E_OK;
    }
    int GoToLastRow() override
    {
        if (rows_.empty()) {
            return -1;
        }
        rowIndex_ = static_cast<int>(rows_.size()) - 1;
        return DataShare::E_OK;
    }
    int GoToPreviousRow() override
    {
        if (rowIndex_ <= 0) {
            rowIndex_ = -1;
            return -1;
        }
        --rowIndex_;
        return DataShare::E_OK;
    }
    int IsAtFirstRow(bool &result) const override
    {
        result = (rowIndex_ == 0 && !rows_.empty());
        return DataShare::E_OK;
    }
    int IsStarted(bool &result) const override
    {
        result = (rowIndex_ < 0);
        return DataShare::E_OK;
    }
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
    int IsAtLastRow(bool &result) override
    {
        result = (!rows_.empty() && rowIndex_ == static_cast<int>(rows_.size()) - 1);
        return DataShare::E_OK;
    }
#pragma GCC diagnostic pop
    int IsEnded(bool &result) override
    {
        result = (rowIndex_ >= static_cast<int>(rows_.size()));
        return DataShare::E_OK;
    }
    int GetColumnCount(int &count) override
    {
        count = static_cast<int>(columns_.size());
        return DataShare::E_OK;
    }
    int GetColumnName(int columnIndex, std::string &columnName) override
    {
        if (columnIndex < 0 || columnIndex >= static_cast<int>(columns_.size())) {
            return -1;
        }
        columnName = columns_[columnIndex];
        return DataShare::E_OK;
    }
    bool IsClosed() const override { return false; }
};

static std::shared_ptr<PbapPseFakeResultSet> MakePbapPseResultSet(const std::vector<std::string> &columns,
    const std::vector<std::vector<std::pair<std::string, std::string>>> &rows)
{
    auto resultSet = std::make_shared<PbapPseFakeResultSet>();
    resultSet->columns_ = columns;
    for (const auto &row : rows) {
        std::map<std::string, std::string> rowMap;
        for (const auto &entry : row) {
            rowMap[entry.first] = entry.second;
        }
        resultSet->rows_.push_back(rowMap);
    }
    return resultSet;
}

class PbapPseFakeDataShareHelper : public DataShareHelperImplTest {
public:
    std::shared_ptr<DataShare::DataShareResultSet> queryResult_ = nullptr;

    std::shared_ptr<DataShare::DataShareResultSet> Query(Uri &, const DataShare::DataSharePredicates &,
        std::vector<std::string> &, DataShare::DatashareBusinessError *) override
    {
        return queryResult_;
    }
};

class PbabPseDataShareUtilsTest : public testing::Test {
public:
    PbabPseDataShareUtilsTest();
    ~PbabPseDataShareUtilsTest();

    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
private:
    std::shared_ptr<PbabPseDataShareUtils> datashareUtilsTest_ = nullptr;
};

PbabPseDataShareUtilsTest::PbabPseDataShareUtilsTest() {}

PbabPseDataShareUtilsTest::~PbabPseDataShareUtilsTest() {}

void PbabPseDataShareUtilsTest::SetUpTestCase(void) {}

void PbabPseDataShareUtilsTest::TearDownTestCase(void) {}

void PbabPseDataShareUtilsTest::SetUp()
{
    datashareUtilsTest_ = std::make_shared<PbabPseDataShareUtils>();
}

void PbabPseDataShareUtilsTest::TearDown()
{
    datashareUtilsTest_ = nullptr;
}

/*
 * @tc.number: PbapPse_GetContactsSize_00100
 * @tc.name: GetContactsSize
 * @tc.desc: GetContactsSize
*/
HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_GetContactsSize_00100, TestSize.Level1)
{
    HILOGI("PbapPse_GetContactsSize_00100 start");
    int32_t result = datashareUtilsTest_->GetContactsSize(PbapContentType::PHONEBOOK);
    EXPECT_GE(result, 0);
    
    result = datashareUtilsTest_->GetContactsSize(PbapContentType::FAVORITES);
    EXPECT_GE(result, 0);
    HILOGI("PbapPse_GetContactsSize_00100 end");
}

/*
 * @tc.number: PbapPse_GetCallLogDataShareHelper_00100
 * @tc.name: GetCallLogDataShareHelper
 * @tc.desc: GetCallLogDataShareHelper
*/
HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_GetCallLogDataShareHelper_00100, TestSize.Level1)
{
    HILOGI("PbapPse_GetCallLogDataShareHelper_00100 start");
    std::string url = "";
    std::shared_ptr<DataShare::DataShareHelper> dataShareHelper = datashareUtilsTest_->GetCallLogDataShareHelper(url);
    EXPECT_TRUE(dataShareHelper != nullptr);
    datashareUtilsTest_->GetContactDataShareHelper();
    HILOGI("PbapPse_GetCallLogDataShareHelper_00100 end");
}

/*
 * @tc.number: PbapPse_GenerateCallLogParamByType_00100
 * @tc.name: GenerateCallLogParamByType
 * @tc.desc: GenerateCallLogParamByType
*/
HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_GenerateCallLogParamByType_00100, TestSize.Level1)
{
    HILOGI("PbapPse_GenerateCallLogParamByType_00100 start");
    std::string orderByStr = "";
    datashareUtilsTest_->CreatContactPredicates(1, 0, orderByStr, 0);
    orderByStr = "primary_contact";
    DataShare::DataSharePredicates predicates = datashareUtilsTest_->CreatContactPredicates(1, 0, orderByStr, 0);
    EXPECT_TRUE(datashareUtilsTest_ != nullptr);
    datashareUtilsTest_->GenerateCallLogParamByType(INCOMING_CALL_HISTORY, predicates);
    datashareUtilsTest_->GenerateCallLogParamByType(OUTGOING_CALL_HISTORY, predicates);
    datashareUtilsTest_->GenerateCallLogParamByType(MISSED_CALL_HISTORY, predicates);
    datashareUtilsTest_->GenerateCallLogParamByType(COMBINED_CALL_HISTORY, predicates);
    datashareUtilsTest_->GenerateCallLogParamByType(PHONEBOOK, predicates);
    HILOGI("PbapPse_GenerateCallLogParamByType_00100 end");
}

/*
 * @tc.number: PbapPse_GetContactNameList_00100
 * @tc.name: GetContactNameList
 * @tc.desc: GetContactNameList
*/
HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_GetContactNameList_00100, TestSize.Level1)
{
    HILOGI("PbapPse_GetContactNameList_00100 start");
    std::vector<std::string> names;
    datashareUtilsTest_->GetContactNameList(names, ORDER_BY_ALPHABETICAL);
    EXPECT_GE(names.size(), 0);

    datashareUtilsTest_->GetContactNameList(names, ORDER_BY_INDEXED);
    EXPECT_GE(names.size(), 0);
    HILOGI("PbapPse_GetContactNameList_00100 end");
}

/*
 * @tc.number: PbapPse_GetContactNamesByNumber_00100
 * @tc.name: GetContactNamesByNumber
 * @tc.desc: GetContactNamesByNumber
*/
HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_GetContactNamesByNumber_00100, TestSize.Level1)
{
    HILOGI("PbapPse_GetContactNamesByNumber_00100 start");
    std::vector<std::string> names;
    std::string number = "123456";
    datashareUtilsTest_->GetContactNamesByNumber(number, names);
    EXPECT_GE(names.size(), 0);
    HILOGI("PbapPse_GetContactNamesByNumber_00100 end");
}

/*
 * @tc.number: PbapPse_QueryRawContactIdsByNumber_00100
 * @tc.name: QueryRawContactIdsByNumber
 * @tc.desc: QueryRawContactIdsByNumber
*/
HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_QueryRawContactIdsByNumber_00100, TestSize.Level1)
{
    HILOGI("PbapPse_QueryRawContactIdsByNumber_00100 start");
    std::vector<int32_t> rawContactIds;
    std::string number = "123456";
    datashareUtilsTest_->QueryRawContactIdsByNumber(number, rawContactIds);
    EXPECT_GE(rawContactIds.size(), 0);
    number = "1234567890";
    datashareUtilsTest_->QueryRawContactIdsByNumber(number, rawContactIds);
    EXPECT_GE(rawContactIds.size(), 0);
    number = "13100000000";
    datashareUtilsTest_->QueryRawContactIdsByNumber(number, rawContactIds);
    EXPECT_GE(rawContactIds.size(), 0);
    number = "+8613000000000";
    datashareUtilsTest_->QueryRawContactIdsByNumber(number, rawContactIds);
    EXPECT_GE(rawContactIds.size(), 0);
    number = "130-0000-0000";
    datashareUtilsTest_->QueryRawContactIdsByNumber(number, rawContactIds);
    number = "12346";
    datashareUtilsTest_->QueryRawContactIdsByNumber(number, rawContactIds);
    EXPECT_GE(rawContactIds.size(), 0);
    HILOGI("PbapPse_QueryRawContactIdsByNumber_00100 end");
}

/*
 * @tc.number: PbapPse_QueryNameByRawContactId_00100
 * @tc.name: QueryNameByRawContactId
 * @tc.desc: QueryNameByRawContactId
*/
HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_QueryNameByRawContactId_00100, TestSize.Level1)
{
    HILOGI("PbapPse_QueryNameByRawContactId_00100 start");
    std::vector<std::string> names;
    int32_t rawContactId = 1;
    datashareUtilsTest_->QueryNameByRawContactId(rawContactId, names);
    EXPECT_GE(names.size(), 0);
    HILOGI("PbapPse_QueryNameByRawContactId_00100 end");
}

/*
 * @tc.number: PbapPse_ComposeOwnerVcard_00100
 * @tc.name: ComposeOwnerVcard
 * @tc.desc: ComposeOwnerVcard
*/
HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_ComposeOwnerVcard_00100, TestSize.Level1)
{
    HILOGI("PbapPse_ComposeOwnerVcard_00100 start");
    int32_t vcardType = 0;
    std::string name = "";
    std::string number = "";
    std::string vcard = datashareUtilsTest_->ComposeOwnerVcard(vcardType, name, number);
    EXPECT_EQ(vcard, "");
    HILOGI("PbapPse_ComposeOwnerVcard_00100 end");
}

/*
 * @tc.number: PbapPse_ComposeOwnerVcard_00101
 * @tc.name: ComposeOwnerVcard
 * @tc.desc: ComposeOwnerVcard
*/
HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_ComposeOwnerVcard_00101, TestSize.Level1)
{
    HILOGI("PbapPse_ComposeOwnerVcard_00101 start");
    int32_t vcardType = 0;
    std::string name = "test_user_name_1";
    std::string number = "12345678900";
    std::string vcard = datashareUtilsTest_->ComposeOwnerVcard(vcardType, name, number);
    EXPECT_EQ(vcard, "BEGIN:VCARD\r\nVERSION:2.1\r\nFN:test_user_name_1\r\nTEL;HOME:12345678900\r\nEND:VCARD\r\n");
    HILOGI("PbapPse_ComposeOwnerVcard_00101 end");
}

/*
 * @tc.number: PbapPse_ComposeOwnerVcard_00102
 * @tc.name: ComposeOwnerVcard
 * @tc.desc: ComposeOwnerVcard
*/
HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_ComposeOwnerVcard_00102, TestSize.Level1)
{
    HILOGI("PbapPse_ComposeOwnerVcard_00102 start");
    int32_t vcardType = 0;
    std::string name = "";
    std::string number = "12345678900";
    std::string vcard = datashareUtilsTest_->ComposeOwnerVcard(vcardType, name, number);
    EXPECT_EQ(vcard, "BEGIN:VCARD\r\nVERSION:2.1\r\nTEL;HOME:12345678900\r\nEND:VCARD\r\n");
    HILOGI("PbapPse_ComposeOwnerVcard_00102 end");
}

/*
 * @tc.number: PbapPse_GetQueryResultCount_00100
 * @tc.name: GetQueryResultCount
 * @tc.desc: GetQueryResultCount
*/
HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_GetQueryResultCount_00100, TestSize.Level1)
{
    HILOGI("PbapPse_GetQueryResultCount_00100 start");
    std::vector<std::string> columns = {"id"};
    std::string url = "datashare:///com.ohos.contactsdataability/contacts/contact";
    DataShare::DataSharePredicates predicates;
    EXPECT_GE(datashareUtilsTest_->GetQueryResultCount(QUERY_TABLE_TYPE_CONTACT, url, predicates, columns), 0);
    EXPECT_GE(datashareUtilsTest_->GetQueryResultCount(2, url, predicates, columns), 0);
    HILOGI("PbapPse_GetQueryResultCount_00100 end");
}

/*
 * @tc.number: PbapPse_GetQueryResultCount_00200
 * @tc.name: GetQueryResultCount
 * @tc.desc: GetQueryResultCount
*/
HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_GetQueryResultCount_00200, TestSize.Level1)
{
    HILOGI("PbapPse_GetQueryResultCount_00200 start");
    std::vector<std::string> columns = {"id"};
    std::string url = "datashare:///com.ohos.contactsdataability";
    DataShare::DataSharePredicates predicates;
    EXPECT_GE(datashareUtilsTest_->GetQueryResultCount(QUERY_TABLE_TYPE_CONTACT, url, predicates, columns), 0);
    HILOGI("PbapPse_GetQueryResultCount_00200 end");
}

/*
 * @tc.number: PbapPse_ReleaseCallLogDataShareHelper_00100
 * @tc.name: ReleaseCallLogDataShareHelper
 * @tc.desc: ReleaseCallLogDataShareHelper
*/
HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_ReleaseCallLogDataShareHelper_00100, TestSize.Level1)
{
    HILOGI("PbapPse_ReleaseCallLogDataShareHelper_00100 start");
    std::string url = "datashare:///com.ohos.contactsdataability";
    EXPECT_TRUE(datashareUtilsTest_->GetCallLogDataShareHelper(url) != nullptr);
    datashareUtilsTest_->ReleaseCallLogDataShareHelper();
    datashareUtilsTest_->ReleaseContactDataShareHelper();
    HILOGI("PbapPse_ReleaseCallLogDataShareHelper_00100 end");
}

/*
 * @tc.number: PbapPse_ReleaseCallLogDataShareHelper_00200
 * @tc.name: ReleaseContactDataShareHelper
 * @tc.desc: ReleaseContactDataShareHelper
*/
HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_ReleaseCallLogDataShareHelper_00200, TestSize.Level1)
{
    HILOGI("PbapPse_ReleaseCallLogDataShareHelper_00200 start");
    EXPECT_FALSE(datashareUtilsTest_->GetContactDataShareHelper() != nullptr);
    datashareUtilsTest_->ReleaseCallLogDataShareHelper();
    datashareUtilsTest_->ReleaseContactDataShareHelper();
    HILOGI("PbapPse_ReleaseCallLogDataShareHelper_00200 end");
}

HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_CreateOneCallLog_00100, TestSize.Level1)
{
    std::shared_ptr<DataShare::DataShareResultSet> resultSet = MakePbapPseResultSet(
        {"display_name", "phone_number", "number_type", "number_type_name", "call_direction", "answer_state",
            "create_time"},
        {
            {{"display_name", "Alice"}, {"phone_number", "123456"}, {"number_type", "1"},
                {"number_type_name", "Work"}, {"call_direction", "0"}, {"answer_state", "0"},
                {"create_time", "1700000000"}},
        });
    ASSERT_EQ(resultSet->GoToFirstRow(), DataShare::E_OK);
    std::string vcard = datashareUtilsTest_->CreateOneCallLog(VERSION_21, resultSet);
    EXPECT_NE(vcard.find("MISSED"), std::string::npos);

    std::shared_ptr<DataShare::DataShareResultSet> activeSet = MakePbapPseResultSet(
        {"display_name", "phone_number", "number_type", "number_type_name", "call_direction", "answer_state",
            "create_time"},
        {
            {{"display_name", "Bob"}, {"phone_number", "654321"}, {"number_type", "1"},
                {"number_type_name", ""}, {"call_direction", "0"}, {"answer_state", "1"},
                {"create_time", "1700000001"}},
        });
    ASSERT_EQ(activeSet->GoToFirstRow(), DataShare::E_OK);
    std::string activeVcard = datashareUtilsTest_->CreateOneCallLog(VERSION_21, activeSet);
    EXPECT_NE(activeVcard.find("RECEIVED"), std::string::npos);
}

HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_CreateOneCallLog_00101, TestSize.Level1)
{
    std::vector<std::string> noColumns;
    std::vector<std::vector<std::pair<std::string, std::string>>> emptyRow = {
        std::vector<std::pair<std::string, std::string>>()
    };
    std::shared_ptr<DataShare::DataShareResultSet> emptySet = MakePbapPseResultSet(noColumns, emptyRow);
    std::string vcard = datashareUtilsTest_->CreateOneCallLog(VERSION_21, emptySet);
    EXPECT_EQ(vcard.find("MISSED"), std::string::npos);
    EXPECT_EQ(datashareUtilsTest_->GetCallLogTimePara(emptySet), "");
    EXPECT_EQ(datashareUtilsTest_->ToRfc2455Format(emptySet), "");
}

HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_GetCallLogTimePara_00100, TestSize.Level1)
{
    std::shared_ptr<DataShare::DataShareResultSet> outgoing = MakePbapPseResultSet({"call_direction", "answer_state"},
        {
            {{"call_direction", "1"}, {"answer_state", "0"}},
        });
    ASSERT_EQ(outgoing->GoToFirstRow(), DataShare::E_OK);
    EXPECT_EQ(datashareUtilsTest_->GetCallLogTimePara(outgoing), "DIALED");

    std::shared_ptr<DataShare::DataShareResultSet> incoming = MakePbapPseResultSet({"call_direction", "answer_state"},
        {
            {{"call_direction", "0"}, {"answer_state", "1"}},
        });
    ASSERT_EQ(incoming->GoToFirstRow(), DataShare::E_OK);
    EXPECT_EQ(datashareUtilsTest_->GetCallLogTimePara(incoming), "RECEIVED");

    std::shared_ptr<DataShare::DataShareResultSet> missed = MakePbapPseResultSet({"call_direction", "answer_state"},
        {
            {{"call_direction", "0"}, {"answer_state", "0"}},
        });
    ASSERT_EQ(missed->GoToFirstRow(), DataShare::E_OK);
    EXPECT_EQ(datashareUtilsTest_->GetCallLogTimePara(missed), "MISSED");

    std::shared_ptr<DataShare::DataShareResultSet> invalidDirection =
        MakePbapPseResultSet({"call_direction", "answer_state"},
            {
                {{"call_direction", "5"}, {"answer_state", "0"}},
            });
    ASSERT_EQ(invalidDirection->GoToFirstRow(), DataShare::E_OK);
    EXPECT_EQ(datashareUtilsTest_->GetCallLogTimePara(invalidDirection), "");

    std::shared_ptr<DataShare::DataShareResultSet> noAnswerState = MakePbapPseResultSet({"call_direction"},
        {
            {{"call_direction", "0"}},
        });
    ASSERT_EQ(noAnswerState->GoToFirstRow(), DataShare::E_OK);
    EXPECT_EQ(datashareUtilsTest_->GetCallLogTimePara(noAnswerState), "");
}

static void CheckQueryNameByRawContactId(PbabPseDataShareUtils &utils,
    std::shared_ptr<PbapPseFakeDataShareHelper> &helper, std::vector<std::string> &names)
{
    constexpr int32_t rawContactId = 7;
    helper->queryResult_ = MakePbapPseResultSet({"detail_info"}, {{{"detail_info", "Alice"}}});
    names.clear();
    utils.QueryNameByRawContactId(rawContactId, names);
    EXPECT_EQ(names.size(), 1);
    EXPECT_EQ(names[0], "Alice,7");
    helper->queryResult_ = MakePbapPseResultSet({"other"}, {{{"other", "x"}}});
    names.clear();
    utils.QueryNameByRawContactId(rawContactId, names);
    EXPECT_TRUE(names.empty());
    helper->queryResult_ = MakePbapPseResultSet({"detail_info"},
        std::vector<std::vector<std::pair<std::string, std::string>>>{});
    names.clear();
    utils.QueryNameByRawContactId(rawContactId, names);
    EXPECT_TRUE(names.empty());
    auto failedDetail = MakePbapPseResultSet({"detail_info"}, {{{"detail_info", "Alice"}}});
    failedDetail->failedStringColumns_.insert("detail_info");
    helper->queryResult_ = failedDetail;
    names.clear();
    utils.QueryNameByRawContactId(rawContactId, names);
    EXPECT_TRUE(names.empty());
}

HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_ContactQueries_00100, TestSize.Level1)
{
    auto helper = std::make_shared<PbapPseFakeDataShareHelper>();
    datashareUtilsTest_->mCallDataShareHelper_ = helper;
    helper->queryResult_ = MakePbapPseResultSet({"id", "display_name"},
        {
            {{"id", "1"}, {"display_name", "Alice"}},
            {{"id", "2"}, {"display_name", ""}},
        });
    std::vector<std::string> names;
    datashareUtilsTest_->GetContactNameList(names, ORDER_BY_ALPHABETICAL);
    EXPECT_EQ(names.size(), 2);
    EXPECT_EQ(names[0], "Alice,1");
    EXPECT_EQ(names[1], "Unknown name,2");
    names.clear();
    datashareUtilsTest_->GetContactNameList(names, ORDER_BY_INDEXED);
    EXPECT_EQ(names.size(), 2);

    CheckQueryNameByRawContactId(*datashareUtilsTest_, helper, names);

    helper->queryResult_ = MakePbapPseResultSet({"raw_contact_id"}, {{{"raw_contact_id", "9"}}});
    std::vector<int32_t> rawContactIds;
    datashareUtilsTest_->QueryRawContactIdsByNumber("123", rawContactIds);
    EXPECT_EQ(rawContactIds.size(), 1);
    EXPECT_EQ(rawContactIds[0], 9);
    rawContactIds.clear();
    datashareUtilsTest_->QueryRawContactIdsByNumber("123456789012", rawContactIds);
    EXPECT_EQ(rawContactIds.size(), 1);
    helper->queryResult_ = MakePbapPseResultSet({"other"}, {{{"other", "x"}}});
    rawContactIds.clear();
    datashareUtilsTest_->QueryRawContactIdsByNumber("123", rawContactIds);
    EXPECT_TRUE(rawContactIds.empty());
    datashareUtilsTest_->ReleaseContactDataShareHelper();
    EXPECT_EQ(datashareUtilsTest_->mCallDataShareHelper_, nullptr);
}

HWTEST_F(PbabPseDataShareUtilsTest, PbapPse_GetQueryResultCountAndCompose_00100, TestSize.Level1)
{
    auto callLogHelper = std::make_shared<PbapPseFakeDataShareHelper>();
    callLogHelper->queryResult_ = MakePbapPseResultSet(
        {"display_name", "phone_number", "number_type", "number_type_name", "call_direction", "answer_state",
            "create_time"},
        {
            {{"display_name", "Alice"}, {"phone_number", "123"}, {"number_type", "1"},
                {"number_type_name", "Work"}, {"call_direction", "0"}, {"answer_state", "0"},
                {"create_time", "1700000000"}},
            {{"display_name", "Bob"}, {"phone_number", "456"}, {"number_type", "1"},
                {"number_type_name", "Home"}, {"call_direction", "1"}, {"answer_state", "1"},
                {"create_time", "1700000001"}},
        });
    datashareUtilsTest_->mCallLogDataShareHelper_ = callLogHelper;
    datashareUtilsTest_->lastUrl_ = "datashare:///com.ohos.calllogability/calls/calllog";
    std::string vcard = datashareUtilsTest_->ComposeCallLogVcard(COMBINED_CALL_HISTORY, VERSION_21, 2, 1);
    EXPECT_NE(vcard, "");
    std::vector<std::string> names;
    datashareUtilsTest_->GetCallHistoryList(names, COMBINED_CALL_HISTORY);
    EXPECT_EQ(names.size(), 2);

    DataShare::DataSharePredicates predicates;
    std::vector<std::string> columns = {"id"};
    std::string url = "datashare:///com.ohos.calllogability/calls/calllog";
    EXPECT_EQ(datashareUtilsTest_->GetQueryResultCount(QUERY_TABLE_TYPE_CALLLOG, url, predicates, columns), 2);
    datashareUtilsTest_->mCallDataShareHelper_ = callLogHelper;
    callLogHelper->queryResult_ = MakePbapPseResultSet({"id"}, {{{"id", "1"}}});
    std::string contactUrl = "datashare:///com.ohos.contactsdataability/contacts/contact";
    EXPECT_EQ(datashareUtilsTest_->GetQueryResultCount(QUERY_TABLE_TYPE_CONTACT, contactUrl, predicates, columns), 1);
}
}  // namespace Bluetooth
}  // namespace OHOS
