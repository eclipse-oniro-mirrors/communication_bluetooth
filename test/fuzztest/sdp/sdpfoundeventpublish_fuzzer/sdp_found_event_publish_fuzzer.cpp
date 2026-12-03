/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. All rights reserved.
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

#include <algorithm>
#include <string>
#include <vector>

#undef private
#define private public

#include "fuzzer/FuzzedDataProvider.h"
#include "sdp_found_event_publish_fuzzer.h"
#include "permission_manager.h"
#include "sdp_found_event_publish.h"
#include "sdp_adapter.h"
#include "bluetooth_log.h"
#include "securec.h"
#include "classic_adapter.h"
#include "class_creator.h"

using namespace std;
using namespace OHOS::bluetooth;
namespace OHOS {

    // callback table registered by SdpAdapter (not static in sdp_adapter.cpp)
    namespace bluetooth {
        extern btsdp_callbacks_t g_bluetoothSdpCallbacks;
    }

    namespace {
        bt_status_t g_createRet = BT_STATUS_SUCCESS;
        bt_status_t g_removeRet = BT_STATUS_SUCCESS;
        bt_status_t g_searchRet = BT_STATUS_SUCCESS;
        int g_sdpHandleSeq = 0;

        // signatures follow hardware/bt_sdp.h; the stack types live in the global namespace
        bt_status_t MockSdpInit(btsdp_callbacks_t *callbacks)
        {
            (void)callbacks;
            return BT_STATUS_SUCCESS;
        }

        bt_status_t MockSdpDeinit()
        {
            return BT_STATUS_SUCCESS;
        }

        bt_status_t MockSdpSearch(::RawAddress *bdAddr, const ::bluetooth::Uuid &uuid)
        {
            (void)bdAddr;
            (void)uuid;
            return g_searchRet;
        }

        bt_status_t MockSdpCreateRecord(bluetooth_sdp_record *record, int *handle)
        {
            if (record == nullptr || handle == nullptr) {
                return BT_STATUS_FAIL;
            }
            if (g_createRet != BT_STATUS_SUCCESS) {
                return g_createRet;
            }
            *handle = ++g_sdpHandleSeq;
            return BT_STATUS_SUCCESS;
        }

        bt_status_t MockSdpRemoveRecord(int sdpHandle)
        {
            (void)sdpHandle;
            return g_removeRet;
        }

        btsdp_interface_t g_mockSdpInterface = {
            sizeof(btsdp_interface_t),
            MockSdpInit,
            MockSdpDeinit,
            MockSdpSearch,
            MockSdpCreateRecord,
            MockSdpRemoveRecord,
        };
    }

    static void *ClassicAdapterCreate(void)
    {
        return new ClassicAdapter();
    }

    void OppSdpFoundCb(const OppSdpFoundRecord &record)
    {
        (void)record;
    }

    void MapMnsSdpFoundCb(const MapMnsSdpFoundRecord &record)
    {
        (void)record;
    }

    namespace {
        // Selector of the record view filled for the searched UUID; the order matches the uuids table.
        enum class SdpUuidKind : uint8_t {
            MAP_MAS = 0,
            MAP_MNS,
            PBAP_PSE,
            OPP,
            SAP,
            DIP,
            OTHER,
            COUNT,
        };

        constexpr size_t SDP_NAME_LEN = 20;
        constexpr size_t SDP_NAME_BUF_LEN = 24;
        constexpr size_t SDP_RAW_LEN = 16;
        constexpr size_t SDP_RECORD_COUNT = 3;
        constexpr uint8_t SDP_UUID_COUNT = static_cast<uint8_t>(SdpUuidKind::COUNT);
        constexpr uint8_t SDP_CALLBACK_MNS_BIT = 0x1;
        constexpr uint8_t SDP_CALLBACK_OPP_BIT = 0x2;
        constexpr uint8_t SDP_CALLBACK_SELECTOR_MAX = 0x3;
        constexpr uint8_t SDP_RET_SELECTOR_MAX = 2;
        constexpr uint8_t SDP_RET_CREATE_FAIL = 1;
        constexpr uint8_t SDP_RET_REMOVE_SEARCH_FAIL = 2;
        // Well-known 16-bit service UUIDs and the PBAP L2CAP UUID used by the search callback.
        constexpr uint16_t SDP_UUID_MAP_MAS = 0x1132;
        constexpr uint16_t SDP_UUID_MAP_MNS = 0x1133;
        constexpr uint16_t SDP_UUID_PBAP_PSE = 0x112F;
        constexpr uint16_t SDP_UUID_OPP = 0x1105;
        constexpr uint16_t SDP_UUID_SAP = 0x112D;
        constexpr uint16_t SDP_UUID_DIP = 0x1200;
        constexpr const char *SDP_UUID_L2CAP_PBAP = "00001101-0000-1000-8000-00805F9B34FB";
        constexpr const char *SDP_DEVICE_ADDRESS = "11:22:33:44:55:66";

