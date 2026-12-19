/*
 * Copyright (C) 2026 Huawei Device Co., Ltd.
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

#include <string>

#include "bluetooth_def.h"
#include "bluetooth_device.h"
#include "bluetooth_device_class.h"
#include "bluetooth_errorcode.h"
#include "bluetooth_utils.h"

using namespace testing::ext;

namespace OHOS {
namespace Bluetooth {
constexpr int INVALID_ENUM_VALUE = 99;
constexpr int NEGATIVE_ENUM_VALUE = -1;
constexpr int32_t UNKNOWN_ERROR_CODE = -9999;
constexpr size_t ADDRESS_TEXT_LENGTH = 17;
constexpr size_t MASK_PREFIX_LENGTH = 6;
constexpr size_t MASK_SUFFIX_POSITION = 14;
constexpr size_t MAC_COLON_POSITIONS[] = {2, 5, 8, 11, 14};

class BluetoothUtilsTest : public testing::Test {
public:
    BluetoothUtilsTest() = default;
    ~BluetoothUtilsTest() override = default;
    static void SetUpTestCase(void) {}
    static void TearDownTestCase(void) {}
    void SetUp() override {}
    void TearDown() override {}
};

/*
 * @tc.name: GetBtStateName_001
 * @tc.desc: Test every adapter state name and the unknown state fallback
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothUtilsTest, GetBtStateName_001, TestSize.Level1)
{
    EXPECT_EQ(GetBtStateName(static_cast<int>(BTStateID::STATE_TURNING_ON)), "STATE_TURNING_ON(0)");
    EXPECT_EQ(GetBtStateName(static_cast<int>(BTStateID::STATE_TURN_ON)), "STATE_TURN_ON(1)");
    EXPECT_EQ(GetBtStateName(static_cast<int>(BTStateID::STATE_TURNING_OFF)), "STATE_TURNING_OFF(2)");
    EXPECT_EQ(GetBtStateName(static_cast<int>(BTStateID::STATE_TURN_OFF)), "STATE_TURN_OFF(3)");
    EXPECT_EQ(GetBtStateName(INVALID_ENUM_VALUE), "Unknown");
    EXPECT_EQ(GetBtStateName(NEGATIVE_ENUM_VALUE), "Unknown");
}

/*
 * @tc.name: GetBtTransportName_001
 * @tc.desc: Test the transport name for classic, BLE and unknown transports
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothUtilsTest, GetBtTransportName_001, TestSize.Level1)
{
    EXPECT_EQ(GetBtTransportName(static_cast<int>(BTTransport::ADAPTER_BREDR)), "ADAPTER_BREDR(0)");
    EXPECT_EQ(GetBtTransportName(static_cast<int>(BTTransport::ADAPTER_BLE)), "ADAPTER_BLE(1)");
    EXPECT_EQ(GetBtTransportName(INVALID_ENUM_VALUE), "Unknown");
}

/*
 * @tc.name: GetProfileConnStateName_001
 * @tc.desc: Test every profile connection state name and the unknown state fallback
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothUtilsTest, GetProfileConnStateName_001, TestSize.Level1)
{
    EXPECT_EQ(GetProfileConnStateName(static_cast<int>(BTConnectState::CONNECTING)), "CONNECTING(0)");
    EXPECT_EQ(GetProfileConnStateName(static_cast<int>(BTConnectState::CONNECTED)), "CONNECTED(1)");
    EXPECT_EQ(GetProfileConnStateName(static_cast<int>(BTConnectState::DISCONNECTING)), "DISCONNECTING(2)");
    EXPECT_EQ(GetProfileConnStateName(static_cast<int>(BTConnectState::DISCONNECTED)), "DISCONNECTED(3)");
    EXPECT_EQ(GetProfileConnStateName(INVALID_ENUM_VALUE), "Unknown");
}

/*
 * @tc.name: GetUpdateOutputStackActionName_001
 * @tc.desc: Test the output stack action name mapping and the unknown action fallback
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothUtilsTest, GetUpdateOutputStackActionName_001, TestSize.Level1)
{
    EXPECT_EQ(GetUpdateOutputStackActionName(ACTION_WEAR), "WEAR(0)");
    EXPECT_EQ(GetUpdateOutputStackActionName(ACTION_UNWEAR), "UNWEAR(1)");
    EXPECT_EQ(GetUpdateOutputStackActionName(ACTION_ENABLE_FROM_REMOTE), "ENABLE_FROM_REMOTE(2)");
    EXPECT_EQ(GetUpdateOutputStackActionName(ACTION_DISABLE_FROM_REMOTE), "DISABLE_FROM_REMOTE(3)");
    EXPECT_EQ(GetUpdateOutputStackActionName(ACTION_ENABLE_WEAR_DETECTION), "ENABLE_WEAR_DETECTION(4)");
    EXPECT_EQ(GetUpdateOutputStackActionName(ACTION_DISABLE_WEAR_DETECTION), "DISABLE_WEAR_DETECTION(5)");
    EXPECT_EQ(GetUpdateOutputStackActionName(ACTION_USER_OPERATION), "USER_OPERATION(6)");
    EXPECT_EQ(GetUpdateOutputStackActionName(ACTION_STOP_VIRTUAL_CALL), "STOP_VIRTUAL_CALL(7)");
    EXPECT_EQ(GetUpdateOutputStackActionName(ACTION_UPDATE_DEVICE_TYPE), "UPDATE_DEVICE_TYPE(8)");
    EXPECT_EQ(GetUpdateOutputStackActionName(INVALID_ENUM_VALUE), "Unknown");
}

/*
 * @tc.name: GetErrorCode_001
 * @tc.desc: Test the error code mapping for a known code and an unknown code
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothUtilsTest, GetErrorCode_001, TestSize.Level1)
{
    int32_t invalidParam = static_cast<int32_t>(BtErrCode::BT_ERR_INVALID_PARAM);
    EXPECT_EQ(GetErrorCode(invalidParam), "BT_ERR_INVALID_PARAM(" + std::to_string(invalidParam) + ")");
    EXPECT_EQ(GetErrorCode(UNKNOWN_ERROR_CODE), "unknown error code: (" + std::to_string(UNKNOWN_ERROR_CODE) + ")");
}

/*
 * @tc.name: GetEncryptAddr_001
 * @tc.desc: Test address masking keeps the first and last bytes and rejects invalid lengths
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothUtilsTest, GetEncryptAddr_001, TestSize.Level1)
{
    std::string masked = GetEncryptAddr("00:11:22:33:44:55");
    EXPECT_EQ(masked.size(), ADDRESS_TEXT_LENGTH);
    EXPECT_EQ(masked.substr(0, MASK_PREFIX_LENGTH), "00:11:");
    EXPECT_EQ(masked.substr(MASK_SUFFIX_POSITION), ":55");
    EXPECT_EQ(masked.find("22"), std::string::npos);
    EXPECT_EQ(masked.find("33"), std::string::npos);
    EXPECT_EQ(GetEncryptAddr(""), "");
    EXPECT_EQ(GetEncryptAddr("00:11:22"), "");
}

/*
 * @tc.name: GenerateRandomMacAddress_001
 * @tc.desc: Test a generated random address uses the upper-case six-byte format
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothUtilsTest, GenerateRandomMacAddress_001, TestSize.Level1)
{
    std::string mac = GenerateRandomMacAddress();
    EXPECT_EQ(mac.size(), ADDRESS_TEXT_LENGTH);
    for (size_t pos : MAC_COLON_POSITIONS) {
        EXPECT_EQ(mac[pos], ':');
    }
    for (size_t i = 0; i < mac.size(); i++) {
        bool isColonPosition = false;
        for (size_t pos : MAC_COLON_POSITIONS) {
            if (i == pos) {
                isColonPosition = true;
                break;
            }
        }
        if (isColonPosition) {
            continue;
        }
        bool isHex = (mac[i] >= '0' && mac[i] <= '9') || (mac[i] >= 'A' && mac[i] <= 'F');
        EXPECT_TRUE(isHex);
    }
}

/*
 * @tc.name: CheckStrategyAndAccess_001
 * @tc.desc: Test the connection strategy and access authorization validity checks
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothUtilsTest, CheckStrategyAndAccess_001, TestSize.Level1)
{
    EXPECT_TRUE(CheckConnectionStrategyInvalid(static_cast<int32_t>(BTStrategyType::CONNECTION_ALLOWED)));
    EXPECT_TRUE(CheckConnectionStrategyInvalid(static_cast<int32_t>(BTStrategyType::CONNECTION_FORBIDDEN)));
    EXPECT_FALSE(CheckConnectionStrategyInvalid(static_cast<int32_t>(BTStrategyType::CONNECTION_UNKNOWN)));
    EXPECT_FALSE(CheckConnectionStrategyInvalid(INVALID_ENUM_VALUE));

    EXPECT_TRUE(CheckAccessAuthorizationInvalid(static_cast<int32_t>(BTPermissionType::ACCESS_UNKNOWN)));
    EXPECT_TRUE(CheckAccessAuthorizationInvalid(static_cast<int32_t>(BTPermissionType::ACCESS_ALLOWED)));
    EXPECT_TRUE(CheckAccessAuthorizationInvalid(static_cast<int32_t>(BTPermissionType::ACCESS_FORBIDDEN)));
    EXPECT_FALSE(CheckAccessAuthorizationInvalid(INVALID_ENUM_VALUE));
}

/*
 * @tc.name: DeviceClass_001
 * @tc.desc: Test a default device class supports no profile and no service
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothUtilsTest, DeviceClass_001, TestSize.Level1)
{
    BluetoothDeviceClass defaultClass;
    EXPECT_EQ(defaultClass.GetClassOfDevice(), 0);
    EXPECT_EQ(defaultClass.GetMajorClass(), 0);
    EXPECT_EQ(defaultClass.GetMajorMinorClass(), 0);
    EXPECT_FALSE(defaultClass.IsServiceSupported(BluetoothDevice::SERVICE_RENDER));
    EXPECT_FALSE(defaultClass.IsA2dpSupported());
    EXPECT_FALSE(defaultClass.IsA2dpSinkSupported());
    EXPECT_FALSE(defaultClass.IsHeadSetSupported());
    EXPECT_FALSE(defaultClass.IsOppSupported());
    EXPECT_FALSE(defaultClass.IsProfileSupported(BluetoothDevice::PROFILE_A2DP));
    EXPECT_FALSE(defaultClass.IsProfileSupported(BluetoothDevice::PROFILE_HEADSET));
    EXPECT_FALSE(defaultClass.IsProfileSupported(BluetoothDevice::PROFILE_OPP));
    EXPECT_FALSE(defaultClass.IsProfileSupported(BluetoothDevice::PROFILE_HID));
    EXPECT_FALSE(defaultClass.IsProfileSupported(BluetoothDevice::PROFILE_PANU));
    EXPECT_FALSE(defaultClass.IsProfileSupported(BluetoothDevice::PROFILE_NAP));
    EXPECT_FALSE(defaultClass.IsProfileSupported(BluetoothDevice::PROFILE_A2DP_SINK));
    EXPECT_FALSE(defaultClass.IsProfileSupported(-1));
}

/*
 * @tc.name: DeviceClass_002
 * @tc.desc: Test the audio and computer major/minor classes without service bits
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothUtilsTest, DeviceClass_002, TestSize.Level1)
{
    BluetoothDeviceClass hifi(BluetoothDevice::AUDIO_VIDEO_HIFI_AUDIO);
    EXPECT_TRUE(hifi.IsA2dpSupported());
    EXPECT_TRUE(hifi.IsA2dpSinkSupported());
    EXPECT_FALSE(hifi.IsHeadSetSupported());
    EXPECT_FALSE(hifi.IsOppSupported());
    int hifiClass = BluetoothDevice::AUDIO_VIDEO_HIFI_AUDIO;
    EXPECT_EQ(hifi.GetMajorMinorClass(), hifiClass);
    EXPECT_TRUE(hifi.IsProfileSupported(BluetoothDevice::PROFILE_A2DP));
    EXPECT_TRUE(hifi.IsProfileSupported(BluetoothDevice::PROFILE_A2DP_SINK));

    BluetoothDeviceClass handsFree(BluetoothDevice::AUDIO_VIDEO_HANDSFREE);
    EXPECT_FALSE(handsFree.IsA2dpSupported());
    EXPECT_TRUE(handsFree.IsHeadSetSupported());

    BluetoothDeviceClass headphones(BluetoothDevice::AUDIO_VIDEO_HEADPHONES);
    EXPECT_TRUE(headphones.IsA2dpSupported());
    EXPECT_FALSE(headphones.IsHeadSetSupported());

    BluetoothDeviceClass carAudio(BluetoothDevice::AUDIO_VIDEO_CAR_AUDIO);
    EXPECT_TRUE(carAudio.IsA2dpSupported());
    EXPECT_TRUE(carAudio.IsHeadSetSupported());

    BluetoothDeviceClass setTopBox(BluetoothDevice::AUDIO_VIDEO_SET_TOP_BOX);
    EXPECT_TRUE(setTopBox.IsA2dpSinkSupported());
    EXPECT_FALSE(setTopBox.IsA2dpSupported());

    BluetoothDeviceClass vcr(BluetoothDevice::AUDIO_VIDEO_VCR);
    EXPECT_TRUE(vcr.IsA2dpSinkSupported());

    BluetoothDeviceClass desktop(BluetoothDevice::COMPUTER_DESKTOP);
    EXPECT_TRUE(desktop.IsOppSupported());
    EXPECT_FALSE(desktop.IsA2dpSupported());
    EXPECT_TRUE(desktop.IsProfileSupported(BluetoothDevice::PROFILE_OPP));
}

/*
 * @tc.name: DeviceClass_003
 * @tc.desc: Test the service bits and the peripheral/network class based profile checks
 * @tc.type: FUNC
 */
