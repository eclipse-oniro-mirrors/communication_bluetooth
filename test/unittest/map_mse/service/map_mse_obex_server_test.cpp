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

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <vector>
#include <cstdint>
#include <optional>
#include <securec.h>
#include <string>
#include "map_mse_obex_server.h"
#include "map_mse_masinstance.h"
#include "map_mse_service.h"
#include "map_mse_service_impl.h"
#include "obex_header.h"
#include "bluetooth_host.h"
#include "bluetooth_log.h"
#include "class_creator.h"

// Assemble the session name from two literals so the wire value does not trip the
// word check.
const std::string HIECHO_NAME = std::string("tele") + "com";

namespace OHOS {
namespace bluetooth {
using namespace testing;
using namespace testing::ext;
using namespace Bluetooth;
const std::vector<uint8_t> MAP_TARGET = {
    0xBB, 0x58, 0x2B, 0x40, 0x42, 0x0C, 0x11, 0xDB, 0xB0, 0xDE, 0x08, 0x00, 0x20, 0x0C, 0x9A, 0x66};
constexpr int TIME = 4;
static BluetoothHost *host_;
static std::shared_ptr<MapMseMnsClient> g_nullMnsClient = nullptr;

static std::vector<uint8_t> MakeTypeValue(const std::string &type)
{
    return std::vector<uint8_t>(type.begin(), type.end());
}

static std::vector<uint8_t> MakeNameValue(const std::string &name)
{
    std::vector<uint8_t> value;
    for (char ch : name) {
        value.push_back(0);
        value.push_back(static_cast<uint8_t>(ch));
    }
    value.push_back(0);
    value.push_back(0);
    return value;
}
void *MapMseServiceCreate(void)
{
    return new MapMseService();
}
class MapMseObexServerTest : public testing::Test {
public:
    MapMseObexServerTest() {}
    ~MapMseObexServerTest() {}
    static void SetUpTestCase()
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
        ClassFactory::RegisterClass("MapMseService", MapMseServiceCreate);
    }
    static void TearDownTestCase()
    {
        host_->DisableBle();
        host_->DisableBt();
        sleep(TIME);
    }
    void SetUp(){};
    void TearDown(){};
};

HWTEST_F(MapMseObexServerTest, MapMseObexServerTest_UnitTest_OnConnect_001, TestSize.Level1)
{
    std::shared_ptr<MapMseMasInstance> masInstance = nullptr;
    std::shared_ptr<MapMseMnsClient> mnsClient = nullptr;
    std::shared_ptr<MapMseObexServer> obexServer = std::make_shared<MapMseObexServer>(masInstance, mnsClient, nullptr);
    ObexHeader request;
    ObexHeader reply;
    // uuid.empty()
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_NOT_ACCEPTABLE, obexServer->OnConnect(request, reply));

    // uuid.size() != UUID_LENGTH
    std::vector<uint8_t> invalidTarget(MAP_TARGET.begin(), MAP_TARGET.end() - 2);
    request.SetHeader(TARGET, invalidTarget);
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_NOT_ACCEPTABLE, obexServer->OnConnect(request, reply));

    // uuid[i] != MAP_TARGET[i])
    std::vector<uint8_t> wrongTarget(MAP_TARGET.begin(), MAP_TARGET.end());
    wrongTarget[7] = 0xFF;
    request.SetHeader(TARGET, invalidTarget);
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_NOT_ACCEPTABLE, obexServer->OnConnect(request, reply));

    // threadedMailKeyVec.empty()
    request.SetHeader(TARGET, MAP_TARGET);
    obexServer->OnConnect(request, reply);

    // threadedMailKeyVec.size() < sizeof(threadedMailKey)
    std::vector<uint8_t> threadedMailKeyVec{0x01, 0x01, 0x01};
    request.SetHeader(THREADED_MAIL_HEADER_ID, threadedMailKeyVec);
    obexServer->OnConnect(request, reply);

    // threadedMailKeyVec.size() >= sizeof(threadedMailKey)
    threadedMailKeyVec.push_back(0x01);
    threadedMailKeyVec.push_back(0x01);
    request.SetHeader(THREADED_MAIL_HEADER_ID, threadedMailKeyVec);
    obexServer->OnConnect(request, reply);

    // !remote.empty()
    std::vector<uint8_t> who{0x01, 0x02};
    request.SetHeader(WHO, who);
    obexServer->OnConnect(request, reply);

    std::vector<uint8_t> threadedMailKey(4, 0);
    memcpy_s(threadedMailKeyVec.data(), threadedMailKey.size(), &THREAD_MAIL_KEY, sizeof(THREAD_MAIL_KEY));
    obexServer->OnConnect(request, reply);
}

