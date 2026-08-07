# 01_20260731 BLE 配网 Security 2 修复记录

## 01. 问题现象

ESP32-S3 运行 `examples/switch` 后，手机 ESP RainMaker App 可以扫描到 `PROV_xxxxxx` BLE 设备，但点击连接并输入串口打印的 PoP 后仍无法建立连接。

## 02. 根因

ESP32-S3 专用默认配置中强制启用了：

```ini
CONFIG_APP_PROV_SECURITY_VERSION_1=y
```

当前 ESP RainMaker 手机 App 默认使用 Provisioning Security 2。两端安全协议版本不一致时，即使 BLE 广播正常、设备名称正确、PoP 字符串正确，Protocomm 安全会话仍无法建立。

## 03. 修改目标

- ESP32-S3 固件默认改用 Provisioning Security 2。
- 明确关闭 Security 1，避免后续重新生成配置时产生歧义。
- 不修改 RainMaker 节点、设备、Claim、Wi-Fi 或业务控制架构。

## 04. 修改文件

### 04.01 `examples/switch/sdkconfig.defaults.esp32s3`

修改为：

```ini
# CONFIG_APP_PROV_SECURITY_VERSION_1 is not set
CONFIG_APP_PROV_SECURITY_VERSION_2=y
```

## 05. 接口与行为边界

- BLE 传输方式保持不变。
- PoP 仍由 `app_network_start(POP_TYPE_RANDOM)` 生成并从串口/二维码提供。
- Security 2 使用 SRP6a 安全握手和 AES-GCM 数据保护。
- 本次不修改二维码生成函数；Security 2 生效后，现有代码会自动在二维码中加入 `username` 字段。

## 06. 本地配置注意事项

`examples/switch/sdkconfig.defaults.esp32s3` 只用于生成默认配置。若本地已经存在旧的 `sdkconfig`，旧值可能继续生效。

本地重新生成前应检查：

```powershell
Select-String -Path sdkconfig -Pattern "APP_PROV_SECURITY_VERSION"
```

预期结果：

```ini
# CONFIG_APP_PROV_SECURITY_VERSION_1 is not set
CONFIG_APP_PROV_SECURITY_VERSION_2=y
```

若仍为 Security 1，应删除旧 `sdkconfig`/`sdkconfig.old` 后重新执行：

```powershell
idf.py fullclean
Remove-Item sdkconfig -ErrorAction SilentlyContinue
Remove-Item sdkconfig.old -ErrorAction SilentlyContinue
idf.py set-target esp32s3
idf.py build
```

## 07. 测试方法

1. 重新编译并烧录 ESP32-S3。
2. 启动后读取本次串口打印的设备名和 PoP。
3. 手机 App 扫描对应 `PROV_xxxxxx` 设备并输入本次 PoP。
4. 串口应出现安全会话建立日志，例如：

```text
Secured session established!
```

5. 随后应能继续收到 Wi-Fi 凭据，并出现：

```text
Received Wi-Fi credentials
Provisioning successful
Connected with IP Address: ...
```

## 08. 风险与回滚

### 风险

- 若手机 App 版本过旧且仅支持 Security 1，可能仍无法连接。待确认资料：手机 App 版本和其 Provisioning 库版本。
- 若本地旧 `sdkconfig` 未重新生成，本次默认配置修改不会实际进入固件。

### 回滚

将 `examples/switch/sdkconfig.defaults.esp32s3` 恢复为：

```ini
CONFIG_APP_PROV_SECURITY_VERSION_1=y
```

但不建议在当前官方 App 默认 Security 2 的情况下回滚。
