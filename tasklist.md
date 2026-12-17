# 本文档为4象限的任务清单，全文书写大白话

## 问题1及解决模板：WCH 官网是前端动态页，直接抓不到静态驱动包且微软更新目录同时存在 CH341SER 和 CH343SER

- [1797485712] 遇到的问题：直接请求沁恒（WCH）官网下载页只能拿到前端单页外壳，拿不到静态直链；另外在 Microsoft Update Catalog 搜索 `USB\VID_1A86&PID_7523` 时，会同时搜出 `wch.cn - Ports - 2.1.2025.7`（实际是 `CH343SER.INF`）和 `wch.cn - Ports - 3.9.2024.9`（实际是 `CH341SER.INF`）。通用解决步骤：直接从 Microsoft Update Catalog 按硬件 ID（`USB\VID_1A86&PID_7523`）和系统版本（Windows 10 AMD64）下载对应的 `.cab` 驱动包，用 `expand.exe` 解包后检查 `.inf` 文件确认是 `CH341SER.INF` 且包含目标硬件 ID，再通过 `Start-Process -Verb RunAs` 提权运行 `pnputil /add-driver <INF> /install` 完成安装并记录日志。

## 问题2及解决模板：iPhone 蓝牙搜不到 ESP32（插在 38P 扩展板上）

- [1797486061] 遇到的问题：ESP32 上电后 iPhone 蓝牙搜不到设备。通用排查步骤：1）先用 115200 波特率读取串口日志，确认板子里当前运行的是什么固件（本次实测板子里是出厂残留的 `ethernet_basic` 网口测试固件，且因找不到以太网芯片每 1 秒崩溃重启，根本没开蓝牙）；2）38P 扩展板只是引脚底板，不含蓝牙芯片，蓝牙必须由 ESP32 烧录对应 BLE 固件开启；3）iPhone 不支持传统经典蓝牙串口（SPP），连接 ESP32 需使用低功耗蓝牙（BLE），且自定义 BLE 设备需在 App Store 安装 **LightBlue** 或 **nRF Connect** 扫描，不能只在 iOS“设置 -> 蓝牙”里找（除非刷的是 BLE HID 键鼠等标准外设固件）。

## 想做：
- 暂无

## 做完：
- [1797485529] 检查电脑已连接的 USB 设备，确认开发板是 CH340 串口芯片（`USB\VID_1A86&PID_7523`），原先因缺驱动报错（`CM_PROB_FAILED_INSTALL`），没有分配 COM 口。
- [1797485610] 确认本机系统为 Windows 10 专业版（Build 19045，64 位），从 Microsoft Update Catalog 下载官方 WHQL 签名的 `wch.cn - Ports - 3.9.2024.9`（`CH341SER.INF`）驱动包并解压到 `drivers/wch_3.9.2024.9/`，顺手清掉了不对应的 `CH343SER` 驱动包。
- [1797485700] 编写提权安装脚本 `install_ch340.ps1`，通过 UAC 提权执行 `pnputil /add-driver ... /install`，驱动成功入库（`oem13.inf`）并绑定到开发板，退出码为 0。
- [1797485712] 验证设备状态恢复正常：`USB-SERIAL CH340 (COM3)`，状态 `OK`（`CM_PROB_NONE`），并把完整安装和验证日志写入 `ch340_driver_install.log`。
- [1797486061] 读取 `COM3`（115200 波特率）实测启动日志并保存到 `esp32_boot_check.log`，查明板子当前刷的是 2019 年的 `ethernet_basic` 固件且持续报错重启，未开启蓝牙广播。
- [1797486120] 向用户说明 iPhone 蓝牙搜不到的 3 个原因（板子无蓝牙固件且在重启、38P 扩展板本身无蓝牙、iOS 需用 BLE + LightBlue/nRF Connect 扫描），用户确认暂不烧录测试固件，后续自行开发。

## 没做：
- [1797486120] 暂不烧录 BLE 测试固件（用户选择后续自行用 Arduino / ESP-IDF 编写程序）。

## 在做：
- 暂无