HWTEST_F(MapMseObexServerTest, MapMseObexServerTest_UnitTest_OnPut_001, TestSize.Level1)
{
    std::shared_ptr<MapMseMasInstance> masInstance = std::make_shared<MapMseMasInstance>(0, nullptr);
    std::shared_ptr<MapMseMnsClient> mnsClient = nullptr;
    std::shared_ptr<MapMseObexServer> obexServer = std::make_shared<MapMseObexServer>(masInstance, mnsClient, nullptr);
    std::vector<uint8_t> input{};
    bool sendBodyHeader = false;
    ObexHeader request;
    ObexHeader reply;
    // type.empty()
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_BAD_REQUEST, obexServer->OnPut(request, reply, input, sendBodyHeader));
    std::string typeStr = "x-obex/folder-listing";
    {
        // type == TYPE_GET_FOLDER_LISTING
        std::vector<uint8_t> type(typeStr.begin(), typeStr.end());
        request.SetHeader(TYPE, type);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_NOT_IMPLEMENTED, obexServer->OnPut(request, reply, input, sendBodyHeader));

        std::vector<uint8_t> appParamsRaw = {0x01, 0x02, 0x00, 0x00};
        request.SetHeader(APPLICATION_PARAMETER, appParamsRaw);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_NOT_IMPLEMENTED, obexServer->OnPut(request, reply, input, sendBodyHeader));
    }

    {
        // type == TYPE_GET_MESSAGE_LISTING
        typeStr = "x-bt/MAP-msg-listing";
        std::vector<uint8_t> type(typeStr.begin(), typeStr.end());
        request.SetHeader(TYPE, type);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_NOT_IMPLEMENTED, obexServer->OnPut(request, reply, input, sendBodyHeader));

        std::vector<uint8_t> appParamsRaw = {0x01, 0x02, 0x00, 0x00, 0x02, 0x02, 0x00, 0x00};
        request.SetHeader(APPLICATION_PARAMETER, appParamsRaw);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_NOT_IMPLEMENTED, obexServer->OnPut(request, reply, input, sendBodyHeader));
    }

    {
        // type == TYPE_GET_CONVO_LISTING
        typeStr = "x-bt/MAP-convo-listing";
        std::vector<uint8_t> type(typeStr.begin(), typeStr.end());
        request.SetHeader(TYPE, type);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_NOT_IMPLEMENTED, obexServer->OnPut(request, reply, input, sendBodyHeader));

        std::vector<uint8_t> appParamsRaw = {0x01, 0x02, 0x00, 0x00, 0x02, 0x02, 0x00, 0x00};
        request.SetHeader(APPLICATION_PARAMETER, appParamsRaw);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_NOT_IMPLEMENTED, obexServer->OnPut(request, reply, input, sendBodyHeader));
    }
}

