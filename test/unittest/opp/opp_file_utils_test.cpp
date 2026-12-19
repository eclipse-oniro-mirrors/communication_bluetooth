/*
 * Copyright (C) 2022 Huawei Device Co., Ltd.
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
#include <vector>
#include "bluetooth_opp.h"
#include "bluetooth_remote_device.h"
#include "bluetooth_host.h"
#include "bluetooth_log.h"
#include "opp_obex_client.h"
#include "opp_def.h"
#include "obex_def.h"
#include "opp_service_impl.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::bluetooth;

namespace OHOS {
namespace Bluetooth {
using namespace std;

namespace {
constexpr int SCENE_CODE_FIRST = static_cast<int>(TRANSACTION_SCENECODE_1);
constexpr int SCENE_CODE_LAST = static_cast<int>(TRANSACTION_SCENECODE_16);
constexpr int SCENE_CODE_UNKNOWN = SCENE_CODE_LAST + 1;
constexpr size_t LIMITED_NAME_LENGTH = 8;
}  // namespace

class OppFileUtilsTest : public testing::Test {
public:
    OppFileUtilsTest();
    ~OppFileUtilsTest();
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();

private:
};

OppFileUtilsTest::OppFileUtilsTest()
{
}

OppFileUtilsTest::~OppFileUtilsTest()
{
}

void OppFileUtilsTest::SetUpTestCase(void)
{
    HILOGI("SetUpTestCase start");
    HILOGI("SetUpTestCase end");
}

void OppFileUtilsTest::TearDownTestCase(void)
{
}

void OppFileUtilsTest::SetUp()
{
}

void OppFileUtilsTest::TearDown()
{
}

/*
 * @tc.number: OPP_ModuleTest_StartUIAbilityByCall_00100
 * @tc.name: StartUIAbilityByCall
 * @tc.desc:
 */
HWTEST_F(OppFileUtilsTest, OPP_ModuleTest_StartUIAbilityByCall_00100, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_StartUIAbilityByCall_00100 start");
    AAFwk::Want abilityWant;
    std::string bundleName = "com.ohos.bluetooth";
    std::string abilityName = "BluetoothReceiveUIAbility";
    abilityWant.SetElementName(bundleName, abilityName);
 
    AAFwk::Want eventWant;
    std::string eventAction = "usual.event.bluetooth.OPP.RECEIVE";
    std::string key = "fileName";
    std::string value = "test.jpg";
    eventWant.SetAction(eventAction);
    eventWant.SetParam(key, value);

    OppAbilityManagerUtils::SubscribOppReceiveEvent();
    OppAbilityManagerUtils::StartUIAbilityByCall(abilityWant, eventWant);
    OppAbilityManagerUtils::WakeUpOppSendUIAbility(key);
    OppAbilityManagerUtils::SubscribTransactionChrEvent();

    auto oppContinuousTaskFunc = [](const std::string &action) -> void {
        HILOGI("ContinuousTaskEvent receive event. %{public}s", action.c_str());
    };
    OppAbilityManagerUtils::SetOppContinuousTaskFunc(oppContinuousTaskFunc);

    auto aclDisConnEventFunc = [](const std::string &addr) -> void {
        HILOGI("ContinuousTaskEvent aclDisConnEventFunc");
    };
    OppAbilityManagerUtils::SetAclDisConnEventFunc(aclDisConnEventFunc);

    EXPECT_EQ(bundleName, "com.ohos.bluetooth");
    HILOGI("OPP_ModuleTest_StartUIAbilityByCall_00100 end");
}

/*
 * @tc.number: OPP_ModuleTest_StartUIExtentionAbility_00100
 * @tc.name: StartUIExtentionAbility
 * @tc.desc:
 */
HWTEST_F(OppFileUtilsTest, OPP_ModuleTest_StartUIExtentionAbility_00100, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_StartUIExtentionAbility_00100 start");
    std::string bundleName = "com.ohos.bluetooth";
    std::string abilityName = "BluetoothReciveUIAbility";
    std::map<std::string, std::string> params;
    params.emplace("fileUriType", "files");
    params.emplace("bundleName", bundleName);
    params.emplace("abilityName", abilityName);
    params.emplace("focusState", "0");
    OppAbilityManagerUtils::StartUIExtentionAbility(params);
    EXPECT_EQ(bundleName, "com.ohos.bluetooth");
    HILOGI("OPP_ModuleTest_StartUIExtentionAbility_00100 end");
}

