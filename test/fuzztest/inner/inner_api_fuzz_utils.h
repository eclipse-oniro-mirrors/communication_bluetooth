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

#ifndef TEST_FUZZTEST_INNER_INNER_API_FUZZ_UTILS_H
#define TEST_FUZZTEST_INNER_INNER_API_FUZZ_UTILS_H

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "fuzzer/FuzzedDataProvider.h"
#include "ipc_object_stub.h"
#include "iremote_object.h"

namespace OHOS {
namespace Bluetooth {
namespace Fuzz {

// 受控回复值：让 inner 类走"服务已开启/应用已注册"分支，而不是一进门就返回错误。
constexpr int32_t FUZZ_BT_STATE_ON = 2;          // BluetoothState::STATE_ON
constexpr int32_t FUZZ_BT_STATE_BLE_ON = 5;      // BluetoothState::STATE_BLE_ON
constexpr int32_t FUZZ_APP_ID = 1;
constexpr int32_t FUZZ_MAX_ADV_DATA_LEN = 512;
constexpr size_t FUZZ_REPLY_ZERO_INTS = 64;       // 默认回复 256 字节零，覆盖 Int32/Bool/String/Vector/Parcelable 读取
constexpr size_t FUZZ_ADDRESS_LEN = 17;
constexpr size_t FUZZ_UUID16_LEN = 4;
constexpr size_t FUZZ_UUID32_LEN = 8;
constexpr size_t FUZZ_UUID128_LEN = 32;
constexpr uint32_t FUZZ_MAX_BYTES_LEN = 512;
constexpr int32_t FUZZ_HANDLE_MAX = 0xFFFF;

enum FuzzRemoteKind : uint8_t {
    REMOTE_GENERIC = 0,
    REMOTE_HOST,
    REMOTE_GATT_CLIENT,
    REMOTE_GATT_SERVER,
    REMOTE_BLE_CENTRAL,
    REMOTE_BLE_ADVERTISER,
};

/**
 * @brief 假的蓝牙服务端 IPC 对象：被真实 Proxy 类包住后回复受控数据。
 *
 * IsProxyObject() 返回 true，iface_cast 会走 BrokerRegistration 的 proxy 分支，
 * 由 BluetoothHostProxy 等真实 Proxy 持有本对象；Proxy 的 SendRequest 最终落到
 * OnRemoteRequest，按接口 code 写回复。
 */
class FuzzRemoteObject : public IPCObjectStub {
public:
    explicit FuzzRemoteObject(const std::u16string &descriptor, FuzzRemoteKind kind = REMOTE_GENERIC);
    ~FuzzRemoteObject() override = default;

    bool IsProxyObject() const override;
    int OnRemoteRequest(uint32_t code, MessageParcel &data, MessageParcel &reply, MessageOption &option) override;

    void SetBtState(int32_t state);
    void AddProfileRemote(const std::string &name, const sptr<IRemoteObject> &remote);
    void TriggerGattCallback(uint32_t code, MessageParcel &data);

private:
    int ReplyHost(uint32_t code, MessageParcel &data, MessageParcel &reply);
    int ReplyGattClient(uint32_t code, MessageParcel &data, MessageParcel &reply);
    int ReplyGattServer(uint32_t code, MessageParcel &reply);
    int ReplyBleCentral(uint32_t code, MessageParcel &reply);
    int ReplyBleAdvertiser(uint32_t code, MessageParcel &reply);
    int ReplyDefault(MessageParcel &reply);
    sptr<IRemoteObject> FindProfileRemote(MessageParcel &data);

    FuzzRemoteKind kind_ = REMOTE_GENERIC;
    int32_t btState_ = FUZZ_BT_STATE_ON;
    std::map<std::string, sptr<IRemoteObject>> profileRemotes_;
    sptr<IRemoteObject> gattClientCallback_;
};

/** @brief 创建并注入全部假服务对象；首次调用时注册 Proxy 创建器。可重复调用。 */
void SeedFakeRemotes();

/** @brief 清理单例里的远端缓存并重新注入基础假对象，避免跨输入污染。 */
void ResetFakeRemotes();

/** @brief 设置 Host 假对象返回的蓝牙状态（STATE_ON/STATE_BLE_ON）。 */
void SetFakeBtState(int32_t state);

/** @brief 通过已注册的 GATT client 回调，把连接状态改成 CONNECTED。 */
void TriggerGattClientConnected();

/** @brief 通过已注册的 GATT client 回调，通知服务发现完成。 */
void TriggerGattClientServicesDiscovered();

/** @brief 从 fuzz 输入取一个蓝牙地址：合法/空/畸形/超长四种形态。 */
std::string ConsumeAddress(FuzzedDataProvider &provider);

/** @brief 从 fuzz 输入取 UUID 字符串：16/32/128 位与非法串。 */
std::string ConsumeUuidString(FuzzedDataProvider &provider);

/** @brief 从 fuzz 输入取边界整数：0/1/0xFFFF/越界。 */
int32_t ConsumeBoundaryInt(FuzzedDataProvider &provider, int32_t maxValue);

/** @brief 记录一次的标量返回值，避免驱动丢弃返回值（G.FUU.01）。 */
void UseResult(int64_t value);

/** @brief 从 fuzz 输入取字节序列，长度受限。 */
std::vector<uint8_t> ConsumeBytes(FuzzedDataProvider &provider);

} // namespace Fuzz
} // namespace Bluetooth
} // namespace OHOS

#endif // TEST_FUZZTEST_INNER_INNER_API_FUZZ_UTILS_H
