/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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
#include <sys/stat.h>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include "adapter_device_config.h"
#include "base_def.h"
#include "bluetooth_log.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace bluetooth {
namespace {
const std::string CONFIG_FILE_PATH = BT_CONFIG_PATH + "bt_device_config.xml";
constexpr mode_t CONFIG_DIR_MODE = 0755;
const char *DEV_PBAP_NOT_ALLOWED = "A0:00:00:00:00:01";
const char *DEV_MAP_NOT_ALLOWED = "A0:00:00:00:00:02";
const char *DEV_MAP_ALLOWED = "A0:00:00:00:00:03";
const char *DEV_PBAP_ALLOWED = "A0:00:00:00:00:04";
const char *DEV_MISSING = "A0:00:00:00:00:99";
const char *CONFIG_CONTENT = R"XML(<?xml version="1.0"?>
<config>
    <T1 section="Host">
        <T1 property="ClassOfDevice">0x0C025A</T1>
        <T1 property="IOCapability">0x04</T1>
    </T1>
    <T2 section="Classic Paired Device List">
        <T1 section="A0:00:00:00:00:01"><T1 property="PbapPseShareType">0x1</T1>
            <T1 property="PbapPsePermission">0x2</T1></T1>
        <T1 section="A0:00:00:00:00:02"><T1 property="MapPermission">0x2</T1></T1>
        <T1 section="A0:00:00:00:00:03"><T1 property="MapPermission">0x1</T1></T1>
        <T1 section="A0:00:00:00:00:04"><T1 property="PbapPsePermission">0x1</T1></T1>
    </T2>
</config>
)XML";

void WriteConfigFile(const char *content)
{
    std::ofstream out(CONFIG_FILE_PATH, std::ios::out | std::ios::trunc);
    out << content;
}

class AdapterDeviceConfigCovTest : public testing::Test {
public:
    static void SetUpTestCase()
    {
        (void)mkdir(BT_CONFIG_PATH.c_str(), CONFIG_DIR_MODE);
        std::ifstream in(CONFIG_FILE_PATH, std::ios::in | std::ios::binary);
        if (in.good()) {
            backup_.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
            hasBackup_ = true;
        }
        WriteConfigFile(CONFIG_CONTENT);
    }
    static void TearDownTestCase()
    {
        if (hasBackup_) {
            WriteConfigFile(backup_.c_str());
        } else {
            std::remove(CONFIG_FILE_PATH.c_str());
        }
    }
    void SetUp() override
    {
        WriteConfigFile(CONFIG_CONTENT);
        ASSERT_TRUE(AdapterDeviceConfig::GetInstance()->Load());
    }
private:
    static bool hasBackup_;
    static std::string backup_;
};
bool AdapterDeviceConfigCovTest::hasBackup_ = false;
std::string AdapterDeviceConfigCovTest::backup_ = "";
}  // namespace

/**
 * @tc.name: AdapterDeviceConfig_LoadFallback_001
 * @tc.desc: A missing working copy is restored from the system default before parsing.
 * @tc.type: FUNC
 */
HWTEST_F(AdapterDeviceConfigCovTest, AdapterDeviceConfig_LoadFallback_001, TestSize.Level1)
{
    IAdapterDeviceConfig *config = AdapterDeviceConfig::GetInstance();
    std::remove(CONFIG_FILE_PATH.c_str());
    EXPECT_TRUE(config->Load());
    EXPECT_TRUE(config->Reload());
    int cod = 0;
    EXPECT_TRUE(config->GetValue(SECTION_HOST, PROPERTY_CLASS_OF_DEVICE, cod));
    EXPECT_EQ(cod, 0x0C025A);
}

/**
 * @tc.name: AdapterDeviceConfig_PermissionMatrix_002
 * @tc.desc: Paired devices report whether PBAP or MAP permission is granted.
 * @tc.type: FUNC
 */