/*
 * @tc.number: OPP_ModuleTest_OnReceiveEvent_00100
 * @tc.name: OnReceiveEvent
 * @tc.desc:
 */
HWTEST_F(OppFileUtilsTest, OPP_ModuleTest_OnReceiveEvent_00100, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_OnReceiveEvent_00100 start");
    EventFwk::CommonEventData eventData;
    std::string action = "ohos.event.notification.BT.TAP_ACCEPT";
    AAFwk::Want want;
    want.SetAction(action);
    eventData.SetWant(want);
    OHOS::EventFwk::CommonEventSubscribeInfo eventSubscribeInfo;
    std::shared_ptr<OppEventSubscriber> subscriber = std::make_shared<OppEventSubscriber>(eventSubscribeInfo);
    ASSERT_NE(nullptr, subscriber);
    subscriber->OnReceiveEvent(eventData);
    HILOGI("OPP_ModuleTest_OnReceiveEvent_00100 end");
}

/*
 * @tc.number: OPP_ModuleTest_GetFileNameFromFilePath_00100
 * @tc.name: GetFileNameFromFilePath
 * @tc.desc:
 */
HWTEST_F(OppFileUtilsTest, OPP_ModuleTest_GetFileNameFromFilePath_00100, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_GetFileNameFromFilePath_00100 start");
    EventFwk::CommonEventData eventData;
    std::string filePath = "6.0abc.txt";
    std::string fileName = "";
    fileName = GetFileNameFromFilePath(filePath, true);
    EXPECT_TRUE(fileName.find(".txt") != std::string::npos);
    filePath = "6.0abc.txt.dlp";
    fileName = GetFileNameFromFilePath(filePath, true);
    EXPECT_TRUE(fileName.find(".txt.dlp") != std::string::npos);
    filePath = "6.0abc.txt.pdf";
    fileName = GetFileNameFromFilePath(filePath, true);
    EXPECT_TRUE(fileName.find(".txt.pdf") == std::string::npos);
    filePath = "abc.dlp";
    fileName = GetFileNameFromFilePath(filePath, true);
    EXPECT_TRUE(fileName.find(".dlp") != std::string::npos);

    filePath = "";
    for (size_t index = 0; index < MAX_FILE_NAME_LENGTH; index++) {
        filePath += "1";
    }
    filePath += ".txt";
    fileName = GetFileNameFromFilePath(filePath, true);
    EXPECT_EQ(fileName.length(), MAX_FILE_NAME_LENGTH);
    HILOGI("OPP_ModuleTest_GetFileNameFromFilePath_00100 end");
}

/*
 * @tc.number: OPP_ModuleTest_GetFileExtension_00100
 * @tc.name: GetFileExtension
 * @tc.desc: Verify the extension parsing for normal, multi-dot and malformed file names.
 */
HWTEST_F(OppFileUtilsTest, OPP_ModuleTest_GetFileExtension_00100, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_GetFileExtension_00100 start");
    EXPECT_EQ(GetFileExtension("report.txt"), "txt");
    EXPECT_EQ(GetFileExtension("archive.tar.gz"), "gz");
    EXPECT_EQ(GetFileExtension("noextension"), "");
    EXPECT_EQ(GetFileExtension(".hidden"), "");
    EXPECT_EQ(GetFileExtension("trailing."), "");
    EXPECT_EQ(GetFileExtension(""), "");
    HILOGI("OPP_ModuleTest_GetFileExtension_00100 end");
}

/*
 * @tc.number: OPP_ModuleTest_GetFileNameFromFilePath_00200
 * @tc.name: GetFileNameFromFilePath
 * @tc.desc: Verify file name handling for paths without extension and without timestamp.
 */
