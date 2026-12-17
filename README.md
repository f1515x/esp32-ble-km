# ESP32 BLE 键鼠外设（ESP32-KM）

基于以下开源项目实现（通过 GitHub Actions 远端编译固件，本地仅使用 `esptool` 烧录）：

- [Mystfit/ESP32-BLE-CompositeHID](https://github.com/Mystfit/ESP32-BLE-CompositeHID)（MIT）
- [h2zero/NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino)（Apache-2.0）
- [tomstewart89/Callback](https://github.com/tomstewart89/Callback)（MIT）

## 苹果手机（iPhone）配对步骤

1. 给 ESP32 上电（USB 接电脑即可）。
2. 打开 iPhone **设置 → 蓝牙**，搜索并点击 **`ESP32-KM`** 完成配对。
3. 如需在 iPhone 上看到鼠标指针并点击，请打开 **设置 → 辅助功能 → 触控 → 辅助触控（AssistiveTouch）**。

## 电脑串口控制指令（COM3，115200 波特率）

可使用本目录脚本 `.\send_cmd.ps1 "<指令>"` 或任意串口助手发送：

- `status`：查看蓝牙是否已连接
- `type hello world`：输入英文/数字/符号
- `enter` / `bs` / `tab` / `esc` / `space`：功能键
- `vol+` / `vol-` / `play`：音量与播放控制
- `move 80 0`：相对移动鼠标（dx dy）
- `scroll -3`：滚轮滚动
- `click` / `rclick`：鼠标左键 / 右键点击
- `help`：显示全部指令
