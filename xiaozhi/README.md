# 🎙️ 小智（XiaoZhi）语音控制方案

基于开源项目 [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32)（MIT 协议）二次开发：
**离线唤醒词 + 实时语音对话 + MCP 控制桌面宠物**。

> 本目录只包含二次开发的改动文件，完整工程请从官方仓库获取。

## 方案说明

本仓库包含**两套可选的 ESP32 固件**（二选一烧录，共享同一套 STM32 单字节协议）：

| 方案 | 目录 | 特点 |
|---|---|---|
| **Arduino 网页控制** | `../esp32/` | HTTP 网页按钮 + DeepSeek 文本 AI |
| **小智语音控制**（本目录） | 小智工程二次开发 | 离线唤醒词 + 实时对话 + MCP 语音控制宠物 |

## 改动文件（相对于官方 bread-compact-wifi 板型）

| 文件 | 改动内容 |
|---|---|
| `dog_controller.h` | **新增**：桌面宠物控制器。UART 驱动（GPIO12/13, 9600）+ 22 条动作映射表 + 两个 MCP 工具 |
| `config.h` | 板型引脚配置：OLED 改 GPIO8/9、新增机械狗 UART 定义（GPIO12 TX / GPIO13 RX / 9600） |
| `compact_wifi_board.cc` | `InitializeTools()` 中实例化 `DogController`，注册 MCP 工具 |

对应官方工程放置位置：
```
main/boards/common/dog_controller.h          ← 新增
main/boards/bread-compact-wifi/config.h      ← 覆盖
main/boards/bread-compact-wifi/compact_wifi_board.cc  ← 覆盖
```

## MCP 工具（AI 通过对话调用）

| 工具 | 功能 |
|---|---|
| `self.dog.do_action(action)` | 执行宠物动作（22 种，参数如 "walk"、"tail"、"greet"） |
| `self.dog.get_feedback()` | 查询 STM32 是否确认收到并执行了指令（回传字节） |

## 接线（ESP32-S3-N16R8 最小系统板）

| 外设 | 引脚 |
|---|---|
| INMP441 麦克风 | WS=GPIO4、SCK=GPIO5、DIN=GPIO6（VDD=3.3V） |
| MAX98357A 功放 | DOUT=GPIO7、BCLK=GPIO15、LRCK=GPIO16（VIN=5V） |
| OLED（SSD1306 128x64） | SDA=GPIO9、SCL=GPIO8 |
| 按钮 | GPIO0（BOOT） |
| **机械狗 UART** | **GPIO12(TX) → STM32 PA10(RX)**，GPIO13(RX) ← PA9(TX)，GND 共地 |

⚠️ 机械狗 UART 波特率 **9600 8N1**，指令协议见主 README（0x29~0x50，单字节）。

## 使用步骤

1. 获取官方工程：`git clone https://github.com/78/xiaozhi-esp32.git`
2. 按上表放置 3 个改动文件
3. 要求 **ESP-IDF ≥ 6.0**，目标芯片 **esp32s3**（menuconfig 选择板型 `bread-compact-wifi`）
4. 编译烧录，用小智 App 配网绑定
5. 对话示例："让小狗打个招呼"、"让小狗向前走两步然后摇尾巴"、"查一下狗狗收到指令了吗"

## STM32 端配套改动

`../HardWare/BlueTooth.c` 的 USART1 中断增加了**回传确认**（收到指令字节后原样回传），使串口从单向变双向，`get_feedback` 工具因此可用。
