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
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>
#include "bluetooth_log.h"
#include "xml_parse.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace bluetooth {
namespace {
const std::string XML_TEST_PATH = "/data/local/tmp/bt_xml_parse_unit_test.xml";
const char *XML_TEST_CONTENT = R"XML(<?xml version="1.0"?>
<config>
    <T1 section="Host">
        <T1 property="Address">00:11:22:33:44:55</T1>
        <T1 property="BleSecurity">true</T1>
        <T1 property="BleSecurityOff">false</T1>
        <T1 property="BadBool">invalid</T1>
        <T1 property="IntValue">0x1F</T1>
        <T1 property="BadInt">nothex</T1>
        <T1 property="EmptyValue"/>
    </T1>
    <T2 section="EmptySection"></T2>
    <T3 section="NoteSection">
        <!-- a node without section attribute -->
        <T1 section="SubA">
            <T1 property="SubProp">valueA</T1>
        </T1>
        <T1 section="SubB"></T1>
    </T3>
    <T1 section="RootProps">
        <T1 property="OnlyProp">0x10</T1>
    </T1>
</config>
)XML";

void WriteXmlFile(const std::string &path, const char *content)
{
    std::ofstream out(path, std::ios::out | std::ios::trunc);
    out << content;
}

class XmlParseTest : public testing::Test {
public:
    static void SetUpTestCase()
    {
        WriteXmlFile(XML_TEST_PATH, XML_TEST_CONTENT);
    }
    static void TearDownTestCase()
    {
        std::remove(XML_TEST_PATH.c_str());
    }
    void SetUp() override
    {
        ASSERT_TRUE(parse_.Load(XML_TEST_PATH));
    }
    void TearDown() override
    {
    }
private:
    utility::XmlParse parse_;
};
}  // namespace

/**
 * @tc.name: XmlParse_UnloadedDocument_001
 * @tc.desc: An unloaded document is treated as empty for every query.
 * @tc.type: FUNC
 */
HWTEST_F(XmlParseTest, XmlParse_UnloadedDocument_001, TestSize.Level1)
{
    utility::XmlParse unloaded;
    int intValue = 0;
    std::string strValue = "keep";
    bool boolValue = true;
    std::vector<std::string> subSections;
    EXPECT_FALSE(unloaded.GetValue("Host", "Address", intValue));
    EXPECT_FALSE(unloaded.GetValue("Host", "Address", strValue));
    EXPECT_FALSE(unloaded.GetValue("Host", "BleSecurity", boolValue));
    EXPECT_FALSE(unloaded.HasProperty("Host", "Address"));
    EXPECT_FALSE(unloaded.GetSubSections("Host", subSections));
    EXPECT_FALSE(unloaded.RemoveSection("Host", "SubA"));
    EXPECT_FALSE(unloaded.RemoveSection("Host"));
    EXPECT_FALSE(unloaded.RemoveProperty("Host", "Address"));
    EXPECT_FALSE(unloaded.HasSection("Host"));
    EXPECT_FALSE(unloaded.HasSection("Host", "SubA"));
    EXPECT_FALSE(unloaded.SetValue("Host", "BoolProp", true));
}

/**
 * @tc.name: XmlParse_GetValueByType_002
 * @tc.desc: Integer, string and boolean properties are read with their stored values.
 * @tc.type: FUNC
 */
HWTEST_F(XmlParseTest, XmlParse_GetValueByType_002, TestSize.Level1)
{
    int intValue = 0;
    EXPECT_TRUE(parse_.GetValue("Host", "IntValue", intValue));
    EXPECT_EQ(intValue, 31);
    EXPECT_FALSE(parse_.GetValue("Host", "EmptyValue", intValue));
    bool boolValue = false;
    EXPECT_TRUE(parse_.GetValue("Host", "BleSecurity", boolValue));
    EXPECT_TRUE(boolValue);
    EXPECT_TRUE(parse_.GetValue("Host", "BleSecurityOff", boolValue));
    EXPECT_FALSE(boolValue);
    EXPECT_FALSE(parse_.GetValue("Host", "BadBool", boolValue));
    EXPECT_FALSE(parse_.GetValue("Host", "EmptyValue", boolValue));
    std::string strValue;
    EXPECT_TRUE(parse_.GetValue("Host", "Address", strValue));
    EXPECT_EQ(strValue, "00:11:22:33:44:55");
    EXPECT_TRUE(parse_.GetValue("NoteSection", "SubA", "SubProp", strValue));
    EXPECT_EQ(strValue, "valueA");
    int subInt = 0;
    EXPECT_TRUE(parse_.GetValue("RootProps", "OnlyProp", subInt));
    EXPECT_EQ(subInt, 16);
}

/**
 * @tc.name: XmlParse_HasSectionAndProperty_003
 * @tc.desc: Section and property lookups cover missing nodes, empty sections and sub sections.
 * @tc.type: FUNC
 */
HWTEST_F(XmlParseTest, XmlParse_HasSectionAndProperty_003, TestSize.Level1)
{
    EXPECT_TRUE(parse_.HasSection("Host"));
    EXPECT_FALSE(parse_.HasSection("Missing"));
    EXPECT_TRUE(parse_.HasSection("NoteSection", "SubA"));
    EXPECT_FALSE(parse_.HasSection("NoteSection", "Missing"));
    EXPECT_FALSE(parse_.HasSection("Missing", "SubA"));
    EXPECT_FALSE(parse_.HasSection("EmptySection", "SubA"));
    EXPECT_TRUE(parse_.HasProperty("Host", "Address"));
    EXPECT_FALSE(parse_.HasProperty("Host", "Missing"));
    EXPECT_FALSE(parse_.HasProperty("EmptySection", "Missing"));
    EXPECT_FALSE(parse_.HasProperty("MissingSection", "Missing"));
    EXPECT_FALSE(parse_.HasProperty("Host", "SubA", "SubProp"));
    EXPECT_TRUE(parse_.HasProperty("NoteSection", "SubA", "SubProp"));
}

