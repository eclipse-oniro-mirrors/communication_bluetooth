# 蓝牙单测 Mock 夹具（S0）

> 目标：在**只有手机、不能接真实外设**的条件下，用 mock 覆盖"对端产品"分支。
> 约束：只替换**外部依赖**（协议栈 vtable、profile 接口、HDI 表、系统服务），
> 被测类必须真对象、跑插桩库（R-24）。本目录只允许出现在 `test/unittest/**`。

## 1. 为什么需要它

`services/bluetooth` 与协议栈之间是**函数指针表 + 抽象接口**：

| 接缝 | 形态 | 产品入口 |
|---|---|---|
| 协议栈总入口 | `bt_interface_t` vtable | `AdapterManager::GetInstance()->getBluetoothInterface()` |
| profile 接口 | headset/a2dp/avrcp/gatt/sock/pan/hid | `bt_interface_t::get_profile_interface(profileId)` |
| HDI/vendor | `bthwif_interface_t` | `BluetoothHwInterface::GetInstance()->GetBtHwInterface()` |

测试把假表装进去，产品代码照常执行；产品注册的回调被 fake 捕获，测试再用它模拟
"对端事件"（连接/断开/通话状态/扫描结果……），等价于真实外设。

## 2. 快速开始

```cpp
#include "fake_bt_interface.h"
#include "fake_profile_a2dp.h"

using namespace OHOS::Bluetooth;
using namespace OHOS::Bluetooth::Test;

TEST_F(MyTest, DrivePeerConnection)
{
    FakeBtInterface stack;
    FakeA2dpSourceInterface a2dp;
    stack.SetProfileInterface(BT_PROFILE_ADVANCED_AUDIO_ID, a2dp.Get());
    stack.Install();                       // 必须 Install，thunk 才会认领

    RawAddress remoteAddr {};              // 00:00:00:00:00:00
    btav_source_callbacks_t callbacks {};
    callbacks.size = sizeof(btav_source_callbacks_t);
    a2dp.Get()->init(&callbacks, 1, {}, {});

    a2dp.FireConnectionState(remoteAddr, BTAV_CONNECTION_STATE_CONNECTED);
}

// TearDown 里务必还原，避免污染后续用例
void MyTest::TearDown()
{
    fake_.Uninstall();
}
```

## 3. 已提供

| 文件 | 作用 |
|---|---|
| `fake_bt_interface.h/.cpp` | `bt_interface_t` 假 vtable：**全部 52 个槽位**都有安全默认实现（返回 SUCCESS/false/nullptr，不崩）；`init/enable/disable/get_profile_interface/set_os_callouts` 可配置并有调用计数；捕获 `init` 回调；`Install()/Uninstall()` 直连 `AdapterManager::setBluetoothInterface`，Uninstall 只在仍持有槽位时清理 |
| `fake_hwif_interface.h` | `bthwif_interface_t` 工厂：自动设置 `size`、绑定 `Init`（返回 SUCCESS 并计数）；`Install()` 走测试专用 `SetBtHwInterface` |
| `fake_profile_a2dp.h` | `btav_source_interface_t`（7/7 槽位）与 `btav_sink_interface_t`（7/7，含 `set_audio_focus_state/set_audio_track_gain`）假表：捕获 callbacks、可配置返回值、`FireConnectionState/FireAudioState` 驱动对端事件 |
| `fake_profile_headset.h` | HFP AG `::bluetooth::headset::Interface` 假实现（22 个方法）：`Init` 捕获 `Callbacks*`、返回值可配置 |
| `fake_profile_hfp_client.h` | `bthf_client_interface_t` 假表（18 槽位）：`init` 捕获 callbacks |
| `fake_profile_avrcp_tg.h` / `fake_profile_avrcp_ct.h` | `btrc_interface_t`（21 槽位）/ `btrc_ctrl_interface_t`（16 槽位）假表：`init` 捕获 callbacks |
| `fake_profile_gatt_client.h` / `fake_profile_gatt_server.h` | `btgatt_client_interface_t`（25 槽位）/ `btgatt_server_interface_t`（11 槽位）假表 |
| `fake_profile_hid_host.h` / `fake_profile_hid_device.h` | `bthh_interface_t`（13 槽位）/ `bthd_interface_t`（9 槽位）假表：`init` 捕获 callbacks |
| `fake_profile_pan.h` | `btpan_interface_t`（6 槽位）假表：`init` 捕获 callbacks |
| `fake_profile_sock.h` / `fake_profile_sdp.h` | `btsock_interface_t`（3 槽位）/ `btsdp_interface_t`（5 槽位）假表 |