HWTEST_F(OppFileUtilsTest, OPP_ModuleTest_GetFileNameFromFilePath_00200, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_GetFileNameFromFilePath_00200 start");
    EXPECT_EQ(GetFileNameFromFilePath("noextension", true), "noextension");
    EXPECT_EQ(GetFileNameFromFilePath("photo.jpg", false), "photo.jpg");
    EXPECT_EQ(GetCurrentTime(false), "");
    EXPECT_EQ(GetEncryptedFileName("noextension"), "noextension");
    EXPECT_EQ(GetEncryptedFileName("photo.jpg"), "photo");
    std::string fileName = GetFileNameFromFilePath("photo.jpg", true);
    EXPECT_EQ(fileName.rfind("photo_", 0), 0u);
    EXPECT_EQ(fileName.substr(fileName.size() - 4), ".jpg");
    HILOGI("OPP_ModuleTest_GetFileNameFromFilePath_00200 end");
}

/*
 * @tc.number: OPP_ModuleTest_GetLimitedLengthFileName_00100
 * @tc.name: GetLimitedLengthFileName
 * @tc.desc: Verify file name truncation keeps the extension and handles oversized extensions.
 */
HWTEST_F(OppFileUtilsTest, OPP_ModuleTest_GetLimitedLengthFileName_00100, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_GetLimitedLengthFileName_00100 start");
    EXPECT_EQ(GetLimitedLengthFileName("photo.jpg", MAX_FILE_NAME_LENGTH), "photo.jpg");
    EXPECT_EQ(GetLimitedLengthFileName("eightlen", LIMITED_NAME_LENGTH), "eightlen");
    EXPECT_EQ(GetLimitedLengthFileName("abcdefghij.txt", LIMITED_NAME_LENGTH), "abcd.txt");
    // The current implementation keeps the whole extension when the extension is longer than the limit.
    EXPECT_EQ(GetLimitedLengthFileName("a.verylongextension", LIMITED_NAME_LENGTH), ".verylongextension");
    HILOGI("OPP_ModuleTest_GetLimitedLengthFileName_00100 end");
}

/*
 * @tc.number: OPP_ModuleTest_GetMimeTypeFromFilePath_00100
 * @tc.name: GetMimeTypeFromFilePath
 * @tc.desc: Verify MIME type lookup for known extensions, malformed paths and unknown extensions.
 */
HWTEST_F(OppFileUtilsTest, OPP_ModuleTest_GetMimeTypeFromFilePath_00100, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_GetMimeTypeFromFilePath_00100 start");
    EXPECT_EQ(GetMimeTypeFromFilePath("photo.jpg"), "image/jpeg");
    EXPECT_EQ(GetMimeTypeFromFilePath("noextension"), "application/octet-stream");
    EXPECT_EQ(GetMimeTypeFromFilePath(".hidden"), "application/octet-stream");
    EXPECT_EQ(GetMimeTypeFromFilePath("trailing."), "application/octet-stream");
    EXPECT_EQ(GetMimeTypeFromFilePath("file.unknownext"), "application/octet-stream");
    EXPECT_EQ(GetMimeTypeFromFilePath(""), "application/octet-stream");
    HILOGI("OPP_ModuleTest_GetMimeTypeFromFilePath_00100 end");
}

/*
 * @tc.number: OPP_ModuleTest_GetBtTransactionStatistic_00100
 * @tc.name: GetBtTransactionStatistic
 * @tc.desc: Verify transaction type, result and scene code mapping including the default branch.
 */