HWTEST_F(AdapterDeviceConfigCovTest, AdapterDeviceConfig_PermissionMatrix_002, TestSize.Level1)
{
    IAdapterDeviceConfig *config = AdapterDeviceConfig::GetInstance();
    EXPECT_TRUE(HasPbapOrMapPermission());
    EXPECT_TRUE(config->RemoveSection(SECTION_BREDR_PAIRED_LIST, DEV_MAP_ALLOWED, false));
    EXPECT_TRUE(HasPbapOrMapPermission());
    EXPECT_TRUE(config->RemoveSection(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_ALLOWED, false));
    EXPECT_FALSE(HasPbapOrMapPermission());
    EXPECT_TRUE(config->RemoveSection(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_NOT_ALLOWED, false));
    EXPECT_TRUE(config->RemoveSection(SECTION_BREDR_PAIRED_LIST, DEV_MAP_NOT_ALLOWED, false));
    EXPECT_FALSE(HasPbapOrMapPermission());
}

/**
 * @tc.name: AdapterDeviceConfig_PairedAccessors_003
 * @tc.desc: Paired device properties are stored, clamped and read back through the helper APIs.
 * @tc.type: FUNC
 */
HWTEST_F(AdapterDeviceConfigCovTest, AdapterDeviceConfig_PairedAccessors_003, TestSize.Level1)
{
    IAdapterDeviceConfig *config = AdapterDeviceConfig::GetInstance();
    int32_t value = 0;
    EXPECT_TRUE(GetPbapShareType(DEV_PBAP_NOT_ALLOWED, value));
    EXPECT_EQ(value, 1);
    EXPECT_TRUE(config->SetValue(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_NOT_ALLOWED,
        PROPERTY_PBAP_PSE_SHARETYPE, 9, false));
    EXPECT_TRUE(GetPbapShareType(DEV_PBAP_NOT_ALLOWED, value));
    EXPECT_EQ(value, static_cast<int32_t>(BTShareType::SHARE_NAME_AND_PHONE_NUMBER));
    EXPECT_FALSE(GetPbapShareType(DEV_MISSING, value));
    EXPECT_TRUE(GetPbapPermission(DEV_PBAP_NOT_ALLOWED, value));
    EXPECT_EQ(value, 2);
    EXPECT_TRUE(GetMessagePermission(DEV_MAP_NOT_ALLOWED, value));
    EXPECT_EQ(value, 2);
    EXPECT_TRUE(config->SetValue(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_NOT_ALLOWED,
        PROPERTY_PBAP_PSE_REJECTCOUNT, 3, false));
    EXPECT_TRUE(GetPbapRejectCount(DEV_PBAP_NOT_ALLOWED, value));
    EXPECT_EQ(value, 3);
    EXPECT_TRUE(config->SetValue(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_NOT_ALLOWED, AUTO_PLAY_VALUE, 7, false));
    EXPECT_TRUE(GetAutoPlayValue(DEV_PBAP_NOT_ALLOWED, value));
    EXPECT_EQ(value, 7);
    EXPECT_TRUE(config->SetValue(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_NOT_ALLOWED, RESTRICTED_DURATION, 1234, false));
    EXPECT_TRUE(GetRestrictedDuration(DEV_PBAP_NOT_ALLOWED, value));
    EXPECT_EQ(value, 1234);
    EXPECT_TRUE(config->SetValue(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_NOT_ALLOWED,
        LEARNED_AUTO_PLAY_DURATION, 5678, false));
    EXPECT_EQ(GetLearnedAutoPlayDuration(DEV_PBAP_NOT_ALLOWED), 5678);
    EXPECT_EQ(GetLearnedAutoPlayDuration(DEV_MISSING), DEFAULT_DURATION);
    bool vgsSupport = false;
    EXPECT_TRUE(config->SetValue(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_NOT_ALLOWED,
        PROPERTY_HFP_AG_VGS_SUPPORT, true, false));
    EXPECT_TRUE(GetHfpAgVgsSupport(DEV_PBAP_NOT_ALLOWED, vgsSupport));
    EXPECT_TRUE(vgsSupport);
    EXPECT_FALSE(GetHfpAgVgsSupport(DEV_MISSING, vgsSupport));
}