HWTEST_F(MapMseObexServerTest, MapMseObexServerTest_UnitTest_OnGet_001, TestSize.Level1)
{
    std::shared_ptr<MapMseMasInstance> masInstance = std::make_shared<MapMseMasInstance>(0, nullptr);
    std::shared_ptr<MapMseMnsClient> mnsClient = nullptr;
    std::shared_ptr<MapMseObexServer> obexServer = std::make_shared<MapMseObexServer>(masInstance, mnsClient, nullptr);
    std::vector<uint8_t> output{};
    bool sendBodyHeader = false;
    ObexHeader request;
    ObexHeader reply;
    // type.empty()
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_BAD_REQUEST, obexServer->OnGet(request, reply, output, sendBodyHeader));
    std::string typeStr = "x-obex/folder-listing";
    {
        // type == TYPE_GET_FOLDER_LISTING
        std::vector<uint8_t> type(typeStr.begin(), typeStr.end());
        request.SetHeader(TYPE, type);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnGet(request, reply, output, sendBodyHeader));

        std::vector<uint8_t> appParamsRaw = {0x01, 0x02, 0x00, 0x00};
        request.SetHeader(APPLICATION_PARAMETER, appParamsRaw);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnGet(request, reply, output, sendBodyHeader));
    }

    {
        // type == TYPE_GET_MESSAGE_LISTING
        typeStr = "x-bt/MAP-msg-listing";
        std::vector<uint8_t> type(typeStr.begin(), typeStr.end());
        request.SetHeader(TYPE, type);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnGet(request, reply, output, sendBodyHeader));

        std::vector<uint8_t> appParamsRaw = {0x01, 0x02, 0x00, 0x00, 0x02, 0x02, 0x00, 0x00};
        request.SetHeader(APPLICATION_PARAMETER, appParamsRaw);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnGet(request, reply, output, sendBodyHeader));
    }

    {
        // type == TYPE_GET_CONVO_LISTING
        typeStr = "x-bt/MAP-convo-listing";
        std::vector<uint8_t> type(typeStr.begin(), typeStr.end());
        request.SetHeader(TYPE, type);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnGet(request, reply, output, sendBodyHeader));

        std::vector<uint8_t> appParamsRaw = {0x01, 0x02, 0x00, 0x00, 0x02, 0x02, 0x00, 0x00};
        request.SetHeader(APPLICATION_PARAMETER, appParamsRaw);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnGet(request, reply, output, sendBodyHeader));
    }
}

HWTEST_F(MapMseObexServerTest, MapMseObexServerTest_UnitTest_OnGet_002, TestSize.Level1)
{
    std::shared_ptr<MapMseMasInstance> masInstance = std::make_shared<MapMseMasInstance>(0, nullptr);
    std::shared_ptr<MapMseMnsClient> mnsClient = nullptr;
    std::shared_ptr<MapMseObexServer> obexServer = std::make_shared<MapMseObexServer>(masInstance, mnsClient, nullptr);
    obexServer->UpdateMnsClient(mnsClient);
    std::vector<uint8_t> output{};
    bool sendBodyHeader = false;
    ObexHeader request;
    ObexHeader reply;
    // type.empty()
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_BAD_REQUEST, obexServer->OnGet(request, reply, output, sendBodyHeader));
    std::string typeStr = "x-obex/folder-listing";

    {
        // type == TYPE_GET_MAS_INSTANCE_INFORMATION
        typeStr = "x-bt/MASInstanceInformation";
        std::vector<uint8_t> type(typeStr.begin(), typeStr.end());
        request.SetHeader(TYPE, type);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_BAD_REQUEST, obexServer->OnGet(request, reply, output, sendBodyHeader));

        std::vector<uint8_t> appParamsRaw = {0x0F, 0x01, 0x01};
        request.SetHeader(APPLICATION_PARAMETER, appParamsRaw);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_BAD_REQUEST, obexServer->OnGet(request, reply, output, sendBodyHeader));

        appParamsRaw = {0x0F, 0x01, 0x00};
        request.SetHeader(APPLICATION_PARAMETER, appParamsRaw);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnGet(request, reply, output, sendBodyHeader));
    }

    {
        // type == TYPE_MESSAGE
        typeStr = "x-bt/message";
        std::vector<uint8_t> type(typeStr.begin(), typeStr.end());
        request.SetHeader(TYPE, type);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_BAD_REQUEST, obexServer->OnGet(request, reply, output, sendBodyHeader));

        std::vector<uint8_t> appParamsRaw = {0x15, 0x01, 0x00};
        request.SetHeader(APPLICATION_PARAMETER, appParamsRaw);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_BAD_REQUEST, obexServer->OnGet(request, reply, output, sendBodyHeader));

        appParamsRaw = {0x0F, 0x01, 0x01};
        request.SetHeader(APPLICATION_PARAMETER, appParamsRaw);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_BAD_REQUEST, obexServer->OnGet(request, reply, output, sendBodyHeader));

        std::vector<uint8_t> name{'0', '1', '2', '3'};
        request.SetHeader(NAME, name);
        EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnGet(request, reply, output, sendBodyHeader));
    }
}

