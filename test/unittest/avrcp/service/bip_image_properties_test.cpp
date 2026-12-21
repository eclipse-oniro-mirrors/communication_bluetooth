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
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <vector>

#include "bip_image_properties.h"
#include "bip_image_format.h"
#include "bip_encoding.h"
#include "bip_transformation.h"
#include "bluetooth_host.h"
#include "bluetooth_log.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace bluetooth {
using namespace std;
using namespace Bluetooth;

constexpr int TIME = 4;
constexpr int32_t IMAGE_SIZE = 200;
constexpr int32_t NATIVE_FORMAT_SIZE = 100;
constexpr int32_t FORMAT_SIZE_UNSET = -1;
static BluetoothHost *host_;
class BipImagePropertiesTest : public testing::Test {
public:
    static void SetUpTestCase()
    {
        HILOGI("SetUpTestCase start");
        host_ = &BluetoothHost::GetDefaultHost();
        sleep(TIME);

        bool isBrEnable = host_->IsBrEnabled();
        HILOGI("isBrEnable = %{public}d", isBrEnable);

        if (!isBrEnable) {
            host_->EnableBle();
            host_->EnableBt();
            sleep(TIME);
        }
        HILOGI("SetUpTestCase end");
    }
    static void TearDownTestCase() {}
    void SetUp() {}
    void TearDown() {}
};

/*
 * @tc.number: BipImagePropertiesTest_Encode_001
 * @tc.name: AddNativeFormat
 * @tc.desc: AddNativeFormat
 */
HWTEST_F(BipImagePropertiesTest, BipImagePropertiesTest_Encode_001, TestSize.Level1)
{
    HILOGI("BipImagePropertiesTest_Encode_001 start");
    auto properties = std::make_shared<BipImageProperties>();
    std::shared_ptr<BipImageFormat> format = nullptr;
    properties->AddNativeFormat(format);
    std::string xml = properties->Encode();
    EXPECT_NE(xml.find("version=\"1.0\""), std::string::npos);
    HILOGI("BipImagePropertiesTest_Encode_001 end");
}

/*
 * @tc.number: BipImagePropertiesTest_AddFormat_002
 * @tc.name: AddNativeFormat
 * @tc.desc: Formats of the wrong type or null are ignored
 */
HWTEST_F(BipImagePropertiesTest, BipImagePropertiesTest_AddFormat_002, TestSize.Level1)
{
    HILOGI("BipImagePropertiesTest_AddFormat_002 start");
    auto properties = std::make_shared<BipImageProperties>();
    auto freshProperties = std::make_shared<BipImageProperties>();
    std::shared_ptr<BipImageFormat> nativeFormat = std::make_shared<BipImageFormat>(
        FORMAT_NATIVE, nullptr, nullptr, FORMAT_SIZE_UNSET, nullptr);
    std::shared_ptr<BipImageFormat> variantFormat = std::make_shared<BipImageFormat>(
        FORMAT_VARIANT, nullptr, nullptr, FORMAT_SIZE_UNSET, nullptr);

    properties->AddNativeFormat(nullptr);
    properties->AddNativeFormat(variantFormat);
    properties->AddVariantFormat(nullptr);
    properties->AddVariantFormat(nativeFormat);

    std::string xml = properties->Encode();
    EXPECT_EQ(xml.find("<native"), std::string::npos);
    EXPECT_EQ(xml.find("<variant"), std::string::npos);
    EXPECT_EQ(xml, freshProperties->Encode());
    HILOGI("BipImagePropertiesTest_AddFormat_002 end");
}

/*
 * @tc.number: BipImagePropertiesTest_Encode_002
 * @tc.name: Encode
 * @tc.desc: Encode writes handle, friendly name and complete native/variant formats
 */
HWTEST_F(BipImagePropertiesTest, BipImagePropertiesTest_Encode_002, TestSize.Level1)
{
    HILOGI("BipImagePropertiesTest_Encode_002 start");
    auto properties = std::make_shared<BipImageProperties>();
    properties->SetImageHandle("1234567");
    properties->SetFriendlyName("test");
    Media::InitializationOptions options;
    options.size.width = IMAGE_SIZE;
    options.size.height = IMAGE_SIZE;
    std::shared_ptr<Media::PixelMap> pixelMap = Media::PixelMap::Create(options);
    std::shared_ptr<BipEncoding> jpegEncoding = std::make_shared<BipEncoding>("JPEG");
    std::shared_ptr<BipEncoding> pngEncoding = std::make_shared<BipEncoding>("PNG");

    std::shared_ptr<BipImageFormat> nativeWithSize = std::make_shared<BipImageFormat>(
        FORMAT_NATIVE, jpegEncoding, pixelMap, NATIVE_FORMAT_SIZE, nullptr);
    std::shared_ptr<BipImageFormat> nativeWithoutSize = std::make_shared<BipImageFormat>(
        FORMAT_NATIVE, jpegEncoding, pixelMap, FORMAT_SIZE_UNSET, nullptr);
    std::shared_ptr<BipImageFormat> nativeWithoutEncoding = std::make_shared<BipImageFormat>(
        FORMAT_NATIVE, nullptr, nullptr, FORMAT_SIZE_UNSET, nullptr);
    std::shared_ptr<BipImageFormat> nativeWithoutPixel = std::make_shared<BipImageFormat>(
        FORMAT_NATIVE, jpegEncoding, nullptr, FORMAT_SIZE_UNSET, nullptr);
    properties->AddNativeFormat(nativeWithSize);
    properties->AddNativeFormat(nativeWithoutSize);
    properties->AddNativeFormat(nativeWithoutEncoding);
    properties->AddNativeFormat(nativeWithoutPixel);

    std::shared_ptr<BipImageFormat> variantFormat = std::make_shared<BipImageFormat>(
        FORMAT_VARIANT, pngEncoding, pixelMap, FORMAT_SIZE_UNSET, nullptr);
    std::shared_ptr<BipImageFormat> variantWithoutEncoding = std::make_shared<BipImageFormat>(
        FORMAT_VARIANT, nullptr, nullptr, FORMAT_SIZE_UNSET, nullptr);
    std::shared_ptr<BipImageFormat> variantWithoutPixel = std::make_shared<BipImageFormat>(
        FORMAT_VARIANT, pngEncoding, nullptr, FORMAT_SIZE_UNSET, nullptr);
    properties->AddVariantFormat(variantFormat);
    properties->AddVariantFormat(variantWithoutEncoding);
    properties->AddVariantFormat(variantWithoutPixel);

    std::string xml = properties->Encode();
    EXPECT_NE(xml.find("handle=\"1234567\""), std::string::npos);
    EXPECT_NE(xml.find("friendly-name=\"test\""), std::string::npos);
    EXPECT_NE(xml.find("size=\"100\""), std::string::npos);
    EXPECT_NE(xml.find("<native"), std::string::npos);
    EXPECT_NE(xml.find("<variant"), std::string::npos);
    HILOGI("BipImagePropertiesTest_Encode_002 end");
}
}  // namespace bluetooth
}  // namespace OHOS
