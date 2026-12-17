# 本文档为4象限的任务清单，全文书写大白话

## 问题1及解决模板：WCH 官网是前端动态页，直接抓不到静态驱动包且微软更新目录同时存在 CH341SER 和 CH343SER

- [1797485712] 遇到的问题：直接请求沁恒（WCH）官网下载页只能拿到前端单页外壳，拿不到静态直链；另外在 Microsoft Update Catalog 搜索 `USB\VID_1A86&PID_7523` 时，会同时搜出 `wch.cn - Ports - 2.1.2025.7`（实际是 `CH343SER.INF`）和 `wch.cn - Ports - 3.9.2024.9`（实际是 `CH341SER.INF`）。通用解决步骤：直接从 Microsoft Update Catalog 按硬件 ID（`USB\VID_1A86&PID_7523`）和系统版本（Windows 10 AMD64）下载对应的 `.cab` 驱动包，用 `expand.exe` 解包后检查 `.inf` 文件确认是 `CH341SER.INF` 且包含目标硬件 ID，再通过 `Start-Process -Verb RunAs` 提权运行 `pnputil /add-driver <INF> /install` 完成安装并记录日志。

## 问题2及解决模板：iPhone 蓝牙搜不到 ESP32（插在 38P 扩展板上）

- [1797486061] 遇到的问题：ESP32 上电后 iPhone 蓝牙搜不到设备。通用排查步骤：1）先用 115200 波特率读取串口日志，确认板子里当前运行的是什么固件（本次实测板子里是出厂残留的 `ethernet_basic` 网口测试固件，且因找不到以太网芯片每 1 秒崩溃重启，根本没开蓝牙）；2）38P 扩展板只是引脚底板，不含蓝牙芯片，蓝牙必须由 ESP32 烧录对应 BLE 固件开启；3）iPhone 不支持传统经典蓝牙串口（SPP），连接 ESP32 需使用低功耗蓝牙（BLE）；如果是标准 BLE HID 外设（如键盘/键鼠，Appearance 设为 `0x03C1`），会在 iPhone“设置 → 蓝牙”里直接出现，鼠标指针需开启“辅助触控（AssistiveTouch）”。

## 问题3及解决模板：GitHub Actions 中 arduino-cli v1 解析用户库路径为 null

- [1797486780] 遇到的问题：在 GitHub Actions 里用 `arduino-cli config dump --format json | jq -r '.directories.user'` 拿到 `null`，导致 `git clone` 进了错误目录，编译报错找不到 `BleCompositeHID.h`。通用解决步骤：直接把第三方源码库克隆到工作区子目录（如 `libs/ESP32-BLE-CompositeHID`），并在 `arduino-cli compile` 命令里显式传 `--library libs/ESP32-BLE-CompositeHID`，同时用 `actions/cache@v4` 缓存 `~/.arduino15`。

## 问题4及解决模板：38P ESP32 烧录报错 Wrong boot mode detected (0x13)

- [1797487315] 遇到的问题：直接运行 `esptool` 默认自动复位烧录时，板子返回 `Wrong boot mode detected (0x13)! The chip needs to be in download mode.`。通用解决步骤：手动让板子进下载模式（按住 `BOOT` 不放 → 短按一下 `EN` 松开 → 再松开 `BOOT`），然后用 `esptool --before no-reset --after hard-reset write-flash --erase-all ...` 在单次连接内完成擦除与烧录。

## 问题5及解决模板：iPhone 取消配对（unpair）后搜不到 ESP32

- [1797496251] 遇到的问题：iPhone 里点“忽略此设备”后，ESP32 还留着旧的配对记录（存在闪存里），导致 iPhone 搜不到或连不上。通用解决步骤：固件里加 unpair 串口命令（调用 NimBLEDevice::deleteAllBonds() 后重启），之后运行 .\send_cmd.ps1 unpair 清掉配对；iPhone 端同时关再开蓝牙，再到“设置 → 蓝牙”重新配对。改固件走 GitHub CI 编译，用 gh run download 取产物（gh 不在 PATH 时用 C:\Program Files\GitHub CLI\gh.exe），再手动进下载模式用 esptool 烧录。

## 想做：
- 暂无

## 做完：
- [1797485529] 检查电脑已连接的 USB 设备，确认开发板是 CH340 串口芯片（`USB\VID_1A86&PID_7523`），原先因缺驱动报错（`CM_PROB_FAILED_INSTALL`），没有分配 COM 口。
- [1797485610] 确认本机系统为 Windows 10 专业版（Build 19045，64 位），从 Microsoft Update Catalog 下载官方 WHQL 签名的 `wch.cn - Ports - 3.9.2024.9`（`CH341SER.INF`）驱动包并解压到 `drivers/wch_3.9.2024.9/`，顺手清掉了不对应的 `CH343SER` 驱动包。
- [1797485700] 编写提权安装脚本 `install_ch340.ps1`，通过 UAC 提权执行 `pnputil /add-driver ... /install`，驱动成功入库（`oem13.inf`）并绑定到开发板，退出码为 0。
- [1797485712] 验证设备状态恢复正常：`USB-SERIAL CH340 (COM3)`，状态 `OK`（`CM_PROB_NONE`），并把完整安装和验证日志写入 `ch340_driver_install.log`。
- [1797486061] 读取 `COM3`（115200 波特率）实测启动日志并保存到 `esp32_boot_check.log`，查明板子当前刷的是 2019 年的 `ethernet_basic` 固件且持续报错重启，未开启蓝牙广播。
- [1797486400] 在 GitHub 检索开源 ESP32 BLE 键鼠方案，选定活跃维护且 MIT 协议的 `Mystfit/ESP32-BLE-CompositeHID` + `h2zero/NimBLE-Arduino` + `tomstewart89/Callback`，编写串口控制的 BLE 键鼠二合一固件 `esp32_ble_km/esp32_ble_km.ino`、串口发送脚本 `send_cmd.ps1` 与 GitHub Actions 远端编译配置 `.github/workflows/build.yml`。
- [1797486780] 创建私有仓库 `f1515x/esp32-ble-km` 并推送代码，修复 CI 库路径后在远端编译通过（Run `49987253660`），未执行任何本地编译。
- [1797487100] 下载独立版 Windows `esptool v5.7.0` 和 CI 编译产物 `.bin` 到本地，引导用户手动进入下载模式后通过 `COM3` 完成全片擦除与烧录（退出码 0，哈希校验通过），完整日志写入 `flash_ble_km.log`。
- [1797487315] 通过 `send_cmd.ps1 status` 验证板子已正常启动并开启蓝牙广播（返回 `STATUS: ADVERTISING`，蓝牙名 `ESP32-KM`）。

- [1797496251] 给固件加 unpair 串口命令（提交 7169d1a），CI 编译通过（Run 50009156829），下载产物并全片擦除烧录（哈希校验通过），unpair 实测返回 OK 并重启重新广播。
- [1797496251] 用户确认 iPhone 已能搜到并连上 ESP32-KM。未执行任何本地编译。

## 没做：
- 暂无

## 在做：
- 暂无