已存在可复用的 profile mock（不要重复实现）：

- `test/unittest/hfp/mock/hfp_ag_interface_mock.h`（headset gmock）
- `test/unittest/a2dp_snk/mock/native_a2dp_interface_mock.h` 等
- `test/unittest/gatt/service/btgatt_interface.cpp`（`btgatt_client_interface_t` 假表）

## 4. 规则

1. **先 `Install()` 再使用**：未安装时 thunk 一律返回失败、不捕获回调。
2. **一个进程同时只装一个 `FakeBtInterface`**（C thunk 通过进程级指针找实例）；用例结束必须 `Uninstall()`，并在 `SetUp` 里 `Reset()`。
3. **A2DP fake 同一角色同时只保活一个实例**；可用 `IsActive()` 断言归属。
4. **只 fake 外部依赖**：不要用 fake 替换 `AdapterManager`/被测 service 本身。
5. **回调驱动**：优先"捕获产品注册的回调 → 主动触发"，而不是直接调产品内部函数。
6. **可观测**：每个用例至少断言一个产品侧结果（状态、计数、返回值），不要只断言 fake 被调用。
7. **保真**：fake 只能产生产品真实可能遇到的状态组合；红蓝检查会核对。

## 5. 在其它测试目标里复用

`test/unittest/common/BUILD.gn` 导出了 `mock_harness_public_config`
（可见范围 `//foundation/communication/bluetooth/test/unittest/*`），
下游 target 只需：

```gn
configs += [ "//foundation/communication/bluetooth/test/unittest/common:mock_harness_public_config" ]
deps += [ "$PART_DIR/service:btservice_static",
          "//foundation/communication/bluetooth/frameworks/inner:btframework" ]
sources += [ "../common/mock/fake_bt_interface.cpp" ]
```

（`sources` 也可改为把 `fake_bt_interface.cpp` 编入一个共享静态库，后续批次可统一收口。）

## 6. 扩展方式（按批次增量补）

新增一个 profile fake 的步骤：

1. 在 `test/unittest/common/mock/` 新建 `fake_profile_xxx.h`；
2. 定义与产品接口**同名同签名**的函数指针/虚函数，默认返回 `BT_STATUS_SUCCESS`；
3. 在 `init()` 里保存 callbacks，暴露 `FireXxx()` 辅助函数与 `IsActive()`；
4. 用 `FakeBtInterface::SetProfileInterface(<profile id>, fake.Get())` 接入；
5. 在对应批次的 BUILD 目标里加 sources（或复用共享静态库）。

## 7. 冒烟用例（`btfw_mock_harness_smoke_test`）

- Install 后 `AdapterManager::getBluetoothInterface()` 读到 fake；
- profile id 分发正确、未知 id 返回 nullptr；
- init 捕获产品 callbacks、cleanup 清空；
- enable/disable 返回值可配置；
- **Uninstall 不会清掉别的 fake 的注入**；
- **全部 vtable 槽位有安全默认**（未定制槽位可调用且不崩）；
- `AdapterStateChangedCb` 在 fake 安装时执行不崩；
- **产品通过 `InitBtHwInterface` 真实调用 fake 的 `Init`**（计数=1）；
- A2DP source init 捕获、`FireConnectionState` 触发回调、sink 返回值可配置。
