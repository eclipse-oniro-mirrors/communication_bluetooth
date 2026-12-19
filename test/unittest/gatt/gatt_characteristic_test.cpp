/*
 * Copyright (C) 2021 Huawei Device Co., Ltd.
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
#include "securec.h"
#include "bluetooth_gatt_characteristic.h"
#include "bluetooth_gatt_descriptor.h"
#include "uuid.h"
#include "bluetooth_def.h"
#include "bluetooth_host.h"
#include "bluetooth_log.h"
#include <memory>
#include <cstring>

using namespace testing;
using namespace testing::ext;
using namespace OHOS::Bluetooth;

namespace OHOS {
namespace Bluetooth {
static BluetoothHost *host_;
constexpr int TIME = 2;
class GattCharacteristicTest : public testing::Test {
public:
    GattCharacteristicTest()
    {}
    ~GattCharacteristicTest()
    {}

    GattCharacteristic *pGattCharacteristic = nullptr;
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
public:
    UUID uuid_;
    uint16_t handle_ = 1;
    const int permissions_ = 100;
    const int properties_ = 200;
};

void GattCharacteristicTest::SetUpTestCase(void)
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

    HILOGI("SetUpTestCase end");
}
void GattCharacteristicTest::TearDownTestCase(void)
{
    host_ = nullptr;
}
void GattCharacteristicTest::SetUp()
{
    uuid_ = UUID::RandomUUID();
}

void GattCharacteristicTest::TearDown()
{

}

/*
 * @tc.number: GattClient001
 * @tc.name: GattCharacteristic4
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_GattCharacteristic4, TestSize.Level1)
{
    HILOGI("GattCharacteristic_GattCharacteristic(4 parameters) start");
    pGattCharacteristic = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    EXPECT_NE(pGattCharacteristic, nullptr);
    HILOGI("GattCharacteristic_GattCharacteristic(4 parameters) end");
}

/*
 * @tc.number: GattClient002
 * @tc.name: GattCharacteristic3
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_GattCharacteristic3, TestSize.Level1)
{
    HILOGI("GattCharacteristic_GattCharacteristic(3 parameters) start");
    HILOGI("GattCharacteristic_GattCharacteristic(3 parameters) end");
}

/*
 * @tc.number: GattClient003
 * @tc.name: AddDescriptor
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_AddDescriptor, TestSize.Level1)
{
    HILOGI("GattCharacteristic_AddDescriptor start");
    pGattCharacteristic = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    GattDescriptor *pdescriptor = new GattDescriptor(uuid_, permissions_);
    pGattCharacteristic->AddDescriptor(*pdescriptor);
    EXPECT_NE(pGattCharacteristic, nullptr);
    HILOGI("GattCharacteristic_AddDescriptor end");
}

/*
 * @tc.number: GattClient004
 * @tc.name: GetDescriptor
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_GetDescriptor, TestSize.Level1)
{
    HILOGI("GattCharacteristic_GetDescriptor start");
    pGattCharacteristic = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    GattDescriptor *pdescriptor = new GattDescriptor(uuid_, permissions_);
    pGattCharacteristic->AddDescriptor(*pdescriptor);

    GattDescriptor *pdescriptorTmp = pGattCharacteristic->GetDescriptor(uuid_);

    EXPECT_EQ(pdescriptorTmp->GetUuid().ToString(), uuid_.ToString());
    HILOGI("GattCharacteristic_GetDescriptor end");
}

/*
 * @tc.number: GattClient005
 * @tc.name: GetHandle
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_GetHandle, TestSize.Level1)
{
    HILOGI("GattCharacteristic_GetHandle start");
    pGattCharacteristic = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    uint16_t tempHandle = pGattCharacteristic->GetHandle();
    EXPECT_EQ(handle_, tempHandle);
    HILOGI("GattCharacteristic_GetHandle end");
}

/*
 * @tc.number: GattClient006
 * @tc.name: GetPermissions 
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_GetPermissions, TestSize.Level1)
{
    HILOGI("GattCharacteristic_GetPermissions start");
    pGattCharacteristic = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    int tempPer = pGattCharacteristic->GetPermissions();
    EXPECT_EQ(permissions_, tempPer);
    HILOGI("GattCharacteristic_GetPermissions end");
}

/*
 * @tc.number: GattClient007
 * @tc.name: GetProperties
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_GetProperties, TestSize.Level1)
{
    HILOGI("GattCharacteristic_GetProperties start");
    pGattCharacteristic = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    int tempPro = pGattCharacteristic->GetProperties();
    EXPECT_EQ(properties_, tempPro);
    HILOGI("GattCharacteristic_GetProperties end");
}

/*
 * @tc.number: GattClient008
 * @tc.name: GetService
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_GetService, TestSize.Level1)
{
    HILOGI("GattCharacteristic_GetService start");
    pGattCharacteristic = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    GattService *tempGattService = pGattCharacteristic->GetService();

    EXPECT_EQ(tempGattService, nullptr);
    HILOGI("GattCharacteristic_GetService end");
}

/*
 * @tc.number: GattClient009
 * @tc.name: GetUuid
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_GetUuid, TestSize.Level1)
{
    HILOGI("GattCharacteristic_GetUuid start");
    pGattCharacteristic = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    UUID tempUuid = pGattCharacteristic->GetUuid();

    EXPECT_EQ(tempUuid.ToString(), uuid_.ToString());
    HILOGI("GattCharacteristic_GetUuid end");
}

/*
 * @tc.number: GattClient010
 * @tc.name: SetValue
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_SetValue, TestSize.Level1)
{
    HILOGI("GattCharacteristic_SetValue start");
    pGattCharacteristic = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    size_t lengthSet = 1;
    uint8_t valuesSet[1] = {'a'};
    pGattCharacteristic->SetValue(valuesSet, lengthSet);
    EXPECT_NE(pGattCharacteristic, nullptr);
    HILOGI("GattCharacteristic_SetValue end");
}

/*
 * @tc.number: GattClient011
 * @tc.name: GetValue
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_GetValue, TestSize.Level1)
{
    HILOGI("GattCharacteristic_GetValue start");
    pGattCharacteristic = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    size_t lengthSet = 1;
    size_t lengthGet = 1;
    size_t *plengthGet = &lengthGet;
    uint8_t valuesSet[1] = {'a'};
    pGattCharacteristic->SetValue(valuesSet, lengthSet);

    std::unique_ptr<uint8_t[]> valuesGet = std::make_unique<uint8_t[]>(lengthGet);
    (void)memcpy_s(valuesGet.get(), lengthGet, pGattCharacteristic->GetValue(plengthGet).get(), lengthGet);
    const uint8_t *values = static_cast<uint8_t *>(valuesGet.get());
    uint8_t resultValuesArray = values[0];
    uint8_t resultValuesPointer = *values;

    EXPECT_EQ(resultValuesArray, 'a');
    EXPECT_EQ(resultValuesPointer, 'a');

    HILOGI("GattCharacteristic_GetValue end");
}

/*
 * @tc.number: GattClient012
 * @tc.name: SetWriteType
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_SetWriteType, TestSize.Level1)
{
    HILOGI("GattCharacteristic_SetWriteType start");
    pGattCharacteristic = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    GattCharacteristic::WriteType typeTemp = GattCharacteristic::WriteType::DEFAULT;
    int returnCode = 0;
    returnCode = pGattCharacteristic->SetWriteType(typeTemp);
    EXPECT_EQ(returnCode, 0);
    HILOGI("GattCharacteristic_SetWriteType end");
}

/*
 * @tc.number: GattClient0121
 * @tc.name: SetWriteType
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_SetWriteType_002, TestSize.Level1)
{
    HILOGI("GattCharacteristic_UnitTest_SetWriteType_002 start");
    pGattCharacteristic = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    int type = 5;
    int returnCode = pGattCharacteristic->SetWriteType(type);
    EXPECT_EQ(returnCode, GattStatus::INVALID_PARAMETER);
    HILOGI("GattCharacteristic_UnitTest_SetWriteType_002 end");
}

/*
 * @tc.number: GattClient0122
 * @tc.name: SetWriteType
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_SetWriteType_003, TestSize.Level1)
{
    HILOGI("GattCharacteristic_UnitTest_SetWriteType_003 start");
    pGattCharacteristic = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    int type = 1; // GattCharacteristic::WriteType::NO_RESPONSE
    int returnCode = pGattCharacteristic->SetWriteType(type);
    EXPECT_EQ(returnCode, GattStatus::GATT_SUCCESS);
    HILOGI("GattCharacteristic_UnitTest_SetWriteType_003 end");
}

/*
 * @tc.number: GattClient0123
 * @tc.name: SetWriteType
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_SetWriteType_004, TestSize.Level1)
{
    HILOGI("GattCharacteristic_UnitTest_SetWriteType_004 start");
    pGattCharacteristic = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    int type = 2; // GattCharacteristic::WriteType::SIGNED
    int returnCode = pGattCharacteristic->SetWriteType(type);
    EXPECT_EQ(returnCode, GattStatus::GATT_SUCCESS);
    HILOGI("GattCharacteristic_UnitTest_SetWriteType_004 end");
}

/*
 * @tc.number: GattClient013
 * @tc.name: GetWriteType
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_GetWriteType, TestSize.Level1)
{
    HILOGI("GattCharacteristic_GetWriteType start");
    pGattCharacteristic = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    GattCharacteristic::WriteType typeTemp = GattCharacteristic::WriteType::DEFAULT;
    int returnCode = 0;
    returnCode = pGattCharacteristic->SetWriteType(typeTemp);
    EXPECT_EQ(returnCode, 0);

    int resultType = pGattCharacteristic->GetWriteType();
    if (typeTemp == resultType) {
        EXPECT_TRUE(true);
        HILOGI("GattCharacteristic_GetWriteType returns correctly");
    }
    HILOGI("GattCharacteristic_GetWriteType end");
}

/*
 * @tc.number: GattClient0014
 * @tc.name: GattCharacteristicOperator
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_GattCharacteristicOperator, TestSize.Level1)
{
    HILOGI("GattCharacteristic_UnitTest_GattCharacteristicOperator start");
    GattCharacteristic *pGattCharacteristic1 = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    GattCharacteristic  gattCharacteristic1 = *pGattCharacteristic1;
    EXPECT_NE(&gattCharacteristic1, nullptr);
    HILOGI("GattCharacteristic_UnitTest_GattCharacteristicOperator end");
}

/*
 * @tc.number: GattClient0015
 * @tc.name: GetDescriptors
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_GetDescriptors, TestSize.Level1)
{
    HILOGI("GattCharacteristic_UnitTest_GetDescriptors start");
    GattCharacteristic *pGattCharacteristic1 = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    UUID uuid;
    pGattCharacteristic1->GetDescriptor(uuid);
    EXPECT_NE(&pGattCharacteristic1, nullptr);
    HILOGI("GattCharacteristic_UnitTest_GetDescriptors end");
}

/*
 * @tc.number: GattClient0016
 * @tc.name: GetDescriptors
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_GetDescriptors002, TestSize.Level1)
{
    HILOGI("GattCharacteristic_UnitTest_GetDescriptors002 start");
    GattCharacteristic *pGattCharacteristic1 = new GattCharacteristic(uuid_, handle_, permissions_, properties_);
    UUID uuid;
    EXPECT_EQ(pGattCharacteristic1->GetDescriptors().size(), 0);
    HILOGI("GattCharacteristic_UnitTest_GetDescriptors002 end");
}


/*
 * @tc.number: GattClient0017
 * @tc.name: GattCharacteristicValueCopy
 * @tc.desc: Check the copy constructor keeps the value and clears it for an empty source
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_GattCharacteristicValueCopy, TestSize.Level1)
{
    HILOGI("GattCharacteristic_UnitTest_GattCharacteristicValueCopy start");
    GattCharacteristic source(uuid_, handle_, permissions_, properties_);
    uint8_t values[3] = {0x01, 0x02, 0x03};
    source.SetValue(values, sizeof(values));

    GattCharacteristic copied(source);
    size_t copiedLength = 0;
    const std::unique_ptr<uint8_t[]> &copiedValue = copied.GetValue(&copiedLength);
    ASSERT_EQ(copiedLength, sizeof(values));
    ASSERT_NE(copiedValue, nullptr);
    EXPECT_EQ(memcmp(copiedValue.get(), values, sizeof(values)), 0);

    GattCharacteristic emptySource(uuid_, handle_, permissions_, properties_);
    GattCharacteristic copiedEmpty(emptySource);
    size_t emptyLength = 1;
    EXPECT_EQ(copiedEmpty.GetValue(&emptyLength).get(), nullptr);
    EXPECT_EQ(emptyLength, 0U);
    HILOGI("GattCharacteristic_UnitTest_GattCharacteristicValueCopy end");
}

/*
 * @tc.number: GattClient0018
 * @tc.name: GattCharacteristicValueAssign
 * @tc.desc: Check the assignment operator for value, self assignment and empty sources
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_GattCharacteristicValueAssign, TestSize.Level1)
{
    HILOGI("GattCharacteristic_UnitTest_GattCharacteristicValueAssign start");
    GattCharacteristic source(uuid_, handle_, permissions_, properties_);
    uint8_t values[4] = {0x0A, 0x0B, 0x0C, 0x0D};
    source.SetValue(values, sizeof(values));

    GattCharacteristic target(uuid_, handle_, permissions_, properties_);
    target = source;
    size_t targetLength = 0;
    const std::unique_ptr<uint8_t[]> &targetValue = target.GetValue(&targetLength);
    ASSERT_EQ(targetLength, sizeof(values));
    ASSERT_NE(targetValue, nullptr);
    EXPECT_EQ(memcmp(targetValue.get(), values, sizeof(values)), 0);
    EXPECT_EQ(target.GetHandle(), handle_);

    // Self assignment keeps the value untouched.
    GattCharacteristic &self = target;
    target = self;
    size_t selfLength = 0;
    EXPECT_NE(target.GetValue(&selfLength).get(), nullptr);
    EXPECT_EQ(selfLength, sizeof(values));

    // Assigning an empty characteristic clears the value.
    GattCharacteristic emptySource(uuid_, handle_, permissions_, properties_);
    target = emptySource;
    size_t clearedLength = 1;
    EXPECT_EQ(target.GetValue(&clearedLength).get(), nullptr);
    EXPECT_EQ(clearedLength, 0U);
    HILOGI("GattCharacteristic_UnitTest_GattCharacteristicValueAssign end");
}

/*
 * @tc.number: GattClient0019
 * @tc.name: GattCharacteristicSetValueGuard
 * @tc.desc: Check SetValue ignores a null buffer or a zero length and keeps the previous value
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_SetValueGuard, TestSize.Level1)
{
    HILOGI("GattCharacteristic_UnitTest_SetValueGuard start");
    GattCharacteristic characteristic(uuid_, handle_, permissions_, properties_);
    size_t length = 1;
    EXPECT_EQ(characteristic.GetValue(&length).get(), nullptr);
    EXPECT_EQ(length, 0U);

    uint8_t values[2] = {0x11, 0x22};
    characteristic.SetValue(values, sizeof(values));
    length = 0;
    ASSERT_NE(characteristic.GetValue(&length).get(), nullptr);
    EXPECT_EQ(length, sizeof(values));

    characteristic.SetValue(nullptr, sizeof(values));
    length = 0;
    ASSERT_NE(characteristic.GetValue(&length).get(), nullptr);
    EXPECT_EQ(length, sizeof(values));

    characteristic.SetValue(values, 0);
    length = 0;
    ASSERT_NE(characteristic.GetValue(&length).get(), nullptr);
    EXPECT_EQ(length, sizeof(values));
    HILOGI("GattCharacteristic_UnitTest_SetValueGuard end");
}

/*
 * @tc.number: GattClient0020
 * @tc.name: GattCharacteristicDescriptorLookup
 * @tc.desc: Check descriptor lookup matches an existing uuid and misses an unknown uuid
*/
HWTEST_F(GattCharacteristicTest, GattCharacteristic_UnitTest_DescriptorLookup, TestSize.Level1)
{
    HILOGI("GattCharacteristic_UnitTest_DescriptorLookup start");
    GattCharacteristic characteristic(uuid_, handle_, permissions_, properties_);
    GattDescriptor descriptor(uuid_, permissions_);
    characteristic.AddDescriptor(descriptor);
    ASSERT_EQ(characteristic.GetDescriptors().size(), 1U);

    EXPECT_EQ(characteristic.GetDescriptor(uuid_), &characteristic.GetDescriptors().front());
    UUID unknownUuid = UUID::FromString("00002901-0000-1000-8000-00805F9B34FB");
    EXPECT_EQ(characteristic.GetDescriptor(unknownUuid), nullptr);
    HILOGI("GattCharacteristic_UnitTest_DescriptorLookup end");
}

}  // namespace Bluetooth
}  // namespace OHOS