HWTEST_F(BluetoothUtilsTest, DeviceClass_003, TestSize.Level1)
{
    BluetoothDeviceClass render(BluetoothDevice::SERVICE_RENDER);
    EXPECT_TRUE(render.IsServiceSupported(BluetoothDevice::SERVICE_RENDER));
    EXPECT_TRUE(render.IsA2dpSupported());
    EXPECT_TRUE(render.IsHeadSetSupported());
    EXPECT_FALSE(render.IsA2dpSinkSupported());
    EXPECT_FALSE(render.IsOppSupported());
    EXPECT_TRUE(render.IsProfileSupported(BluetoothDevice::PROFILE_A2DP));
    EXPECT_TRUE(render.IsProfileSupported(BluetoothDevice::PROFILE_HEADSET));

    BluetoothDeviceClass capture(BluetoothDevice::SERVICE_CAPTURE);
    EXPECT_TRUE(capture.IsServiceSupported(BluetoothDevice::SERVICE_CAPTURE));
    EXPECT_TRUE(capture.IsA2dpSinkSupported());
    EXPECT_FALSE(capture.IsA2dpSupported());

    BluetoothDeviceClass objectTransfer(BluetoothDevice::SERVICE_OBJECT_TRANSFER);
    EXPECT_TRUE(objectTransfer.IsServiceSupported(BluetoothDevice::SERVICE_OBJECT_TRANSFER));
    EXPECT_TRUE(objectTransfer.IsOppSupported());
    EXPECT_TRUE(objectTransfer.IsProfileSupported(BluetoothDevice::PROFILE_OPP));

    BluetoothDeviceClass networking(BluetoothDevice::SERVICE_NETWORKING);
    EXPECT_TRUE(networking.IsServiceSupported(BluetoothDevice::SERVICE_NETWORKING));
    EXPECT_TRUE(networking.IsProfileSupported(BluetoothDevice::PROFILE_PANU));
    EXPECT_TRUE(networking.IsProfileSupported(BluetoothDevice::PROFILE_NAP));

    BluetoothDeviceClass peripheral(BluetoothDevice::MAJOR_PERIPHERAL);
    EXPECT_TRUE(peripheral.IsProfileSupported(BluetoothDevice::PROFILE_HID));

    BluetoothDeviceClass networkingMajor(BluetoothDevice::MAJOR_NETWORKING);
    EXPECT_TRUE(networkingMajor.IsProfileSupported(BluetoothDevice::PROFILE_PANU));
    EXPECT_TRUE(networkingMajor.IsProfileSupported(BluetoothDevice::PROFILE_NAP));
}
}  // namespace Bluetooth
}  // namespace OHOS