/**
 * @tc.name: AdapterDeviceConfig_SetValueOverloads_004
 * @tc.desc: Every SetValue overload persists or skips saving according to the auto save flag.
 * @tc.type: FUNC
 */
HWTEST_F(AdapterDeviceConfigCovTest, AdapterDeviceConfig_SetValueOverloads_004, TestSize.Level1)
{
    IAdapterDeviceConfig *config = AdapterDeviceConfig::GetInstance();
    int intValue = 0;
    EXPECT_TRUE(config->SetValue("RootProps", "RootInt", 5, false));
    EXPECT_TRUE(config->SetValue("RootProps", "RootInt", 6, true));
    EXPECT_TRUE(config->GetValue("RootProps", "RootInt", intValue));
    EXPECT_EQ(intValue, 6);
    std::string strValue;
    using SetStr2 = bool (IAdapterDeviceConfig::*)(const std::string &, const std::string &,
        const std::string &, bool);
    SetStr2 setStr = &IAdapterDeviceConfig::SetValue;
    EXPECT_TRUE((config->*setStr)("RootProps", "RootStr", std::string("abc"), false));
    EXPECT_TRUE((config->*setStr)("RootProps", "RootStr", std::string("def"), true));
    EXPECT_TRUE(config->GetValue("RootProps", "RootStr", strValue));
    EXPECT_EQ(strValue, "def");
    int32_t subIntValue = 0;
    EXPECT_TRUE(config->SetValue(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_NOT_ALLOWED,
        PROPERTY_PBAP_PSE_REJECTCOUNT, 4, false));
    EXPECT_TRUE(config->SetValue(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_NOT_ALLOWED,
        PROPERTY_PBAP_PSE_SHARETYPE, 2, true));
    EXPECT_TRUE(config->GetValue(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_NOT_ALLOWED,
        PROPERTY_PBAP_PSE_SHARETYPE, subIntValue));
    EXPECT_EQ(subIntValue, 2);
    EXPECT_TRUE(config->SetValue(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_NOT_ALLOWED,
        PROPERTY_RANDOM_ADDR, std::string("12:34:56:78:9A:BC"), false));
    EXPECT_TRUE(config->SetValue(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_NOT_ALLOWED,
        PROPERTY_RANDOM_ADDR, std::string("12:34:56:78:9A:BD"), true));
    EXPECT_TRUE(config->GetValue(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_NOT_ALLOWED,
        PROPERTY_RANDOM_ADDR, strValue));
    EXPECT_EQ(strValue, "12:34:56:78:9A:BD");
    bool boolValue = true;
    EXPECT_TRUE(config->SetValue(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_NOT_ALLOWED,
        PROPERTY_HFP_AG_VGS_SUPPORT, true, false));
    EXPECT_TRUE(config->SetValue(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_NOT_ALLOWED,
        PROPERTY_HFP_AG_VGS_SUPPORT, false, true));
    EXPECT_TRUE(config->GetValue(SECTION_BREDR_PAIRED_LIST, DEV_PBAP_NOT_ALLOWED,
        PROPERTY_HFP_AG_VGS_SUPPORT, boolValue));
    EXPECT_FALSE(boolValue);
    EXPECT_FALSE(config->RemoveSection(SECTION_BREDR_PAIRED_LIST, DEV_MISSING, false));
    EXPECT_TRUE(config->SetValue("TddTempSection", "TddTempSub", "TddProp", 1, false));
    EXPECT_TRUE(config->RemoveSection("TddTempSection", "TddTempSub", true));
    EXPECT_TRUE(config->Save());
}
}  // namespace bluetooth
}  // namespace OHOS
