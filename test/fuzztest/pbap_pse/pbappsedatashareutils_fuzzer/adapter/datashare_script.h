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

#ifndef DATASHARE_SCRIPT_H
#define DATASHARE_SCRIPT_H

#include <map>
#include <string>
#include <vector>

namespace OHOS {
namespace DataShare {
namespace Test {
// Rows scripted by the fuzz driver. Values are kept as text and parsed when read.
struct ScriptedTable {
    std::vector<std::string> columns;
    std::vector<std::vector<std::string>> rows;
};

// Replace the tables served by the DataShareHelper test double. Keys: calllog / raw_contact /
// contact_data / contact. A key that is absent makes Query return nullptr for its URIs.
void SetScriptedTables(const std::map<std::string, ScriptedTable> &tables);

// Table selection by URI in a fixed order: calllog, raw_contact, contact_data, then contact as the
// fallback ("contact" is a substring of the other contact URIs). Returns nullptr when no table matches.
const ScriptedTable *FindScriptedTable(const std::string &uri);
}
}
}

#endif  // DATASHARE_SCRIPT_H
