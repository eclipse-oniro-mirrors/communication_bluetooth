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
#include <utility>
#include <vector>

#undef private
#define private public

#include "map_mse_appparams_fuzzer.h"
#include "permission_manager.h"
#include "map_mse_appparams.h"
#include "bluetooth_log.h"
#include "securec.h"
#include <map>
#include "fuzzer/FuzzedDataProvider.h"

using namespace std;
using namespace OHOS::Bluetooth;

map<uint8_t, uint8_t> appParamsFuncs = {
    {OHOS::bluetooth::PARAM_MAX_LIST_COUNT, OHOS::bluetooth::TAG_LEN_MAX_LIST_COUNT},
    {OHOS::bluetooth::PARAM_LIST_START_OFF_SET, OHOS::bluetooth::TAG_LEN_LIST_START_OFF_SET},
    {OHOS::bluetooth::PARAM_FILTER_MESSAGE_TYPE, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_TYPE},
    {OHOS::bluetooth::PARAM_FILTER_PERIOD_BEGIN, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_TYPE},
    {OHOS::bluetooth::PARAM_FILTER_PERIOD_END, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_TYPE},
    {OHOS::bluetooth::PARAM_FILTER_READ_STATUS, OHOS::bluetooth::TAG_LEN_FILTER_READ_STATUS},
    {OHOS::bluetooth::PARAM_FILTER_RECIPIENT, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_TYPE},
    {OHOS::bluetooth::PARAM_FILTER_ORIGINATOR, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_TYPE},
    {OHOS::bluetooth::PARAM_FILTER_PRIORITY, OHOS::bluetooth::TAG_LEN_FILTER_PRIORITY},
    {OHOS::bluetooth::PARAM_ATTACHMENT, OHOS::bluetooth::TAG_LEN_ATTACHMENT},
    {OHOS::bluetooth::PARAM_TRANSPARENT, OHOS::bluetooth::TAG_LEN_TRANSPARENT},
    {OHOS::bluetooth::PARAM_RETRY, OHOS::bluetooth::TAG_LEN_RETRY},
    {OHOS::bluetooth::PARAM_NEW_MESSAGE, OHOS::bluetooth::TAG_LEN_NEW_MESSAGE},
    {OHOS::bluetooth::PARAM_NOTIFICATION_STATUS, OHOS::bluetooth::TAG_LEN_NOTIFICATION_STATUS},
    {OHOS::bluetooth::PARAM_MAS_INSTANCEID, OHOS::bluetooth::TAG_LEN_MAS_INSTANCEID},
    {OHOS::bluetooth::PARAM_PARAMETER_MASK, OHOS::bluetooth::TAG_LEN_PARAMETER_MASK},
    {OHOS::bluetooth::PARAM_FOLDER_LISTING_SIZE, OHOS::bluetooth::TAG_LEN_FOLDER_LISTING_SIZE},
    {OHOS::bluetooth::PARAM_LISTING_SIZE, OHOS::bluetooth::TAG_LEN_LISTING_SIZE},
    {OHOS::bluetooth::PARAM_SUBJECT_LENGTH, OHOS::bluetooth::TAG_LEN_SUBJECT_LENGTH},
    {OHOS::bluetooth::PARAM_CHARSET, OHOS::bluetooth::TAG_LEN_CHARSET},
    {OHOS::bluetooth::PARAM_FRACTION_REQUEST, OHOS::bluetooth::TAG_LEN_FRACTION_REQUEST},
    {OHOS::bluetooth::PARAM_FRACTION_DELIVER, OHOS::bluetooth::TAG_LEN_FRACTION_DELIVER},
    {OHOS::bluetooth::PARAM_STATUS_INDICATOR, OHOS::bluetooth::TAG_LEN_STATUS_INDICATOR},
    {OHOS::bluetooth::PARAM_STATUS_VALUE, OHOS::bluetooth::TAG_LEN_STATUS_VALUE},
    {OHOS::bluetooth::PARAM_MSE_TIME, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_TYPE},
    {OHOS::bluetooth::PARAM_DATABASE_IDENTIFIER, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_TYPE},
    {OHOS::bluetooth::PARAM_CONVERSATION_LISTING_VERSION_COUNTER,
        OHOS::bluetooth::TAG_LEN_CONVERSATION_LISTING_VERSION_COUNTER},
    {OHOS::bluetooth::PARAM_PRESENCE_AVAILABILITY, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_TYPE},
    {OHOS::bluetooth::PARAM_PRESENCE_TEXT, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_TYPE},
    {OHOS::bluetooth::PARAM_LAST_ACTIVITY, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_TYPE},
    {OHOS::bluetooth::PARAM_FILTER_LAST_ACTIVITY_BEGIN, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_TYPE},
    {OHOS::bluetooth::PARAM_FILTER_LAST_ACTIVITY_END, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_TYPE},
    {OHOS::bluetooth::PARAM_CHAT_STATE, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_TYPE},
    {OHOS::bluetooth::PARAM_CONVERSATION_ID, OHOS::bluetooth::TAG_LEN_CONVERSATION_ID},
    {OHOS::bluetooth::PARAM_FOLDER_VERSION_COUNTER, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_TYPE},
    {OHOS::bluetooth::PARAM_FILTER_MESSAGE_HANDLE, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_HANDLE},
    {OHOS::bluetooth::PARAM_NOTIFICATION_FILTER_MASK, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_TYPE},
    {OHOS::bluetooth::PARAM_CONV_PARAMETER_MASK, OHOS::bluetooth::TAG_LEN_FILTER_MESSAGE_TYPE},
    {OHOS::bluetooth::PARAM_CONVO_LISTING_SIZE, OHOS::bluetooth::TAG_LEN_CONVO_LISTING_SIZE},
};