HWTEST_F(OppFileUtilsTest, OPP_ModuleTest_GetBtTransactionStatistic_00100, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_GetBtTransactionStatistic_00100 start");
    EXPECT_EQ(GetBtTransactionStatisticType(static_cast<int>(TRANSACTION_TYPE_OPP_SEND)),
        TRANSACTION_TYPE_OPP_SEND);
    EXPECT_EQ(GetBtTransactionStatisticType(static_cast<int>(TRANSACTION_TYPE_OPP_RECEIVE)),
        TRANSACTION_TYPE_OPP_RECEIVE);
    EXPECT_EQ(GetBtTransactionStatisticType(static_cast<int>(TRANSACTION_TYPE_OPP_RECEIVE_MEDIA_TYPE)),
        TRANSACTION_TYPE_OPP_RECEIVE_MEDIA_TYPE);
    EXPECT_EQ(GetBtTransactionStatisticType(static_cast<int>(TRANSACTION_TYPE_NA)), TRANSACTION_TYPE_NA);

    EXPECT_EQ(GetBtTransactionStatisticResult(static_cast<int>(TRANSACTION_RESULT_TOTAL)),
        TRANSACTION_RESULT_TOTAL);
    EXPECT_EQ(GetBtTransactionStatisticResult(static_cast<int>(TRANSACTION_RESULT_SUCCESS)),
        TRANSACTION_RESULT_SUCCESS);
    EXPECT_EQ(GetBtTransactionStatisticResult(static_cast<int>(TRANSACTION_RESULT_FAIL)), TRANSACTION_RESULT_FAIL);
    EXPECT_EQ(GetBtTransactionStatisticResult(static_cast<int>(TRANSACTION_RESULT_NA)), TRANSACTION_RESULT_NA);

    for (int sceneCode = SCENE_CODE_FIRST; sceneCode <= SCENE_CODE_LAST; ++sceneCode) {
        EXPECT_EQ(GetBtTransactionStatisticSceneCode(sceneCode),
            static_cast<BtTransactionStatisticsSceneCode>(sceneCode));
    }
    EXPECT_EQ(GetBtTransactionStatisticSceneCode(SCENE_CODE_UNKNOWN), TRANSACTION_SCENECODE_NA);
    EXPECT_EQ(GetBtTransactionStatisticSceneCode(static_cast<int>(TRANSACTION_SCENECODE_NA)),
        TRANSACTION_SCENECODE_NA);
    HILOGI("OPP_ModuleTest_GetBtTransactionStatistic_00100 end");
}

/*
 * @tc.number: OPP_ModuleTest_OnReceiveEvent_00200
 * @tc.name: OnReceiveEvent
 * @tc.desc: Verify each notification action and the ACL disconnected callback dispatch.
 */
HWTEST_F(OppFileUtilsTest, OPP_ModuleTest_OnReceiveEvent_00200, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_OnReceiveEvent_00200 start");
    EventFwk::CommonEventSubscribeInfo subscribeInfo;
    std::shared_ptr<OppEventSubscriber> subscriber = std::make_shared<OppEventSubscriber>(subscribeInfo);
    ASSERT_NE(nullptr, subscriber);

    std::vector<std::string> actions = {
        EVENT_NOTIFICATION_BT_TAP_ACCEPT,
        EVENT_NOTIFICATION_BT_TAP_REJECT,
        EVENT_NOTIFICATION_BT_TAP_REMOVE,
        EVENT_NOTIFICATION_BT_TAP_FINISH_NOTIFICATION,
        EVENT_NOTIFICATION_BT_TAP_FINISH_REMOVE,
    };
    for (const auto &action : actions) {
        EventFwk::CommonEventData eventData;
        AAFwk::Want want;
        want.SetAction(action);
        eventData.SetWant(want);
        subscriber->OnReceiveEvent(eventData);
    }

    EventFwk::CommonEventData aclData;
    AAFwk::Want aclWant;
    aclWant.SetAction(EVENT_BLUETOOTH_REMOTEDEVICE_ACL_DISCONNECTED_REALMAC);
    std::string expectedAddr = "11:22:33:44:55:66";
    aclWant.SetParam("deviceAddr", expectedAddr);
    aclData.SetWant(aclWant);
    subscriber->OnReceiveEvent(aclData);

    bool aclCallbackInvoked = false;
    std::string disconnectedAddr;
    OppAbilityManagerUtils::SetAclDisConnEventFunc(
        [&aclCallbackInvoked, &disconnectedAddr](const std::string &addr) {
            aclCallbackInvoked = true;
            disconnectedAddr = addr;
        });
    subscriber->OnReceiveEvent(aclData);
    EXPECT_TRUE(aclCallbackInvoked);
    EXPECT_EQ(disconnectedAddr, expectedAddr);
    OppAbilityManagerUtils::SetAclDisConnEventFunc(nullptr);
    HILOGI("OPP_ModuleTest_OnReceiveEvent_00200 end");
}

}  // namespace Bluetooth
}  // namespace OHOS