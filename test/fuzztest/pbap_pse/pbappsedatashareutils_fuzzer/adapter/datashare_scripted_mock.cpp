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

#include "datashare_helper.h"

#include <cerrno>
#include <climits>
#include <cstdlib>

namespace OHOS {
namespace DataShare {
namespace Test {
namespace {
// Order matters: "contact" is a substring of "raw_contact" and "contact_data"
const char *const TABLE_ORDER[] = {"calllog", "raw_contact", "contact_data", "contact"};

std::map<std::string, ScriptedTable> g_scriptedTables;
}

void SetScriptedTables(const std::map<std::string, ScriptedTable> &tables)
{
    g_scriptedTables = tables;
}

const ScriptedTable *FindScriptedTable(const std::string &uri)
{
    for (const char *key : TABLE_ORDER) {
        if (uri.find(key) != std::string::npos) {
            auto it = g_scriptedTables.find(key);
            return it != g_scriptedTables.end() ? &it->second : nullptr;
        }
    }
    return nullptr;
}
}

namespace {
// Text to int64_t without exceptions; false when the text is not a plain decimal integer
bool ParseInt64(const std::string &text, int64_t &out)
{
    constexpr int DECIMAL_BASE = 10;
    if (text.empty()) {
        return false;
    }
    errno = 0;
    char *end = nullptr;
    long long value = std::strtoll(text.c_str(), &end, DECIMAL_BASE);
    if (end == text.c_str() || *end != '\0' || errno == ERANGE) {
        return false;
    }
    out = static_cast<int64_t>(value);
    return true;
}
}

bool DataShareResultSet::IsOnRow(int columnIndex) const
{
    return table_ != nullptr && cursor_ >= 0 && static_cast<size_t>(cursor_) < table_->rows.size() &&
        columnIndex >= 0 && static_cast<size_t>(columnIndex) < table_->columns.size();
}

int DataShareResultSet::GetColumnIndex(const std::string &columnName, int &columnIndex)
{
    if (table_ != nullptr) {
        for (size_t i = 0; i < table_->columns.size(); i++) {
            if (table_->columns[i] == columnName) {
                columnIndex = static_cast<int>(i);
                return E_OK;
            }
        }
    }
    return E_ERROR;
}

int DataShareResultSet::GetString(int columnIndex, std::string &value)
{
    if (!IsOnRow(columnIndex)) {
        return E_ERROR;
    }
    value = table_->rows[static_cast<size_t>(cursor_)][static_cast<size_t>(columnIndex)];
    return E_OK;
}

int DataShareResultSet::GetLong(int columnIndex, int64_t &value)
{
    if (!IsOnRow(columnIndex)) {
        return E_ERROR;
    }
    int64_t parsed = 0;
    if (!ParseInt64(table_->rows[static_cast<size_t>(cursor_)][static_cast<size_t>(columnIndex)], parsed)) {
        return E_ERROR;
    }
    value = parsed;
    return E_OK;
}

int DataShareResultSet::GetInt(int columnIndex, int &value)
{
    if (!IsOnRow(columnIndex)) {
        return E_ERROR;
    }
    int64_t parsed = 0;
    if (!ParseInt64(table_->rows[static_cast<size_t>(cursor_)][static_cast<size_t>(columnIndex)], parsed)) {
        return E_ERROR;
    }
    if (parsed < INT32_MIN || parsed > INT32_MAX) {
        return E_ERROR;
    }
    value = static_cast<int>(parsed);
    return E_OK;
}

int DataShareResultSet::GoToFirstRow()
{
    if (table_ == nullptr || table_->rows.empty()) {
        cursor_ = -1;
        return E_ERROR;
    }
    cursor_ = 0;
    return E_OK;
}

int DataShareResultSet::GoToNextRow()
{
    if (table_ == nullptr || cursor_ < 0 ||
        static_cast<size_t>(cursor_ + 1) >= table_->rows.size()) {
        cursor_ = -1;
        return E_ERROR;
    }
    cursor_++;
    return E_OK;
}

int32_t DataShareResultSet::GetRowCount(int32_t &count)
{
    count = table_ != nullptr ? static_cast<int32_t>(table_->rows.size()) : 0;
    return E_OK;
}

int DataShareResultSet::Close()
{
    cursor_ = -1;
    return E_OK;
}

std::shared_ptr<DataShareResultSet> DataShareHelper::Query(Uri &uri, const DataSharePredicates &predicates,
    std::vector<std::string> &columns, DatashareBusinessError *businessError)
{
    (void)predicates;
    (void)columns;
    (void)businessError;
    const Test::ScriptedTable *table = Test::FindScriptedTable(uri.ToString());
    if (table == nullptr) {
        return nullptr;
    }
    return std::make_shared<DataShareResultSet>(std::make_shared<Test::ScriptedTable>(*table));
}
}
}