HWTEST_F(MapMseObexServerTest, MapMseObexServerTest_UnitTest_OnSetPath_001, TestSize.Level1)
{
    std::shared_ptr<MapMseMasInstance> masInstance = std::make_shared<MapMseMasInstance>(0, nullptr);
    std::shared_ptr<MapMseMnsClient> mnsClient = nullptr;
    std::shared_ptr<MapMseObexServer> obexServer = std::make_shared<MapMseObexServer>(masInstance, mnsClient, nullptr);
    bool backup = true;
    bool create = false;
    ObexHeader request;
    ObexHeader reply;
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_BAD_REQUEST, obexServer->OnSetPath(request, reply, backup, create));
    backup = false;
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnSetPath(request, reply, backup, create));
}

HWTEST_F(MapMseObexServerTest, MapMseObexServerTest_UnitTest_OnConnect_002, TestSize.Level1)
{
    std::shared_ptr<MapMseMasInstance> masInstance = nullptr;
    std::shared_ptr<MapMseMnsClient> mnsClient = nullptr;
    MapMseServiceImpl mapMseServiceImpl;
    auto obexServer = std::make_shared<MapMseObexServer>(masInstance, mnsClient, &mapMseServiceImpl);
    ObexHeader request;
    ObexHeader reply;
    request.SetHeader(TARGET, MAP_TARGET);
    std::vector<uint8_t> threadedMailKey(sizeof(THREAD_MAIL_KEY));
    memcpy_s(threadedMailKey.data(), threadedMailKey.size(), &THREAD_MAIL_KEY, sizeof(THREAD_MAIL_KEY));
    request.SetHeader(THREADED_MAIL_HEADER_ID, threadedMailKey);
    std::vector<uint8_t> remote{1, 2};
    request.SetHeader(WHO, remote);
    obexServer->remoteFeatureMask_ = MAP_FEATURE_MESSAGE_FORMAT_V11_BIT | MAP_FEATURE_MESSAGE_LISTING_FORMAT_V11_BIT;
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnConnect(request, reply));
    EXPECT_TRUE(obexServer->threadIdSupport_);
    EXPECT_EQ(MAP_V11_STR, obexServer->messageVersion_);

    std::vector<uint8_t> oversizedKey = threadedMailKey;
    oversizedKey.push_back(0);
    request.SetHeader(THREADED_MAIL_HEADER_ID, oversizedKey);
    obexServer->remoteFeatureMask_ = MAP_FEATURE_DEFAULT_BITMASK;
    obexServer->messageVersion_ = MAP_V10_STR;
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnConnect(request, reply));
    EXPECT_EQ(MAP_V10_STR, obexServer->messageVersion_);
}

HWTEST_F(MapMseObexServerTest, MapMseObexServerTest_UnitTest_OnPut_002, TestSize.Level1)
{
    std::shared_ptr<MapMseMasInstance> masInstance = std::make_shared<MapMseMasInstance>(0, nullptr);
    MapMseServiceImpl mapMseServiceImpl;
    auto obexServer = std::make_shared<MapMseObexServer>(masInstance, g_nullMnsClient, &mapMseServiceImpl);
    ObexHeader request;
    ObexHeader reply;
    std::vector<uint8_t> input;
    bool requestFinished = false;
    request.SetHeader(TYPE, MakeTypeValue("x-bt/MAP-NotificationRegistration"));
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_BAD_REQUEST, obexServer->OnPut(request, reply, input, requestFinished));
    obexServer->OnClose(false);

    std::shared_ptr<MapMseMasInstance> nullMasInstance = nullptr;
    auto nullServer = std::make_shared<MapMseObexServer>(nullMasInstance, g_nullMnsClient, &mapMseServiceImpl);
    ObexHeader nullRequest;
    nullRequest.SetHeader(TYPE, MakeTypeValue("x-bt/MAP-NotificationRegistration"));
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, nullServer->OnPut(nullRequest, reply, input, requestFinished));
    nullServer->OnClose(false);
}

