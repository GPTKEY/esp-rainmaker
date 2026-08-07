# ESP RainMaker Switch 示例（ESP32-S3 中文说明）

本工程基于 ESP RainMaker Switch 示例，当前已针对 ESP32-S3-WROOM-1-N16R8 开发板完成 BLE Security 2、Assisted Claim、Wi-Fi 配网、RainMaker 云端控制和板载 WS2812 RGB 灯控制验证。

## 当前已验证功能

- ESP32-S3 N16R8 启动正常；
- 16 MB Flash 和 8 MB Octal PSRAM 可用；
- BLE 配网广播可被 RainMaker App 发现；
- Provisioning Security 2 会话建立成功；
- Assisted Claim 成功；
- 手机端可以输入 Wi-Fi 信息并完成配网；
- 设备可以连接 RainMaker MQTT；
- 手机 App 可以控制 Switch；
- 板载 GPIO48 WS2812 可随开关亮灭；
- BOOT 按键可用于本地控制和重置。

## 文档导航

建议按以下顺序阅读：

1. [工程大纲](docs/00_工程大纲.md)
2. [系统架构](docs/01_系统架构.md)
3. [逻辑流程图](docs/02_逻辑流程图.md)
4. [代码快速导读](docs/03_代码快速导读.md)
5. [编译、烧录与验证](docs/04_编译烧录与验证.md)

## 当前硬件配置

| 项目 | 配置 |
|---|---|
| 主控 | ESP32-S3-WROOM-1-N16R8 |
| Flash | 16 MB |
| PSRAM | 8 MB Octal，80 MHz |
| BOOT 按键 | GPIO0 |
| 板载 RGB | WS2812 |
| WS2812 数据引脚 | GPIO48 |
| WS2812 数量 | 1 |
| 配网方式 | BLE |
| 配网安全 | Security 2，SRP6a + AES-GCM |
| Claim | Assisted Claim，RSA |

> 不同开发板的 RGB 引脚可能不同。换用其他开发板时，请先核对原理图和 `CONFIG_WS2812_LED_GPIO`。

## 系统工作方式

```mermaid
flowchart LR
    APP[手机 RainMaker App] <-->|BLE Security 2| DEV[ESP32-S3]
    APP <-->|HTTPS| CLAIM[RainMaker Claim 服务]
    DEV <-->|Wi-Fi / MQTT| CLOUD[RainMaker 云端]
    APP <-->|云端控制| CLOUD
    DEV --> RGB[GPIO48 WS2812]
    BUTTON[GPIO0 BOOT] --> DEV
```

首次添加流程：

```text
扫码
→ BLE 连接
→ Security 2
→ Assisted Claim
→ 输入 Wi-Fi
→ 设备联网
→ MQTT 上线
→ App 控制 Switch
→ RGB 亮灭
```

## 快速构建

在 ESP-IDF 环境中执行：

```powershell
cd G:\Test\ESP32\ESP32_IDF\esp-rainmaker\examples\switch
idf.py set-target esp32s3
idf.py build
idf.py -p COM11 flash monitor
```

串口号不同则替换 `COM11`。

切换过目标芯片或配置异常时：

```powershell
idf.py fullclean
idf.py build
```

需要重新测试首次添加时：

```powershell
idf.py -p COM11 erase-flash
idf.py -p COM11 flash monitor
```

## 关键配置检查

```powershell
Select-String -Path .\sdkconfig -Pattern `
"CONFIG_IDF_TARGET|CONFIG_APP_PROV_SECURITY_VERSION|CONFIG_ESP_RMAKER_ASSISTED_CLAIM|CONFIG_LED_TYPE_|CONFIG_WS2812_LED_GPIO"
```

当前应重点确认：

```text
CONFIG_IDF_TARGET="esp32s3"
CONFIG_APP_PROV_SECURITY_VERSION_2=y
CONFIG_ESP_RMAKER_ASSISTED_CLAIM=y
CONFIG_LED_TYPE_WS2812=y
CONFIG_WS2812_LED_GPIO=48
```

## Switch 行为

### 手机控制

手机 App 修改 `Power` 参数后：

```text
RainMaker 云端
→ MQTT 下发
→ app_main.c/write_cb()
→ app_driver_set_state()
→ WS2812 更新
```

| Switch 状态 | RGB 现象 |
|---|---|
| 开启 | 低亮度绿色 |
| 关闭 | 熄灭 |

### 本地控制

短按 BOOT 按键：

- 翻转 Switch 状态；
- 更新 RGB；
- 将状态报告给 RainMaker；
- App 状态同步更新。

长按 BOOT：

| 时间 | 功能 |
|---|---|
| 超过约 3 秒 | 重置 Wi-Fi 凭据 |
| 超过约 10 秒 | 恢复出厂设置 |

## 主要代码入口

| 文件 | 作用 |
|---|---|
| `main/app_main.c` | 应用入口、设备模型、参数回调、事件处理 |
| `main/app_driver.c` | BOOT 按键、WS2812 和本地状态 |
| `main/app_priv.h` | 应用内部接口 |
| `main/Kconfig.projbuild` | 按键、输出和 RGB 配置 |
| `sdkconfig.defaults.esp32s3` | ESP32-S3 N16R8、Claim 和 Security 2 默认配置 |
| `../common/rmaker_app_network/app_network.c` | 二维码、PoP、Security 2 和配网总入口 |
| `../common/rmaker_app_network/app_wifi_internal.c` | BLE 配网管理器和 Wi-Fi 连接 |

## 预期日志

首次添加时重点观察：

```text
Secured session established!
Assisted Claiming Started.
RainMaker Claim Successful.
Provisioning successful
MQTT Connected.
```

手机控制开关时：

```text
Received write request via : Cloud
Received value = true for Switch - Power
```

## 当前兼容性说明

当前分支暂时禁用了自定义 BLE Manufacturer Data，用于提高部分 Android 手机发现配网设备时的兼容性。

该处理不影响：

- BLE 设备名；
- 128 位配网 Service UUID；
- Security 2；
- PoP；
- Assisted Claim；
- Wi-Fi 配网；
- RainMaker 云端控制。

恢复 Manufacturer Data 前，应进行多手机扫描回归测试。

## 开发版注意事项

当前工程是验证示例，不是完整产品固件。正式发布前至少需要：

- 删除 Wi-Fi 密码明文日志；
- 完善 Wi-Fi 和 MQTT 重连策略；
- 增加 RGB 初始化失败日志；
- 明确真实输出负载和安全策略；
- 固化量产 Claim、Factory NVS 和设备身份流程；
- 配置正式 OTA、固件签名和版本管理；
- 完成多手机、多路由器和弱网测试。
