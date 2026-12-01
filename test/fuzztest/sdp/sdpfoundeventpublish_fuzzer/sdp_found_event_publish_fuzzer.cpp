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
        std::string name = provider.ConsumeRandomLengthString(20);
        char nameBuf[24] = {0};
        if (useName && !name.empty()) {
            (void)memcpy_s(nameBuf, sizeof(nameBuf), name.data(), name.size());
        }
        bool nameNull = !useName || name.empty();
        std::vector<uint8_t> raw = provider.ConsumeBytes<uint8_t>(16);
        uint8_t rawBuf[16] = {0};
        if (!raw.empty()) {
            (void)memcpy_s(rawBuf, sizeof(rawBuf), raw.data(), raw.size());
        }
        // 0: all succeed, 1: create fails, 2: remove and search fail
        uint8_t retSelector = provider.ConsumeIntegralInRange<uint8_t>(0, 2);
        g_createRet = (retSelector == 1) ? BT_STATUS_FAIL : BT_STATUS_SUCCESS;
        g_removeRet = (retSelector == 2) ? BT_STATUS_FAIL : BT_STATUS_SUCCESS;
        g_searchRet = (retSelector == 2) ? BT_STATUS_FAIL : BT_STATUS_SUCCESS;
        int32_t channel = provider.ConsumeIntegral<int32_t>();
        int32_t l2capPsm = provider.ConsumeIntegral<int32_t>();
        int32_t version = provider.ConsumeIntegral<int32_t>();
        int32_t features = provider.ConsumeIntegral<int32_t>();
        int32_t repositories = provider.ConsumeIntegral<int32_t>();
        int32_t masId = provider.ConsumeIntegral<int32_t>();
        int32_t msgTypes = provider.ConsumeIntegral<int32_t>();
        // 0: MAS, 1: MNS, 2: PSE, 3: OPP, 4: SAP, 5: DIP, 6: other
        uint8_t uuidSelector = provider.ConsumeIntegralInRange<uint8_t>(0, 6);
        // bit 0: MNS callback set, bit 1: OPP callback set
        uint8_t callbackSelector = provider.ConsumeIntegralInRange<uint8_t>(0, 3);
        // must not exceed the number of records provided below
        int count = provider.ConsumeIntegralInRange<int>(0, 3);
        bt_status_t status = (retSelector == 2) ? BT_STATUS_FAIL : BT_STATUS_SUCCESS;

        PbapPseSdpCreateParam pseParam {};
        pseParam.name = nameNull ? nullptr : nameBuf;
        pseParam.channel = channel;
        pseParam.l2capPsm = l2capPsm;
        pseParam.version = version;
        pseParam.supportedRepositories = repositories;
        pseParam.features = features;
        (void)sdp.CreatePbapPseSdpRecord(pseParam);

        MapMasSdpCreateParam masParam {};
        masParam.name = nameNull ? nullptr : nameBuf;
        masParam.masId = masId;
        masParam.channel = channel;
        masParam.l2capPsm = l2capPsm;
        masParam.version = version;
        masParam.msgTypes = msgTypes;
        masParam.features = features;
        (void)sdp.CreateMapMasSdpRecord(masParam);

        OppSdpCreateParam oppParam {};
        oppParam.name = nameNull ? nullptr : nameBuf;
        oppParam.channel = channel;
        oppParam.l2capPsm = l2capPsm;
        oppParam.version = version;
        (void)sdp.CreateOppSdpRecord(oppParam);

        (void)sdp.RemoveSdpRecord(g_sdpHandleSeq > 0 ? g_sdpHandleSeq : 1);

        const ::bluetooth::Uuid uuids[7] = {
            ::bluetooth::Uuid::From16Bit(0x1132),
            ::bluetooth::Uuid::From16Bit(0x1133),
            ::bluetooth::Uuid::From16Bit(0x112F),
            ::bluetooth::Uuid::From16Bit(0x1105),
            ::bluetooth::Uuid::From16Bit(0x112D),
            ::bluetooth::Uuid::From16Bit(0x1200),
            ::bluetooth::Uuid::FromString("00001101-0000-1000-8000-00805F9B34FB"),
        };
        (void)sdp.StartRemoteSdpSearch("11:22:33:44:55:66", uuids[uuidSelector].ToString());

        sdp.SetMapMnsSdpFoundCallback((callbackSelector & 0x1) ? MapMnsSdpFoundCb : nullptr);
        sdp.SetOppSdpFoundCallback((callbackSelector & 0x2) ? OppSdpFoundCb : nullptr);

        // bluetooth_sdp_record is a union: hdr is shared by every profile view, but the fields behind hdr
        // overlap, so only the view that matches the searched UUID is filled in
        bluetooth_sdp_record records[3] = {};
        for (int i = 0; i < 3; i++) {
            records[i].hdr.service_name_length = static_cast<uint32_t>(nameNull ? 0 : name.size());
            records[i].hdr.service_name = nameNull ? nullptr : nameBuf;
            records[i].hdr.user1_ptr_len = static_cast<int>(raw.size());
            records[i].hdr.user1_ptr = raw.empty() ? nullptr : rawBuf;
            records[i].hdr.rfcomm_channel_number = channel;
            records[i].hdr.l2cap_psm = l2capPsm;
            records[i].hdr.profile_version = version;
            switch (uuidSelector) {
                case 0:  // MAP MAS
                    records[i].mas.mas_instance_id = static_cast<uint32_t>(masId);
                    records[i].mas.supported_features = static_cast<uint32_t>(features);
                    records[i].mas.supported_message_types = static_cast<uint32_t>(msgTypes);
                    break;
                case 1:  // MAP MNS
                    records[i].mns.supported_features = static_cast<uint32_t>(features);
                    break;
                case 2:  // PBAP PSE
                    records[i].pse.supported_features = static_cast<uint32_t>(features);
                    records[i].pse.supported_repositories = static_cast<uint32_t>(repositories);
                    break;
                case 3:  // OPP: at most 15 of the raw bytes fit, the publisher cuts the length to that
                    records[i].ops.supported_formats_list_len = static_cast<int>(raw.size());
                    if (!raw.empty()) {
                        (void)memcpy_s(records[i].ops.supported_formats_list, SDP_OPP_SUPPORTED_FORMATS_MAX_LENGTH,
                            rawBuf, std::min<size_t>(raw.size(), SDP_OPP_SUPPORTED_FORMATS_MAX_LENGTH));
                    }
                    break;
                case 5:  // DIP
                    records[i].dip.spec_id = static_cast<uint16_t>(masId);
                    records[i].dip.vendor = static_cast<uint16_t>(features);
                    records[i].dip.vendor_id_source = static_cast<uint16_t>(repositories);
                    records[i].dip.product = static_cast<uint16_t>(msgTypes);
                    records[i].dip.version = static_cast<uint16_t>(version);
                    records[i].dip.primary_record = (masId & 1) != 0;
                    break;
                default:  // SAP and unknown UUIDs only carry the common header
                    break;
            }
        }
        // FromString leaves the output untouched on failure, so start from a defined value
        ::RawAddress bdAddr = ::RawAddress::kEmpty;
        (void)::RawAddress::FromString("11:22:33:44:55:66", bdAddr);
        if (g_bluetoothSdpCallbacks.sdp_search_cb != nullptr) {
            g_bluetoothSdpCallbacks.sdp_search_cb(status, bdAddr, uuids[uuidSelector], count, records);
        }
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