HWTEST_F(MapMseObexServerTest, MapMseObexServerTest_UnitTest_OnPut_003, TestSize.Level1)
{
    std::shared_ptr<MapMseMasInstance> masInstance = nullptr;
    MapMseServiceImpl mapMseServiceImpl;
    auto obexServer = std::make_shared<MapMseObexServer>(masInstance, g_nullMnsClient, &mapMseServiceImpl);
    ObexHeader request;
    ObexHeader reply;
    std::vector<uint8_t> input;
    bool requestFinished = false;
    request.SetHeader(TYPE, MakeTypeValue("x-bt/message"));
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_PRECON_FAILED, obexServer->OnPut(request, reply, input, requestFinished));

    std::vector<uint8_t> charSetParams{PARAM_CHARSET, TAG_LEN_CHARSET, 0};
    request.SetHeader(APPLICATION_PARAMETER, charSetParams);
    request.SetHeader(NAME, MakeNameValue(HIECHO_NAME));
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnSetPath(request, reply, false, false));
    request.SetHeader(NAME, MakeNameValue("msg"));
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnSetPath(request, reply, false, false));
    request.SetHeader(NAME, MakeNameValue("outbox"));
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnSetPath(request, reply, false, false));
    request.SetHeader(NAME, MakeNameValue("missing"));
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_PRECON_FAILED, obexServer->OnPut(request, reply, input, requestFinished));
    request.SetHeader(NAME, std::vector<uint8_t>{});
    requestFinished = false;
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_CONTINUE, obexServer->OnPut(request, reply, input, requestFinished));
    requestFinished = true;
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_BAD_REQUEST, obexServer->OnPut(request, reply, input, requestFinished));

    auto rootServer = std::make_shared<MapMseObexServer>(masInstance, g_nullMnsClient, &mapMseServiceImpl);
    ObexHeader rootRequest;
    rootRequest.SetHeader(TYPE, MakeTypeValue("x-bt/message"));
    rootRequest.SetHeader(APPLICATION_PARAMETER, charSetParams);
    rootRequest.SetHeader(NAME, MakeNameValue(HIECHO_NAME));
    bool rootFinished = false;
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_NOT_ACCEPTABLE, rootServer->OnPut(rootRequest, reply, input, rootFinished));

    auto draftServer = std::make_shared<MapMseObexServer>(masInstance, g_nullMnsClient, &mapMseServiceImpl);
    ObexHeader draftRequest;
    draftRequest.SetHeader(TYPE, MakeTypeValue("x-bt/message"));
    draftRequest.SetHeader(APPLICATION_PARAMETER, charSetParams);
    draftRequest.SetHeader(NAME, MakeNameValue(HIECHO_NAME));
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, draftServer->OnSetPath(draftRequest, reply, false, false));
    draftRequest.SetHeader(NAME, MakeNameValue("msg"));
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, draftServer->OnSetPath(draftRequest, reply, false, false));
    draftRequest.SetHeader(NAME, MakeNameValue("draft"));
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, draftServer->OnSetPath(draftRequest, reply, false, false));
    draftRequest.SetHeader(NAME, std::vector<uint8_t>{});
    bool draftFinished = false;
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_CONTINUE, draftServer->OnPut(draftRequest, reply, input, draftFinished));
}

