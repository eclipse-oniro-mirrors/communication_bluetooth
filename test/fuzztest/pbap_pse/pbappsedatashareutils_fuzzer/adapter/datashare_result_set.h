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

#ifndef DATASHARE_RESULT_SET_H
#define DATASHARE_RESULT_SET_H

#include <cstdint>
#include <memory>
#include <string>

#include "datashare_script.h"

namespace OHOS {
namespace DataShare {
// Cursor over one scripted table. Every accessor returns E_ERROR and touches no memory when the result
// set has no table, the cursor is not on a row, or the column index is out of range.
class DataShareResultSet {
public:
    DataShareResultSet() = default;
    explicit DataShareResultSet(std::shared_ptr<Test::ScriptedTable> table) : table_(std::move(table)) {}

    int GetColumnIndex(const std::string &columnName, int &columnIndex);
    int GetString(int columnIndex, std::string &value);
    int GetLong(int columnIndex, int64_t &value);
    int GetInt(int columnIndex, int &value);
    int GoToFirstRow();
    int GoToNextRow();
    int32_t GetRowCount(int32_t &count);
    int Close();

private:
    bool IsOnRow(int columnIndex) const;

    std::shared_ptr<Test::ScriptedTable> table_;
    int cursor_ = -1;
};
}
}

#endif  // DATASHARE_RESULT_SET_H