        // Everything the three create calls and the search callback need.
        struct SdpRecordInput {
            bool nameNull;
            size_t nameLen;
            char *nameBuf;
            uint8_t *rawBuf;
            size_t rawLen;
            int32_t channel;
            int32_t l2capPsm;
            int32_t version;
            int32_t features;
            int32_t repositories;
            int32_t masId;
            int32_t msgTypes;
            SdpUuidKind kind;
            uint8_t callbackSelector;
            int count;
            bt_status_t status;
        };

        // Consumes the selector fields and installs the return values the mocks hand back.
        void ConsumeSdpSelectors(FuzzedDataProvider &provider, SdpRecordInput &input)
        {
            // 0: all succeed, 1: create fails, 2: remove and search fail
            uint8_t retSelector = provider.ConsumeIntegralInRange<uint8_t>(0, SDP_RET_SELECTOR_MAX);
            g_createRet = (retSelector == SDP_RET_CREATE_FAIL) ? BT_STATUS_FAIL : BT_STATUS_SUCCESS;
            g_removeRet = (retSelector == SDP_RET_REMOVE_SEARCH_FAIL) ? BT_STATUS_FAIL : BT_STATUS_SUCCESS;
            g_searchRet = (retSelector == SDP_RET_REMOVE_SEARCH_FAIL) ? BT_STATUS_FAIL : BT_STATUS_SUCCESS;
            input.status = (retSelector == SDP_RET_REMOVE_SEARCH_FAIL) ? BT_STATUS_FAIL : BT_STATUS_SUCCESS;
            input.channel = provider.ConsumeIntegral<int32_t>();
            input.l2capPsm = provider.ConsumeIntegral<int32_t>();
            input.version = provider.ConsumeIntegral<int32_t>();
            input.features = provider.ConsumeIntegral<int32_t>();
            input.repositories = provider.ConsumeIntegral<int32_t>();
            input.masId = provider.ConsumeIntegral<int32_t>();
            input.msgTypes = provider.ConsumeIntegral<int32_t>();
            input.kind = static_cast<SdpUuidKind>(provider.ConsumeIntegralInRange<uint8_t>(0, SDP_UUID_COUNT - 1));
            // bit 0: MNS callback set, bit 1: OPP callback set
            input.callbackSelector = provider.ConsumeIntegralInRange<uint8_t>(0, SDP_CALLBACK_SELECTOR_MAX);
            // must not exceed the number of records provided below
            input.count = provider.ConsumeIntegralInRange<int>(0, SDP_RECORD_COUNT);
        }

        // Creates one record of each PBAP/MAP/OPP type, then removes the last created handle.
        void CreateSdpRecords(SdpAdapter &sdp, const SdpRecordInput &input)
        {
            PbapPseSdpCreateParam pseParam {};
            pseParam.name = input.nameNull ? nullptr : input.nameBuf;
            pseParam.channel = input.channel;
            pseParam.l2capPsm = input.l2capPsm;
            pseParam.version = input.version;
            pseParam.supportedRepositories = input.repositories;
            pseParam.features = input.features;
            (void)sdp.CreatePbapPseSdpRecord(pseParam);

            MapMasSdpCreateParam masParam {};
            masParam.name = input.nameNull ? nullptr : input.nameBuf;
            masParam.masId = input.masId;
            masParam.channel = input.channel;
            masParam.l2capPsm = input.l2capPsm;
            masParam.version = input.version;
            masParam.msgTypes = input.msgTypes;
            masParam.features = input.features;
            (void)sdp.CreateMapMasSdpRecord(masParam);

            OppSdpCreateParam oppParam {};
            oppParam.name = input.nameNull ? nullptr : input.nameBuf;
            oppParam.channel = input.channel;
            oppParam.l2capPsm = input.l2capPsm;
            oppParam.version = input.version;
            (void)sdp.CreateOppSdpRecord(oppParam);

            (void)sdp.RemoveSdpRecord(g_sdpHandleSeq > 0 ? g_sdpHandleSeq : 1);
        }