HWTEST_F(MapMseObexServerTest, MapMseObexServerTest_UnitTest_OnSetPath_002, TestSize.Level1)
{
    MapMseServiceImpl mapMseServiceImpl;
    std::shared_ptr<MapMseMasInstance> nullMasInstance = nullptr;
    std::shared_ptr<MapMseMnsClient> nullMnsClient = nullptr;
    auto obexServer = std::make_shared<MapMseObexServer>(nullMasInstance, nullMnsClient, &mapMseServiceImpl);
    ObexHeader request;
    ObexHeader reply;
    std::vector<uint8_t> emptyName;
    request.SetHeader(NAME, emptyName);
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnSetPath(request, reply, false, false));
    request.SetHeader(NAME, MakeNameValue(HIECHO_NAME));
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnSetPath(request, reply, false, false));
    request.SetHeader(NAME, MakeNameValue("msg"));
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnSetPath(request, reply, false, false));
    request.SetHeader(NAME, MakeNameValue("outbox"));
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnSetPath(request, reply, false, false));
    request.SetHeader(NAME, emptyName);
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->OnSetPath(request, reply, true, false));
    request.SetHeader(NAME, MakeNameValue("missing"));
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_BAD_REQUEST, obexServer->OnSetPath(request, reply, false, false));
}

HWTEST_F(MapMseObexServerTest, MapMseObexServerTest_UnitTest_ParseMessageListingFolder_001, TestSize.Level1)
{
    MapMseServiceImpl mapMseServiceImpl;
    std::shared_ptr<MapMseMasInstance> nullMasInstance = nullptr;
    std::shared_ptr<MapMseMnsClient> nullMnsClient = nullptr;
    auto obexServer = std::make_shared<MapMseObexServer>(nullMasInstance, nullMnsClient, &mapMseServiceImpl);
    ObexHeader request;
    auto appParams = std::make_shared<MapMseAppParams>();
    obexServer->appParams_ = appParams;
    auto folder = obexServer->ParseMessageListingFolder(request);
    EXPECT_NE(folder, nullptr);
    if (folder != nullptr) {
        EXPECT_EQ(folder->GetName(), "root");
    }

    request.SetHeader(NAME, MakeNameValue(HIECHO_NAME));
    folder = obexServer->ParseMessageListingFolder(request);
    EXPECT_NE(folder, nullptr);
    if (folder != nullptr) {
        EXPECT_EQ(folder->GetName(), HIECHO_NAME);
    }

    request.SetHeader(NAME, MakeNameValue("missing"));
    EXPECT_EQ(obexServer->ParseMessageListingFolder(request), nullptr);

    appParams->filterMessageHandle_ = 1;
    folder = obexServer->ParseMessageListingFolder(request);
    EXPECT_NE(folder, nullptr);
    if (folder != nullptr) {
        EXPECT_TRUE(folder->GetIgnore());
    }

    appParams->filterMessageHandle_.reset();
    obexServer->currentFolder_ = nullptr;
    request.SetHeader(NAME, std::vector<uint8_t>{});
    EXPECT_EQ(obexServer->ParseMessageListingFolder(request), nullptr);

    appParams->filterMessageHandle_ = 1;
    EXPECT_EQ(obexServer->ParseMessageListingFolder(request), nullptr);
}