/**
 * @tc.name: XmlParse_GetSubSections_004
 * @tc.desc: Sub sections are listed in document order and non section nodes are ignored.
 * @tc.type: FUNC
 */
HWTEST_F(XmlParseTest, XmlParse_GetSubSections_004, TestSize.Level1)
{
    std::vector<std::string> subSections;
    EXPECT_TRUE(parse_.GetSubSections("NoteSection", subSections));
    ASSERT_EQ(subSections.size(), 2u);
    EXPECT_EQ(subSections[0], "SubA");
    EXPECT_EQ(subSections[1], "SubB");
    subSections.clear();
    EXPECT_FALSE(parse_.GetSubSections("Host", subSections));
    EXPECT_TRUE(subSections.empty());
    EXPECT_FALSE(parse_.GetSubSections("EmptySection", subSections));
    EXPECT_FALSE(parse_.GetSubSections("Missing", subSections));
}

/**
 * @tc.name: XmlParse_SetValueAndReadBack_005
 * @tc.desc: Properties in new or existing nodes are updated and read back for each value type.
 * @tc.type: FUNC
 */
HWTEST_F(XmlParseTest, XmlParse_SetValueAndReadBack_005, TestSize.Level1)
{
    int intValue = 0;
    EXPECT_TRUE(parse_.SetValue("NewSection", "NewSub", "NewInt", 15));
    EXPECT_TRUE(parse_.GetValue("NewSection", "NewSub", "NewInt", intValue));
    EXPECT_EQ(intValue, 15);
    EXPECT_TRUE(parse_.SetValue("Host", "IntValue", 32));
    EXPECT_TRUE(parse_.GetValue("Host", "IntValue", intValue));
    EXPECT_EQ(intValue, 32);
    std::string strValue;
    EXPECT_TRUE(parse_.SetValue("Host", "Address", std::string("11:22:33:44:55:66")));
    EXPECT_TRUE(parse_.GetValue("Host", "Address", strValue));
    EXPECT_EQ(strValue, "11:22:33:44:55:66");
    EXPECT_TRUE(parse_.SetValue("RootProps", "NewString", std::string("text")));
    EXPECT_TRUE(parse_.GetValue("RootProps", "NewString", strValue));
    EXPECT_EQ(strValue, "text");
    bool boolValue = false;
    EXPECT_TRUE(parse_.SetValue("Host", "NewBool", true));
    EXPECT_TRUE(parse_.GetValue("Host", "NewBool", boolValue));
    EXPECT_TRUE(boolValue);
    EXPECT_TRUE(parse_.SetValue("Host", "NewBool", false));
    EXPECT_TRUE(parse_.GetValue("Host", "NewBool", boolValue));
    EXPECT_FALSE(boolValue);
    EXPECT_TRUE(parse_.SetValue("Host", "RootBool", true));
    EXPECT_TRUE(parse_.SetValue("Host", "RootBool", false));
    EXPECT_TRUE(parse_.GetValue("Host", "RootBool", boolValue));
    EXPECT_FALSE(boolValue);
    EXPECT_TRUE(parse_.SetValue("NoteSection", "SubA", "SubBool", true));
    EXPECT_TRUE(parse_.GetValue("NoteSection", "SubA", "SubBool", boolValue));
    EXPECT_TRUE(boolValue);
    EXPECT_TRUE(parse_.SetValue("NoteSection", "SubA", "SubBool", false));
    EXPECT_TRUE(parse_.GetValue("NoteSection", "SubA", "SubBool", boolValue));
    EXPECT_FALSE(boolValue);
    EXPECT_TRUE(parse_.SetValue("NoteSection", "SubA", "SubProp", std::string("newValue")));
}

/**
 * @tc.name: XmlParse_RemoveSectionAndProperty_006
 * @tc.desc: Removing existing and missing sections or properties reports the matching result.
 * @tc.type: FUNC
 */
HWTEST_F(XmlParseTest, XmlParse_RemoveSectionAndProperty_006, TestSize.Level1)
{
    EXPECT_TRUE(parse_.RemoveProperty("Host", "Address"));
    EXPECT_FALSE(parse_.HasProperty("Host", "Address"));
    EXPECT_FALSE(parse_.RemoveProperty("Host", "Address"));
    EXPECT_FALSE(parse_.RemoveProperty("Missing", "Address"));
    EXPECT_TRUE(parse_.RemoveProperty("NoteSection", "SubA", "SubProp"));
    EXPECT_FALSE(parse_.RemoveProperty("NoteSection", "SubA", "SubProp"));
    EXPECT_TRUE(parse_.RemoveSection("NoteSection", "SubA"));
    EXPECT_FALSE(parse_.RemoveSection("NoteSection", "SubA"));
    EXPECT_FALSE(parse_.RemoveSection("Missing", "SubA"));
    EXPECT_FALSE(parse_.RemoveSection("Host", "SubA"));
    EXPECT_TRUE(parse_.RemoveSection("NoteSection"));
    EXPECT_FALSE(parse_.RemoveSection("NoteSection"));
}
}  // namespace bluetooth
}  // namespace OHOS