        // Fills the view that matches the searched UUID; bluetooth_sdp_record is a union, so only one view.
        void FillSdpRecord(bluetooth_sdp_record &record, const SdpRecordInput &input)
        {
            record.hdr.service_name_length = static_cast<uint32_t>(input.nameNull ? 0 : input.nameLen);
            record.hdr.service_name = input.nameNull ? nullptr : input.nameBuf;
            record.hdr.user1_ptr_len = static_cast<int>(input.rawLen);
            record.hdr.user1_ptr = input.rawLen == 0 ? nullptr : input.rawBuf;
            record.hdr.rfcomm_channel_number = input.channel;
            record.hdr.l2cap_psm = input.l2capPsm;
            record.hdr.profile_version = input.version;
            switch (input.kind) {
                case SdpUuidKind::MAP_MAS:
                    record.mas.mas_instance_id = static_cast<uint32_t>(input.masId);
                    record.mas.supported_features = static_cast<uint32_t>(input.features);
                    record.mas.supported_message_types = static_cast<uint32_t>(input.msgTypes);
                    break;
                case SdpUuidKind::MAP_MNS:
                    record.mns.supported_features = static_cast<uint32_t>(input.features);
                    break;
                case SdpUuidKind::PBAP_PSE:
                    record.pse.supported_features = static_cast<uint32_t>(input.features);
                    record.pse.supported_repositories = static_cast<uint32_t>(input.repositories);
                    break;
                case SdpUuidKind::OPP:
                    // At most 15 of the raw bytes fit, the publisher cuts the length to that.
                    record.ops.supported_formats_list_len = static_cast<int>(input.rawLen);
                    if (input.rawLen != 0) {
                        (void)memcpy_s(record.ops.supported_formats_list, SDP_OPP_SUPPORTED_FORMATS_MAX_LENGTH,
                            input.rawBuf, std::min<size_t>(input.rawLen, SDP_OPP_SUPPORTED_FORMATS_MAX_LENGTH));
                    }
                    break;
                case SdpUuidKind::DIP:
                    record.dip.spec_id = static_cast<uint16_t>(input.masId);
                    record.dip.vendor = static_cast<uint16_t>(input.features);
                    record.dip.vendor_id_source = static_cast<uint16_t>(input.repositories);
                    record.dip.product = static_cast<uint16_t>(input.msgTypes);
                    record.dip.version = static_cast<uint16_t>(input.version);
                    record.dip.primary_record = (input.masId & 1) != 0;
                    break;
                default:
                    // SAP and unknown UUIDs only carry the common header.
                    break;
            }
        }

        // Searches the selected UUID and replays the result through the registered search callback.
        void PublishSdpSearchResult(SdpAdapter &sdp, const SdpRecordInput &input)
        {
            const ::bluetooth::Uuid uuids[SDP_UUID_COUNT] = {
                ::bluetooth::Uuid::From16Bit(SDP_UUID_MAP_MAS),
                ::bluetooth::Uuid::From16Bit(SDP_UUID_MAP_MNS),
                ::bluetooth::Uuid::From16Bit(SDP_UUID_PBAP_PSE),
                ::bluetooth::Uuid::From16Bit(SDP_UUID_OPP),
                ::bluetooth::Uuid::From16Bit(SDP_UUID_SAP),
                ::bluetooth::Uuid::From16Bit(SDP_UUID_DIP),
                ::bluetooth::Uuid::FromString(SDP_UUID_L2CAP_PBAP),
            };
            const ::bluetooth::Uuid &selected = uuids[static_cast<size_t>(input.kind)];
            (void)sdp.StartRemoteSdpSearch(SDP_DEVICE_ADDRESS, selected.ToString());
            sdp.SetMapMnsSdpFoundCallback((input.callbackSelector & SDP_CALLBACK_MNS_BIT) ? MapMnsSdpFoundCb : nullptr);
            sdp.SetOppSdpFoundCallback((input.callbackSelector & SDP_CALLBACK_OPP_BIT) ? OppSdpFoundCb : nullptr);

            bluetooth_sdp_record records[SDP_RECORD_COUNT] = {};
            for (size_t i = 0; i < SDP_RECORD_COUNT; i++) {
                FillSdpRecord(records[i], input);
            }
            // FromString leaves the output untouched on failure, so start from a defined value.
            ::RawAddress bdAddr = ::RawAddress::kEmpty;
            (void)::RawAddress::FromString(SDP_DEVICE_ADDRESS, bdAddr);
            if (g_bluetoothSdpCallbacks.sdp_search_cb != nullptr) {
                g_bluetoothSdpCallbacks.sdp_search_cb(input.status, bdAddr, selected, input.count, records);
            }
        }
    }