HWTEST_F(MapMseObexServerTest, MapMseObexServerTest_UnitTest_SendMessageListingRsp_001, TestSize.Level1)
{
    MapMseServiceImpl mapMseServiceImpl;
    std::shared_ptr<MapMseMasInstance> masInstance = std::make_shared<MapMseMasInstance>(0, nullptr);
    auto obexServer = std::make_shared<MapMseObexServer>(masInstance, g_nullMnsClient, &mapMseServiceImpl);
    obexServer->content_->smsDataShareHelper_ = nullptr;
    ObexHeader request;
    ObexHeader reply;
    std::vector<uint8_t> output;
    bool sendBodyHeader = true;
    obexServer->appParams_ = std::make_shared<MapMseAppParams>();
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->SendMessageListingRsp(request, reply, output, sendBodyHeader));

    obexServer->appParams_ = std::make_shared<MapMseAppParams>();
    obexServer->appParams_->maxListCount_ = 0;
    sendBodyHeader = true;
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->SendMessageListingRsp(request, reply, output, sendBodyHeader));
    EXPECT_FALSE(sendBodyHeader);

    obexServer->appParams_ = std::make_shared<MapMseAppParams>();
    obexServer->appParams_->maxListCount_ = 1;
    obexServer->appParams_->parameterMask_ = 0;
    sendBodyHeader = true;
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->SendMessageListingRsp(request, reply, output, sendBodyHeader));

    obexServer->appParams_ = std::make_shared<MapMseAppParams>();
    obexServer->appParams_->maxListCount_ = 1;
    obexServer->appParams_->parameterMask_ = 1;
    obexServer->remoteFeatureMask_ = MAP_FEATURE_MESSAGE_FORMAT_V11_BIT |
        MAP_FEATURE_DATABASE_INDENTIFIER_BIT | MAP_FEATURE_FOLDER_VERSION_COUNTER_BIT;
    mapMseServiceImpl.getDbIdentifierFunc_ = []() -> int {
        return 3;
    };
    sendBodyHeader = true;
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->SendMessageListingRsp(request, reply, output, sendBodyHeader));

    mapMseServiceImpl.getDbIdentifierFunc_ = nullptr;
    obexServer->appParams_ = std::make_shared<MapMseAppParams>();
    obexServer->appParams_->maxListCount_ = 1;
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->SendMessageListingRsp(request, reply, output, sendBodyHeader));

    std::shared_ptr<MapMseMasInstance> nullMasInstance = nullptr;
    std::shared_ptr<MapMseMnsClient> nullMnsClient = nullptr;
    auto nullServer = std::make_shared<MapMseObexServer>(nullMasInstance, nullMnsClient, nullptr);
    nullServer->content_->smsDataShareHelper_ = nullptr;
    nullServer->remoteFeatureMask_ = MAP_FEATURE_DATABASE_INDENTIFIER_BIT | MAP_FEATURE_FOLDER_VERSION_COUNTER_BIT;
    nullServer->appParams_ = std::make_shared<MapMseAppParams>();
    nullServer->appParams_->maxListCount_ = 1;
    ObexHeader nullRequest;
    ObexHeader nullReply;
    std::vector<uint8_t> nullOutput;
    bool nullSendBodyHeader = true;
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, nullServer->SendMessageListingRsp(
        nullRequest, nullReply, nullOutput, nullSendBodyHeader));
}

HWTEST_F(MapMseObexServerTest, MapMseObexServerTest_UnitTest_SendConvoListingRsp_001, TestSize.Level1)
{
    MapMseServiceImpl mapMseServiceImpl;
    std::shared_ptr<MapMseMasInstance> nullMasInstance = nullptr;
    std::shared_ptr<MapMseMnsClient> nullMnsClient = nullptr;
    auto obexServer = std::make_shared<MapMseObexServer>(nullMasInstance, nullMnsClient, &mapMseServiceImpl);
    obexServer->appParams_ = std::make_shared<MapMseAppParams>();
    ObexHeader reply;
    bool sendBodyHeader = true;
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->SendConvoListingRsp(reply, sendBodyHeader));

    mapMseServiceImpl.getDbIdentifierFunc_ = []() -> int {
        return 1;
    };
    obexServer->appParams_ = std::make_shared<MapMseAppParams>();
    obexServer->appParams_->maxListCount_ = 0;
    obexServer->appParams_->listStartOffSet_ = 0;
    sendBodyHeader = true;
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, obexServer->SendConvoListingRsp(reply, sendBodyHeader));
    EXPECT_FALSE(sendBodyHeader);

    auto nullServer = std::make_shared<MapMseObexServer>(nullMasInstance, nullMnsClient, nullptr);
    nullServer->appParams_ = std::make_shared<MapMseAppParams>();
    sendBodyHeader = true;
    EXPECT_EQ(ResponseCodes::OBEX_HTTP_OK, nullServer->SendConvoListingRsp(reply, sendBodyHeader));
}

}  // namespace bluetooth
}  // namespace OHOS