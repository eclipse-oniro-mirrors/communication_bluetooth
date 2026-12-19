
/*
 * Copyright (c) 2023-2024 Huawei Device Co., Ltd. All rights reserved.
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
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <vector>
#include <cstdint>
#include <optional>
#include <map>
#include <cstdlib>
#include "datashare_result_set.h"
#include "map_mse_content.h"
#include "bluetooth_host.h"
#include "bluetooth_log.h"
#include "../../map_mse/service/data_share_helper_impl_test.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace bluetooth {
using namespace OHOS::Bluetooth;

constexpr int32_t DECIMAL_BASE = 10;

class MapMseFakeResultSet : public DataShare::DataShareResultSet {
public:
    std::vector<std::string> columns_;
    std::vector<std::map<std::string, std::string>> rows_;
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
        if (iter == rows_[rowIndex_].end()) { return -1; }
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

static std::shared_ptr<MapMseFakeResultSet> MakeMapMseResultSet(const std::vector<std::string> &columns,
    const std::vector<std::map<std::string, std::string>> &rows)
{
    auto resultSet = std::make_shared<MapMseFakeResultSet>();
    resultSet->columns_ = columns;
    resultSet->rows_ = rows;
    return resultSet;
}

class MapMseFakeDataShareHelper : public DataShareHelperImplTest {
public:
    std::shared_ptr<DataShare::DataShareResultSet> infoResult_ = nullptr;
    std::shared_ptr<DataShare::DataShareResultSet> contactResult_ = nullptr;

    std::shared_ptr<DataShare::DataShareResultSet> Query(Uri &uri, const DataShare::DataSharePredicates &,
        std::vector<std::string> &, DataShare::DatashareBusinessError *) override
    {
        if (uri.ToString().find("contacts") != std::string::npos) {
            return contactResult_;
        }
        return infoResult_;
    }
};

constexpr int32_t TIME = 4;
static BluetoothHost *host_;

class MapMseContentTest : public testing::Test {
public:
    MapMseContentTest() {}
    ~MapMseContentTest() {}
    std::unique_ptr<MapMseContent> mapMseContent = nullptr;
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
};

void MapMseContentTest::SetUpTestCase(void)
{
    HILOGI("SetUpTestCase start");
    host_ = &BluetoothHost::GetDefaultHost();

    bool isBleEnable = host_->IsBleEnabled();
    bool isBrEnable = host_->IsBrEnabled();
    HILOGI("isBleEnable = %{public}d, isBrEnable = %{public}d", isBleEnable, isBrEnable);

    if (!isBrEnable) {
        host_->EnableBle();
        host_->EnableBt();
        sleep(TIME);
    }
}

void MapMseContentTest::TearDownTestCase(void) {}

void MapMseContentTest::SetUp()
{
    mapMseContent = std::make_unique<MapMseContent>();
    mapMseContent->smsDataShareHelper_ = std::make_shared<DataShareHelperImplTest>();
}

void MapMseContentTest::TearDown() {}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_GetMessageListing_001, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_GetMessageListing_001 start");
    std::string folderName = "";
    std::vector<uint8_t> myParams {50, 0};
    std::shared_ptr<MapMseAppParams> appParams = std::make_shared<MapMseAppParams>(myParams);
    std::string version = "";
    int32_t listSize = 1;
    bool hasUnRead = true;
    std::string res = mapMseContent->GetMessageListing(folderName, appParams, version, listSize, hasUnRead);
    HILOGI("MapMseContentTest_UnitTest_GetMessageListing_001BJJ %{public}s", res.c_str());
    EXPECT_NE(res, "");
    mapMseContent->smsDataShareHelper_ = nullptr;
    res = mapMseContent->GetMessageListing(folderName, appParams, version, listSize, hasUnRead);
    EXPECT_EQ(res, "");
    mapMseContent->CreateSmsDataShareHelper();
    HILOGI("MapMseContentTest_UnitTest_GetMessageListing_001 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_GetMessageListingSize_001, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_GetMessageListingSize_001 start");
    std::string folderName = "";
    std::shared_ptr<MapMseAppParams> appParams = std::make_shared<MapMseAppParams>();
    bool hasUnRead = true;
    int32_t res = mapMseContent->GetMessageListingSize(folderName, appParams, hasUnRead);
    HILOGI("MapMseContentTest_UnitTest_GetMessageListingSize_001 %{public}d", res);
    EXPECT_EQ(res, 0);
    mapMseContent->smsDataShareHelper_ = nullptr;
    res = mapMseContent->GetMessageListingSize(folderName, appParams, hasUnRead);
    EXPECT_EQ(res, 0);
    mapMseContent->CreateSmsDataShareHelper();
    HILOGI("MapMseContentTest_UnitTest_GetMessageListingSize_001 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_GetMessage_001, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_GetMessage_001 start");
    std::string handleStr = "0x01";
    std::shared_ptr<MapMseAppParams> appParams = std::make_shared<MapMseAppParams>();
    std::string version = "";
    std::string res = mapMseContent->GetMessage(handleStr, appParams, version);
    HILOGI("MapMseContentTest_UnitTest_GetMessage_001 %{public}s", res.c_str());
    EXPECT_EQ(res, "");
    handleStr = "";
    res = mapMseContent->GetMessage(handleStr, appParams, version);
    EXPECT_EQ(res, "");
    handleStr = "0xtest";
    res = mapMseContent->GetMessage(handleStr, appParams, version);
    EXPECT_EQ(res, "");
    handleStr = "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF";
    res = mapMseContent->GetMessage(handleStr, appParams, version);
    EXPECT_EQ(res, "");
    handleStr = "8000000000000000";
    res = mapMseContent->GetMessage(handleStr, appParams, version);
    EXPECT_EQ(res, "");
    handleStr = "7FFFFFFFFFFFFFFF";
    res = mapMseContent->GetMessage(handleStr, appParams, version);
    EXPECT_EQ(res, "");
    HILOGI("MapMseContentTest_UnitTest_GetMessage_001 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_GetSmsMessageListingSize_001, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_GetSmsMessageListingSize_001 start");
    std::string folderName = "";
    std::shared_ptr<MapMseAppParams> appParams = std::make_shared<MapMseAppParams>();
    bool hasUnRead = true;
    int32_t  res = mapMseContent->GetSmsMessageListingSize(folderName, appParams, hasUnRead);
    HILOGI("MapMseContentTest_UnitTest_GetMessageListing_001 %{public}d", res);
    EXPECT_EQ(res, 0);
    HILOGI("MapMseContentTest_UnitTest_GetSmsMessageListingSize_001 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_GetSmsMessageListing_001, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_GetSmsMessageListing_001 start");
    std::string folderName = "";
    std::shared_ptr<MapMseAppParams> appParams = std::make_shared<MapMseAppParams>();
    std::vector<std::unique_ptr<MseMessageElement>> messageList;
    bool hasUnRead = true;
    messageList = mapMseContent->GetSmsMessageListing(folderName, appParams, hasUnRead);
    EXPECT_EQ(messageList.size(), 0);
    folderName = MAP_MSE_FOLDER_NAME_DRAFT;
    messageList = mapMseContent->GetSmsMessageListing(folderName, appParams, hasUnRead);
    EXPECT_EQ(messageList.size(), 0);
    hasUnRead = false;
    messageList = mapMseContent->GetSmsMessageListing(folderName, appParams, hasUnRead);
    EXPECT_EQ(messageList.size(), 0);
    folderName = MAP_MSE_FOLDER_NAME_INBOX;
    messageList = mapMseContent->GetSmsMessageListing(folderName, appParams, hasUnRead);
    EXPECT_EQ(messageList.size(), 0);
    HILOGI("MapMseContentTest_UnitTest_GetSmsMessageListing_001 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_GetSmsMessage_001, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_GetSmsMessage_001 start");
    int64_t handle = 0x01;
    std::string res = mapMseContent->GetSmsMessage(handle);
    EXPECT_NE(res, "");
    HILOGI("MapMseContentTest_UnitTest_GetSmsMessage_001 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_SetSmsMessageVcardData_001, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_SetSmsMessageVcardData_001 start");
    std::shared_ptr<MapMseBMessageSms> message = std::make_shared<MapMseBMessageSms>();
    std::string number = "";
    bool hasUnRead = true;
    mapMseContent->SetSmsMessageVcardData(message, number, hasUnRead);
    number = "0x01";
    mapMseContent->SetSmsMessageVcardData(message, number, hasUnRead);
    hasUnRead = false;
    mapMseContent->SetSmsMessageVcardData(message, number, hasUnRead);
    HILOGI("MapMseContentTest_UnitTest_SetSmsMessageVcardData_001 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_GetConversationListing_001, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_GetConversationListing_001 start");
    EXPECT_EQ(mapMseContent->GetConversationListing(), "");
    HILOGI("MapMseContentTest_UnitTest_GetConversationListing_001 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_EncodeSmsMessageListing_001, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_EncodeSmsMessageListing_001 start");
    std::vector<std::unique_ptr<MseMessageElement>> messageList;
    std::string version = "";
    EXPECT_NE(mapMseContent->EncodeSmsMessageListing(messageList, version), "");
    HILOGI("MapMseContentTest_UnitTest_EncodeSmsMessageListing_001 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_ParseSmsMessageListingSizeResult_001, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_ParseSmsMessageListingSizeResult_001 start");
    std::shared_ptr<DataShare::DataShareResultSet> resultSet = std::make_shared<DataShare::DataShareResultSet>();
    std::string folderName = "";
    int32_t count = 1;
    bool hasUnRead;
    mapMseContent->ParseSmsMessageListingSizeResult(resultSet, folderName, count, hasUnRead);
    HILOGI("MapMseContentTest_UnitTest_ParseSmsMessageListingSizeResult_001 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_ParseSmsMessageListingResult_001, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_ParseSmsMessageListingResult_001 start");
    std::shared_ptr<DataShare::DataShareResultSet> resultSet = std::make_shared<DataShare::DataShareResultSet>();
    std::string folderName = "draft";
    std::shared_ptr<MapMseAppParams> appParams = std::make_shared<MapMseAppParams>();
    std::vector<std::unique_ptr<MseMessageElement>> messageList;
    bool hasUnRead;
    mapMseContent->ParseSmsMessageListingResult(resultSet, folderName, appParams, messageList, hasUnRead);
    HILOGI("MapMseContentTest_UnitTest_ParseSmsMessageListingResult_001 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_ParseSmsMessageListingResult_002, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_ParseSmsMessageListingResult_002 start");
    std::shared_ptr<DataShare::DataShareResultSet> resultSet = std::make_shared<DataShare::DataShareResultSet>();
    std::string folderName = "";
    std::shared_ptr<MapMseAppParams> appParams = std::make_shared<MapMseAppParams>();
    std::vector<std::unique_ptr<MseMessageElement>> messageList;
    bool hasUnRead;
    mapMseContent->ParseSmsMessageListingResult(resultSet, folderName, appParams, messageList, hasUnRead);
    HILOGI("MapMseContentTest_UnitTest_ParseSmsMessageListingResult_002 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_SetSmsMessageListingQueryParam_001, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_SetSmsMessageListingQueryParam_001 start");
    std::string folderName = "draft";
    std::shared_ptr<MapMseAppParams> appParams = std::make_shared<MapMseAppParams>();
    DataShare::DataSharePredicates predicates;
    std::vector<std::string> columns;
    Uri uri{""};
    mapMseContent->SetSmsMessageListingQueryParam(folderName, appParams, predicates, columns, uri);

    folderName = "inbox";
    mapMseContent->SetSmsMessageListingQueryParam(folderName, appParams, predicates, columns, uri);

    folderName = "outbox";
    mapMseContent->SetSmsMessageListingQueryParam(folderName, appParams, predicates, columns, uri);

    folderName = "sent";
    mapMseContent->SetSmsMessageListingQueryParam(folderName, appParams, predicates, columns, uri);

    folderName = "deleted";
    mapMseContent->SetSmsMessageListingQueryParam(folderName, appParams, predicates, columns, uri);

    folderName = "";
    mapMseContent->SetSmsMessageListingQueryParam(folderName, appParams, predicates, columns, uri);

    folderName = "deleted";
    mapMseContent->SetSmsMessageListingQueryParam(folderName, appParams, predicates, columns, uri);
    HILOGI("MapMseContentTest_UnitTest_SetSmsMessageListingQueryParam_001 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_SetOtherFiltersQueryParam_001, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_SetOtherFiltersQueryParam_001 start");
    std::string folderName = "draft";
    std::vector<uint8_t> raw{PARAM_FILTER_READ_STATUS, TAG_LEN_FILTER_READ_STATUS, 0x10};
    std::shared_ptr<MapMseAppParams> appParams = std::make_shared<MapMseAppParams>(raw);
    DataShare::DataSharePredicates predicates;
    mapMseContent->SetOtherFiltersQueryParam(folderName, appParams, predicates);
    HILOGI("MapMseContentTest_UnitTest_SetOtherFiltersQueryParam_001 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_SetOtherFiltersQueryParam_002, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_SetOtherFiltersQueryParam_002 start");
    std::string folderName = "draft";
    std::vector<uint8_t> raw{PARAM_FILTER_PERIOD_BEGIN, 0x02, 0x10, 0x10};
    std::shared_ptr<MapMseAppParams> appParams = std::make_shared<MapMseAppParams>(raw);
    DataShare::DataSharePredicates predicates;
    mapMseContent->SetOtherFiltersQueryParam(folderName, appParams, predicates);

    folderName = "";
    mapMseContent->SetOtherFiltersQueryParam(folderName, appParams, predicates);
    HILOGI("MapMseContentTest_UnitTest_SetOtherFiltersQueryParam_002 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_SetOtherFiltersQueryParam_003, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_SetOtherFiltersQueryParam_003 start");
    std::string folderName = "draft";
    std::vector<uint8_t> raw{PARAM_FILTER_PERIOD_END, 0x02, 0x10, 0x10};
    std::shared_ptr<MapMseAppParams> appParams = std::make_shared<MapMseAppParams>(raw);
    DataShare::DataSharePredicates predicates;
    mapMseContent->SetOtherFiltersQueryParam(folderName, appParams, predicates);

    folderName = "";
    mapMseContent->SetOtherFiltersQueryParam(folderName, appParams, predicates);
    HILOGI("MapMseContentTest_UnitTest_SetOtherFiltersQueryParam_003 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_SetOtherFiltersQueryParam_004, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_SetOtherFiltersQueryParam_004 start");
    std::string folderName = "draft";
        std::vector<uint8_t> raw{
        PARAM_CONVERSATION_ID,
        TAG_LEN_CONVERSATION_ID,
        0x10,
        0x10,
        0x10,
        0x10,
        0x10,
        0x10,
        0x10,
        0x10,
        0x10,
        0x10,
        0x10,
        0x10,
        0x10,
        0x10,
        0x10,
        0x10,
    };
    std::shared_ptr<MapMseAppParams> appParams = std::make_shared<MapMseAppParams>(raw);
    DataShare::DataSharePredicates predicates;
    mapMseContent->SetOtherFiltersQueryParam(folderName, appParams, predicates);

    folderName = "";
    mapMseContent->SetOtherFiltersQueryParam(folderName, appParams, predicates);
    HILOGI("MapMseContentTest_UnitTest_SetOtherFiltersQueryParam_004 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_QueryContactNameByNumber_001, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_QueryContactNameByNumber_001 start");
    std::string name = mapMseContent->QueryContactNameByNumber("");
    EXPECT_EQ(name, "");
    HILOGI("MapMseContentTest_UnitTest_QueryContactNameByNumber_001 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_QueryContactEmailsByContactId_001, TestSize.Level1)
{
    HILOGI("MapMseContentTest_UnitTest_QueryContactEmailsByContactId_001 start");
    std::vector<std::string> result = mapMseContent->QueryContactEmailsByContactId(0);
    EXPECT_EQ(result.size(), 0);
    HILOGI("MapMseContentTest_UnitTest_QueryContactEmailsByContactId_001 end");
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_GetMessageListingSize_002, TestSize.Level1)
{
    auto helper = std::make_shared<MapMseFakeDataShareHelper>();
    helper->infoResult_ = MakeMapMseResultSet({"is_read"},
        {
            {{"is_read", "0"}},
            {{"is_read", "1"}},
        });
    mapMseContent->smsDataShareHelper_ = helper;
    auto appParams = std::make_shared<MapMseAppParams>();
    bool hasUnRead = false;
    int32_t size = mapMseContent->GetMessageListingSize(MAP_MSE_FOLDER_NAME_INBOX, appParams, hasUnRead);
    EXPECT_EQ(size, 2);
    EXPECT_TRUE(hasUnRead);
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_GetMessageListing_002, TestSize.Level1)
{
    auto helper = std::make_shared<MapMseFakeDataShareHelper>();
    helper->infoResult_ = MakeMapMseResultSet(
        {"msg_id", "is_sender", "receiver_number", "sender_number", "start_time", "msg_title",
            "msg_content", "is_read"},
        {
            {{"msg_id", "1"}, {"is_sender", "0"}, {"receiver_number", "123"}, {"sender_number", ""},
                {"start_time", "1700000000"}, {"msg_title", "hello"}, {"msg_content", "body"}, {"is_read", "0"}},
            {{"msg_id", "2"}, {"is_sender", "1"}, {"receiver_number", ""}, {"sender_number", "456"},
                {"start_time", "1700000001"}, {"msg_title", ""}, {"msg_content", "body2"}, {"is_read", "1"}},
        });
    helper->contactResult_ = MakeMapMseResultSet({"raw_contact_id", "detail_info"},
        {
            {{"raw_contact_id", "7"}, {"detail_info", "Alice"}},
            {{"raw_contact_id", "7"}, {"detail_info", "alice@example.com"}},
        });
    mapMseContent->smsDataShareHelper_ = helper;
    auto appParams = std::make_shared<MapMseAppParams>();
    appParams->maxListCount_ = 2;
    appParams->listStartOffSet_ = 0;
    int32_t listSize = 0;
    bool hasUnRead = false;
    std::string result =
        mapMseContent->GetMessageListing(MAP_MSE_FOLDER_NAME_INBOX, appParams, MAP_V10_STR, listSize, hasUnRead);
    EXPECT_NE(result, "");
    EXPECT_EQ(listSize, 2);
    EXPECT_TRUE(hasUnRead);

    mapMseContent->messageListingVersion_ = MAP_MESSAGE_LISTING_FORMAT_V11;
    appParams->filterMessageHandle_ = 7;
    listSize = 0;
    hasUnRead = false;
    result = mapMseContent->GetMessageListing(MAP_MSE_FOLDER_NAME_INBOX, appParams, MAP_V11_STR, listSize, hasUnRead);
    EXPECT_NE(result, "");
    EXPECT_EQ(listSize, 2);

    auto emptyHelper = std::make_shared<MapMseFakeDataShareHelper>();
    mapMseContent->smsDataShareHelper_ = emptyHelper;
    auto noLimitParams = std::make_shared<MapMseAppParams>();
    bool unRead = false;
    EXPECT_TRUE(mapMseContent->GetSmsMessageListing(MAP_MSE_FOLDER_NAME_INBOX, noLimitParams, unRead).empty());
    noLimitParams->maxListCount_ = 1;
    unRead = false;
    EXPECT_TRUE(mapMseContent->GetSmsMessageListing(MAP_MSE_FOLDER_NAME_INBOX, noLimitParams, unRead).empty());
    auto offsetOnlyParams = std::make_shared<MapMseAppParams>();
    offsetOnlyParams->listStartOffSet_ = 0;
    unRead = false;
    EXPECT_TRUE(mapMseContent->GetSmsMessageListing(MAP_MSE_FOLDER_NAME_INBOX, offsetOnlyParams, unRead).empty());
}

HWTEST_F(MapMseContentTest, MapMseContentTest_UnitTest_GetSmsMessage_002, TestSize.Level1)
{
    auto helper = std::make_shared<MapMseFakeDataShareHelper>();
    helper->infoResult_ = MakeMapMseResultSet(
        {"is_read", "is_sender", "receiver_number", "sender_number", "msg_content"},
        {
            {{"is_read", "1"}, {"is_sender", "0"}, {"receiver_number", "123"}, {"sender_number", ""},
                {"msg_content", "body"}},
            {{"is_read", "0"}, {"is_sender", "1"}, {"receiver_number", ""}, {"sender_number", "456"},
                {"msg_content", "body2"}},
        });
    helper->contactResult_ = MakeMapMseResultSet({"raw_contact_id", "detail_info"},
        {
            {{"raw_contact_id", "7"}, {"detail_info", "Alice"}},
        });
    mapMseContent->smsDataShareHelper_ = helper;
    auto appParams = std::make_shared<MapMseAppParams>();
    std::string result = mapMseContent->GetMessage("0400000000000001", appParams, MAP_V10_STR);
    EXPECT_NE(result, "");
    result = mapMseContent->GetMessage("0800000000000001", appParams, MAP_V10_STR);
    EXPECT_NE(result, "");
    mapMseContent->smsDataShareHelper_ = nullptr;
    result = mapMseContent->GetMessage("0400000000000001", appParams, MAP_V10_STR);
    EXPECT_EQ(result, "");
    EXPECT_EQ(mapMseContent->QueryContactIdByNumber("123"), -1);
}
}  // namespace bluetooth
}  // namespace OHOS
