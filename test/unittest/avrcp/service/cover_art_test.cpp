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
#include <gmock/gmock.h>
#include <memory>
#include <string>
#include <vector>

#include "btcommon/timer_manager.h"
#include "bluetooth_host.h"
#include "bluetooth_log.h"
#include "cover_art.h"
#include "avrcp_cover_art_storage.h"
#include "avrcp_tg_bip_obex_server.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace bluetooth {
using namespace std;
using namespace Bluetooth;

constexpr int TIME = 4;
constexpr int SIZE = 200;
constexpr int SMALL_IMAGE_SIZE = 50;
constexpr int32_t DESCRIPTOR_SIZE_UNSET = -1;
static BluetoothHost *host_;
static std::shared_ptr<CoverArt> coverArt_ = nullptr;
class CoverArtTest : public testing::Test {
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
 * @tc.number: CoverArt_GetImageHandle_001
 * @tc.name: GetImageHandle
 * @tc.desc: GetImageHandle
 */
HWTEST_F(CoverArtTest, CoverArt_GetImageHandle_001, TestSize.Level1)
{
    HILOGI("CoverArt_GetImageHandle_001 start");
    std::string testHandle = "1234567";
    Media::InitializationOptions options;
    options.size.width = SIZE;
    options.size.height = SIZE;
    std::shared_ptr<Media::PixelMap> pixelMap = Media::PixelMap::Create(options);
    std::shared_ptr<CoverArt> coverArt = std::make_shared<CoverArt>(pixelMap);
    coverArt->SetImageHandle(testHandle);
    std::string handle = coverArt->GetImageHandle();
    EXPECT_EQ(handle, testHandle);
    HILOGI("CoverArt_GetImageHandle_001 end");
}

/*
 * @tc.number: CoverArt_GetImageProperties_001
 * @tc.name: GetImageProperties
 * @tc.desc: Test GetImageProperties returns non-null properties
 */
HWTEST_F(CoverArtTest, CoverArt_GetImageProperties_001, TestSize.Level1)
{
    HILOGI("CoverArt_GetImageProperties_001 start");
    Media::InitializationOptions options;
    options.size.width = SIZE;
    options.size.height = SIZE;
    std::shared_ptr<Media::PixelMap> pixelMap = Media::PixelMap::Create(options);
    std::shared_ptr<CoverArt> coverArt = std::make_shared<CoverArt>(pixelMap);
    std::shared_ptr<BipImageProperties> properties = coverArt->GetImageProperties();
    EXPECT_NE(properties, nullptr);
    HILOGI("CoverArt_GetImageProperties_001 end");
}

/*
 * @tc.number: CoverArt_GetImage_002
 * @tc.name: GetImage
 * @tc.desc: A small image is kept without scaling and a null descriptor is rejected
 */
HWTEST_F(CoverArtTest, CoverArt_GetImage_002, TestSize.Level1)
{
    HILOGI("CoverArt_GetImage_002 start");
    Media::InitializationOptions smallOptions;
    smallOptions.size.width = SMALL_IMAGE_SIZE;
    smallOptions.size.height = SMALL_IMAGE_SIZE;
    std::shared_ptr<Media::PixelMap> smallPixelMap = Media::PixelMap::Create(smallOptions);
    std::shared_ptr<CoverArt> coverArt = std::make_shared<CoverArt>(smallPixelMap);
    EXPECT_NE(coverArt->GetImage(), nullptr);

    std::shared_ptr<BipImageDescriptor> nullDescriptor = nullptr;
    EXPECT_EQ(coverArt->GetImage(nullDescriptor), nullptr);

    std::shared_ptr<BipImageDescriptor> emptyDescriptor = std::make_shared<BipImageDescriptor>(
        nullptr, nullptr, DESCRIPTOR_SIZE_UNSET, DESCRIPTOR_SIZE_UNSET);
    EXPECT_EQ(coverArt->GetImage(emptyDescriptor), nullptr);
    HILOGI("CoverArt_GetImage_002 end");
}

/*
 * @tc.number: CoverArt_GetImageDescriptor_001
 * @tc.name: GetImage
 * @tc.desc: Descriptor validation checks encoding, width and height
 */
HWTEST_F(CoverArtTest, CoverArt_GetImageDescriptor_001, TestSize.Level1)
{
    HILOGI("CoverArt_GetImageDescriptor_001 start");
    Media::InitializationOptions options;
    options.size.width = SIZE;
    options.size.height = SIZE;
    std::shared_ptr<Media::PixelMap> pixelMap = Media::PixelMap::Create(options);
    std::shared_ptr<CoverArt> coverArt = std::make_shared<CoverArt>(pixelMap);
    std::shared_ptr<BipEncoding> jpegEncoding = std::make_shared<BipEncoding>("JPEG");
    std::shared_ptr<BipEncoding> pngEncoding = std::make_shared<BipEncoding>("PNG");

    std::shared_ptr<BipImageDescriptor> noPixelDescriptor = std::make_shared<BipImageDescriptor>(
        jpegEncoding, nullptr, DESCRIPTOR_SIZE_UNSET, DESCRIPTOR_SIZE_UNSET);
    EXPECT_EQ(coverArt->GetImage(noPixelDescriptor), nullptr);

    std::shared_ptr<BipImageDescriptor> noEncodingDescriptor = std::make_shared<BipImageDescriptor>(
        nullptr, pixelMap, DESCRIPTOR_SIZE_UNSET, DESCRIPTOR_SIZE_UNSET);
    EXPECT_EQ(coverArt->GetImage(noEncodingDescriptor), nullptr);

    std::shared_ptr<BipImageDescriptor> pngDescriptor = std::make_shared<BipImageDescriptor>(
        pngEncoding, pixelMap, DESCRIPTOR_SIZE_UNSET, DESCRIPTOR_SIZE_UNSET);
    EXPECT_EQ(coverArt->GetImage(pngDescriptor), nullptr);

    Media::InitializationOptions narrowOptions;
    narrowOptions.size.width = SMALL_IMAGE_SIZE;
    narrowOptions.size.height = SIZE;
    std::shared_ptr<Media::PixelMap> narrowPixelMap = Media::PixelMap::Create(narrowOptions);
    std::shared_ptr<BipImageDescriptor> narrowDescriptor = std::make_shared<BipImageDescriptor>(
        jpegEncoding, narrowPixelMap, DESCRIPTOR_SIZE_UNSET, DESCRIPTOR_SIZE_UNSET);
    EXPECT_EQ(coverArt->GetImage(narrowDescriptor), nullptr);

    Media::InitializationOptions shortOptions;
    shortOptions.size.width = SIZE;
    shortOptions.size.height = SMALL_IMAGE_SIZE;
    std::shared_ptr<Media::PixelMap> shortPixelMap = Media::PixelMap::Create(shortOptions);
    std::shared_ptr<BipImageDescriptor> shortDescriptor = std::make_shared<BipImageDescriptor>(
        jpegEncoding, shortPixelMap, DESCRIPTOR_SIZE_UNSET, DESCRIPTOR_SIZE_UNSET);
    EXPECT_EQ(coverArt->GetImage(shortDescriptor), nullptr);

    std::shared_ptr<BipImageDescriptor> validDescriptor = std::make_shared<BipImageDescriptor>(
        jpegEncoding, pixelMap, DESCRIPTOR_SIZE_UNSET, DESCRIPTOR_SIZE_UNSET);
    EXPECT_NE(coverArt->GetImage(validDescriptor), nullptr);
    HILOGI("CoverArt_GetImageDescriptor_001 end");
}

constexpr uint8_t IMG_HANDLE_HEADER_ID = 0x30;
constexpr uint8_t IMG_DESCRIPTOR_HEADER_ID = 0x71;
constexpr size_t UTF16_UNIT_SIZE = 2;
constexpr int32_t TEST_IMAGE_WIDTH = 200;
constexpr int32_t TEST_IMAGE_HEIGHT = 200;
constexpr char TEST_IMAGE_TYPE[] = "x-bt/img-img";
constexpr char TEST_THUMBNAIL_TYPE[] = "x-bt/img-thm";
const std::string TEST_IMAGE_HANDLE = "1234567";
const std::string TEST_INVALID_HANDLE = "12a4567";
const std::string TEST_SHORT_HANDLE = "12345";
const std::string DESCRIPTOR_VALID =
    "<image-descriptor><other/><image encoding=\"JPEG\" pixel=\"200*200\" size=\"100\" maxsize=\"200\"/>"
    "</image-descriptor>";
const std::string DESCRIPTOR_BARE = "<root><image/></root>";
const std::string DESCRIPTOR_BAD_SIZE = "<image-descriptor><image size=\"abc\"/></image-descriptor>";
const std::string DESCRIPTOR_BAD_MAX_SIZE =
    "<image-descriptor><image size=\"100\" maxsize=\"abc\"/></image-descriptor>";
const std::string DESCRIPTOR_BAD_WIDTH = "<image-descriptor><image pixel=\"abc*200\"/></image-descriptor>";
const std::string DESCRIPTOR_BAD_HEIGHT = "<image-descriptor><image pixel=\"200*abc\"/></image-descriptor>";
const std::string DESCRIPTOR_NO_SEPARATOR = "<image-descriptor><image pixel=\"200\"/></image-descriptor>";

static std::vector<uint8_t> StringToBytes(const std::string &text)
{
    return std::vector<uint8_t>(text.begin(), text.end());
}

static std::vector<uint8_t> StringToUtf16Be(const std::string &text)
{
    std::vector<uint8_t> bytes;
    bytes.reserve(text.size() * UTF16_UNIT_SIZE);
    for (char ch : text) {
        bytes.push_back(0);
        bytes.push_back(static_cast<uint8_t>(ch));
    }
    return bytes;
}

static int SendImageGet(AvrcpBipObexServer &server, const std::string &type, const std::string &imageHandle,
    const std::string &descriptor)
{
    ObexHeader request;
    ObexHeader reply;
    std::vector<uint8_t> output;
    bool sendBodyHeader = false;
    request.SetHeader(TYPE, StringToBytes(type));
    if (!imageHandle.empty()) {
        request.SetHeader(IMG_HANDLE_HEADER_ID, StringToUtf16Be(imageHandle));
    }
    if (!descriptor.empty()) {
        request.SetHeader(IMG_DESCRIPTOR_HEADER_ID, StringToBytes(descriptor));
    }
    return server.OnGet(request, reply, output, sendBodyHeader);
}

static std::string StoreTestImage()
{
    Media::InitializationOptions options;
    options.size.width = TEST_IMAGE_WIDTH;
    options.size.height = TEST_IMAGE_HEIGHT;
    std::shared_ptr<Media::PixelMap> pixelMap = Media::PixelMap::Create(options);
    std::shared_ptr<CoverArt> coverArt = std::make_shared<CoverArt>(pixelMap);
    return AvrcpCoverArtStorage::GetInstance()->StoreImage(coverArt);
}

/*
 * @tc.number: CoverArt_ObexOnGetImageHandle_001
 * @tc.name: ObexOnGetImageHandle
 * @tc.desc: Image handles must have seven digits and exist in the image storage
 */
HWTEST_F(CoverArtTest, CoverArt_ObexOnGetImageHandle_001, TestSize.Level1)
{
    HILOGI("CoverArt_ObexOnGetImageHandle_001 start");
    std::string deviceAddr = "11:22:33:44:55:66";
    std::weak_ptr<BipService> weakService;
    std::shared_ptr<AvrcpBipObexServer> server = std::make_shared<AvrcpBipObexServer>(
        deviceAddr, weakService);
    EXPECT_EQ(SendImageGet(*server, TEST_IMAGE_TYPE, TEST_INVALID_HANDLE, ""),
        ResponseCodes::OBEX_HTTP_PRECON_FAILED);
    EXPECT_EQ(SendImageGet(*server, TEST_IMAGE_TYPE, TEST_SHORT_HANDLE, ""),
        ResponseCodes::OBEX_HTTP_PRECON_FAILED);
    // The storage returns an image slot without pixel data for an unknown but well-formed handle,
    // so the server reports a precondition failure instead of a missing handle.
    EXPECT_EQ(SendImageGet(*server, TEST_IMAGE_TYPE, TEST_IMAGE_HANDLE, ""),
        ResponseCodes::OBEX_HTTP_PRECON_FAILED);
    EXPECT_EQ(SendImageGet(*server, TEST_THUMBNAIL_TYPE, "", ""), ResponseCodes::OBEX_HTTP_BAD_REQUEST);
    HILOGI("CoverArt_ObexOnGetImageHandle_001 end");
}

/*
 * @tc.number: CoverArt_ObexOnGetImageDescriptor_001
 * @tc.name: ObexOnGetImageDescriptor
 * @tc.desc: A complete descriptor returns the image, a descriptor without encoding or pixel is rejected
 *           and an absent descriptor falls back to the raw image
 */
HWTEST_F(CoverArtTest, CoverArt_ObexOnGetImageDescriptor_001, TestSize.Level1)
{
    HILOGI("CoverArt_ObexOnGetImageDescriptor_001 start");
    std::string deviceAddr = "11:22:33:44:55:66";
    std::weak_ptr<BipService> weakService;
    std::shared_ptr<AvrcpBipObexServer> server = std::make_shared<AvrcpBipObexServer>(
        deviceAddr, weakService);
    AvrcpCoverArtStorage *storage = AvrcpCoverArtStorage::GetInstance();
    std::string imageHandle = StoreTestImage();
    EXPECT_FALSE(imageHandle.empty());
    EXPECT_EQ(SendImageGet(*server, TEST_IMAGE_TYPE, imageHandle, DESCRIPTOR_VALID),
        ResponseCodes::OBEX_HTTP_OK);
    EXPECT_EQ(SendImageGet(*server, TEST_IMAGE_TYPE, imageHandle, DESCRIPTOR_BARE),
        ResponseCodes::OBEX_HTTP_PRECON_FAILED);
    EXPECT_EQ(SendImageGet(*server, TEST_IMAGE_TYPE, imageHandle, ""), ResponseCodes::OBEX_HTTP_OK);
    storage->Clear();
    HILOGI("CoverArt_ObexOnGetImageDescriptor_001 end");
}

/*
 * @tc.number: CoverArt_ObexOnGetImageInvalidDescriptor_001
 * @tc.name: ObexOnGetImageInvalidDescriptor
 * @tc.desc: Malformed size, maxsize or pixel attributes ignore the descriptor, while an incomplete
 *           pixel attribute yields an unusable descriptor
 */
HWTEST_F(CoverArtTest, CoverArt_ObexOnGetImageInvalidDescriptor_001, TestSize.Level1)
{
    HILOGI("CoverArt_ObexOnGetImageInvalidDescriptor_001 start");
    std::string deviceAddr = "11:22:33:44:55:66";
    std::weak_ptr<BipService> weakService;
    std::shared_ptr<AvrcpBipObexServer> server = std::make_shared<AvrcpBipObexServer>(
        deviceAddr, weakService);
    AvrcpCoverArtStorage *storage = AvrcpCoverArtStorage::GetInstance();
    std::string imageHandle = StoreTestImage();
    EXPECT_FALSE(imageHandle.empty());
    EXPECT_EQ(SendImageGet(*server, TEST_IMAGE_TYPE, imageHandle, DESCRIPTOR_BAD_SIZE),
        ResponseCodes::OBEX_HTTP_OK);
    EXPECT_EQ(SendImageGet(*server, TEST_IMAGE_TYPE, imageHandle, DESCRIPTOR_BAD_MAX_SIZE),
        ResponseCodes::OBEX_HTTP_OK);
    EXPECT_EQ(SendImageGet(*server, TEST_IMAGE_TYPE, imageHandle, DESCRIPTOR_BAD_WIDTH),
        ResponseCodes::OBEX_HTTP_OK);
    EXPECT_EQ(SendImageGet(*server, TEST_IMAGE_TYPE, imageHandle, DESCRIPTOR_BAD_HEIGHT),
        ResponseCodes::OBEX_HTTP_OK);
    EXPECT_EQ(SendImageGet(*server, TEST_IMAGE_TYPE, imageHandle, DESCRIPTOR_NO_SEPARATOR),
        ResponseCodes::OBEX_HTTP_PRECON_FAILED);
    storage->Clear();
    HILOGI("CoverArt_ObexOnGetImageInvalidDescriptor_001 end");
}

/*
 * @tc.number: CoverArt_CoverArt_001
 * @tc.name: CoverArt
 * @tc.desc: CoverArt
 */
HWTEST_F(CoverArtTest, CoverArt_CoverArt_001, TestSize.Level1)
{
    HILOGI("CoverArt_CoverArt_001 start");
    Media::InitializationOptions options;
    options.size.width = SIZE * 2;
    options.size.height = SIZE;
    std::shared_ptr<Media::PixelMap> pixelMap = Media::PixelMap::Create(options);
    EXPECT_NE(pixelMap, nullptr);
    std::shared_ptr<CoverArt> coverArt = std::make_shared<CoverArt>(pixelMap);
    std::shared_ptr<Media::PixelMap> image = coverArt->GetImage();
    EXPECT_NE(image, nullptr);
    EXPECT_EQ(image->GetWidth(), SIZE);
    EXPECT_EQ(image->GetHeight(), SIZE);
    HILOGI("CoverArt_CoverArt_001 end");
}
}  // namespace bluetooth
}  // namespace OHOS