    // Drive SdpAdapter itself: record creation/removal, remote search and the registered search callback
    void FuzzSdpAdapter(FuzzedDataProvider &provider)
    {
        SdpAdapter &sdp = SdpAdapter::GetInstance();
        // the adapter manager has no stack interface in the fuzz process, so inject the mock directly
        if (sdp.bluetoothSdpInterface_ == nullptr) {
            sdp.bluetoothSdpInterface_ = &g_mockSdpInterface;
        }
        g_sdpHandleSeq = 0;

        bool useName = provider.ConsumeBool();
        std::string name = provider.ConsumeRandomLengthString(SDP_NAME_LEN);
        char nameBuf[SDP_NAME_BUF_LEN] = {0};
        if (useName && !name.empty()) {
            (void)memcpy_s(nameBuf, sizeof(nameBuf), name.data(), name.size());
        }
        SdpRecordInput input {};
        input.nameNull = !useName || name.empty();
        input.nameLen = name.size();
        input.nameBuf = nameBuf;
        std::vector<uint8_t> raw = provider.ConsumeBytes<uint8_t>(SDP_RAW_LEN);
        uint8_t rawBuf[SDP_RAW_LEN] = {0};
        if (!raw.empty()) {
            (void)memcpy_s(rawBuf, sizeof(rawBuf), raw.data(), raw.size());
        }
        input.rawBuf = rawBuf;
        input.rawLen = raw.size();
        ConsumeSdpSelectors(provider, input);
        CreateSdpRecords(sdp, input);
        PublishSdpSearchResult(sdp, input);
    }

    bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
    {
        HILOGI("start");
        FuzzedDataProvider provider(data, size);
        bluetooth::ClassFactory::RegisterClass("ClassicAdapter", ClassicAdapterCreate);
        int32_t status = provider.ConsumeIntegral<int32_t>();
        std::string addr = "11:22:33:44:55:66";
        std::string uuid = "00000000-0000-1000-8000-00805F9B34FB";
        bool moreResults = provider.ConsumeBool();
        bluetooth_sdp_record record = {};
        SdpFoundEventPublishHelper::PublishMapMasSdpFoundEvent(status, addr, uuid, moreResults, &record);
        SdpFoundEventPublishHelper::PublishMapMnsSdpFoundEvent(status, addr, uuid, moreResults, &record);
        SdpFoundEventPublishHelper::PublishPbapPseSdpFoundEvent(status, addr, uuid, moreResults, &record);
        SdpFoundEventPublishHelper::PublishObexObjectPushSdpFoundEvent(status, addr, uuid, moreResults, &record);
        SdpFoundEventPublishHelper::PublishSapSdpFoundEvent(status, addr, uuid, moreResults, &record);
        SdpFoundEventPublishHelper::PublishDipSdpFoundEvent(status, addr, uuid, moreResults, &record);
        SdpFoundEventPublishHelper::PublishSdpFoundEvent(status, addr, uuid, moreResults, &record);
        SdpFoundEventPublishHelper::PublishCommonSdpFoundEvent(status, addr, uuid, moreResults, &record);
        FuzzSdpAdapter(provider);
        HILOGI("OnRemoteRequest success");
        return true;
    }
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (data == nullptr) {
        HILOGI("invalid data");
        return false;
    }
    /* Run your code on data */
    OHOS::Bluetooth::PermissionManager::SetAllGranted();
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}