namespace OHOS {
namespace {
    // 扰动 TLV 的长度模式：正确 / 0 / 正确值-1 / 正确值+1 / 0xFF / 声明长度超出缓冲区
    enum LengthMode {
        LEN_CORRECT = 0,
        LEN_ZERO,
        LEN_MINUS_ONE,
        LEN_PLUS_ONE,
        LEN_MAX,
        LEN_BEYOND_BUFFER,
        LEN_MODE_COUNT,
    };
    constexpr size_t MAX_PERTURBED_TLVS = 24;
    constexpr size_t RESYNC_TAIL_BYTES = 3;
    constexpr uint8_t RAW_TAG_THRESHOLD = 0xE0;  // 选择子不小于它时直接当 tag 用（多为未知 tag）

    // 前向选择子：按下标读输入字节，越界返回 0——种子文件就是一段可读的选择子串。
    class FuzzSelector {
    public:
        FuzzSelector(const uint8_t *data, size_t size) : data_(data), size_(size) {}
        uint8_t Next()
        {
            return pos_ < size_ ? data_[pos_++] : 0;
        }
        size_t Pick(size_t count)
        {
            return count == 0 ? 0 : static_cast<size_t>(Next()) % count;
        }
    private:
        const uint8_t *data_;
        size_t size_;
        size_t pos_ = 0;
    };

    // 用选择子拼一段 TLV：tag 取自合法表或原始字节，长度按上面的模式扰动。
    std::vector<uint8_t> BuildPerturbedAppParams(const uint8_t *data, size_t size)
    {
        static const std::vector<std::pair<uint8_t, uint8_t>> tagTable = [] {
            std::vector<std::pair<uint8_t, uint8_t>> table;
            for (const auto &item : appParamsFuncs) {
                table.push_back(std::make_pair(item.first, item.second));
            }
            return table;
        }();
        FuzzSelector selector(data, size);
        std::vector<uint8_t> buffer;
        size_t tlvCount = selector.Pick(MAX_PERTURBED_TLVS + 1);
        for (size_t n = 0; n < tlvCount; n++) {
            uint8_t tagSelector = selector.Next();
            uint8_t tag = tagSelector;
            uint8_t correctLength = 0;
            if (tagSelector < RAW_TAG_THRESHOLD) {
                const auto &entry = tagTable[tagSelector % tagTable.size()];
                tag = entry.first;
                correctLength = entry.second;
            }
            int mode = static_cast<int>(selector.Pick(LEN_MODE_COUNT));
            if (mode == LEN_BEYOND_BUFFER) {
                // 声明长度超出缓冲区、头后只补 3 字节：命中「跳过并重同步」分支（map_mse_appparams.cpp:193-195）
                buffer.push_back(tag);
                buffer.push_back(static_cast<uint8_t>(selector.Next() | 0x80));
                for (size_t i = 0; i < RESYNC_TAIL_BYTES; i++) {
                    buffer.push_back(selector.Next());
                }
                break;
            }
            uint8_t length = 0xFF;
            if (mode == LEN_CORRECT) {
                length = correctLength;
            } else if (mode == LEN_ZERO) {
                length = 0;
            } else if (mode == LEN_MINUS_ONE) {
                length = static_cast<uint8_t>(correctLength > 0 ? correctLength - 1 : 0);
            } else if (mode == LEN_PLUS_ONE) {
                length = static_cast<uint8_t>(correctLength < 0xFF ? correctLength + 1 : 0xFF);
            }
            buffer.push_back(tag);
            buffer.push_back(length);
            for (uint16_t k = 0; k < length; k++) {
                buffer.push_back(selector.Next());
            }
        }
        return buffer;
    }
}

    bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
    {
        HILOGI("start");
        FuzzedDataProvider provider(data, size);
        std::shared_ptr<bluetooth::MapMseAppParams> mapMseAppParams = std::make_shared<bluetooth::MapMseAppParams>();
        std::vector<uint8_t> appParams;
        for (const auto &[key, value] : appParamsFuncs) {
            appParams.push_back(key);
            appParams.push_back(value);
            for (size_t i = 0; i < value; i++) {
                appParams.push_back(provider.ConsumeIntegral<int>());
            }
        }
        mapMseAppParams->ParseParams(appParams);
        int64_t highData = provider.ConsumeIntegral<int64_t>();
        int64_t lowData = provider.ConsumeIntegral<int64_t>();
        mapMseAppParams->SetConversationListingVersionCounter(highData, lowData);
        mapMseAppParams->SetDatabaseIdentifier(highData, lowData);
        int32_t masInsanceId = provider.ConsumeIntegral<int32_t>();
        mapMseAppParams->SetMasInsanceId(masInsanceId);
        std::vector<uint8_t> output;
        int outputSize = provider.ConsumeIntegralInRange<int>(1, 40);
        for (int i = 0; i < outputSize; i++) {
            output.push_back(provider.ConsumeIntegral<uint8_t>());
        }
        mapMseAppParams->GetEncodeData(output);

        // 第二遍（证据：docs/技术证据.md §1.3）：上面那张表的长度全对，各解析函数里的
        // 「length error」分支与越界重同步分支从未执行；这里用扰动过的 TLV 再解析并编码一次。
        std::vector<uint8_t> perturbed = BuildPerturbedAppParams(data, size);
        bluetooth::MapMseAppParams perturbedParams(perturbed);
        std::vector<uint8_t> perturbedOutput;
        perturbedParams.GetEncodeData(perturbedOutput);
        HILOGI("OnRemoteRequest success");
        return true;
    }
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (data == nullptr) {
        return 0;
    }
    /* Run your code on data */
    PermissionManager::SetAllGranted();
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}