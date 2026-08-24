# 🐶 桌面宠物机器人（AI 智能控制）

**Smart Desktop Pet Robot** —— ESP32（AI 大脑）+ STM32F103（四足执行）双 MCU 协作的桌面宠物机器人，支持手机网页实时控制与 DeepSeek AI 自然语言控制。

## 项目简介

本项目是一个四足桌面宠物机器人，由两个 MCU 分工协作：

- **ESP32（大脑）**：WiFi 联网、网页服务器、DeepSeek AI 理解、串口指令下发
- **STM32F103（身体）**：舵机动作、表情 OLED、灯光、电量检测，运行 FreeRTOS

两者通过串口通信（9600，单字节指令协议）协作，手机浏览器打开网页即可控制宠物做出趴下、前进、摇尾巴、打招呼等 21 种动作，或直接用自然语言指挥 AI 执行组合动作。

## 功能特性

- 🌐 **HTTP 网页控制**：手机浏览器访问 `http://<ESP32_IP>`，21 个动作按钮即时响应
- 🤖 **AI 自然语言控制**：接入 DeepSeek API，理解复杂组合指令（"向前走两步，然后摇尾巴"）
- 🦾 **四足动作系统**：STM32 FreeRTOS 双任务（显示任务 + 动作任务），21 种动作
- 📡 **状态显示**：ESP32 OLED 显示 IP / RSSI / 时间；宠物 OLED 显示表情 / 电量
- 🎤 **（开发中）本地语音控制**：INMP441 麦克风 + MAX98357A 功放，离线拾音 + 云端识别

## 系统架构

```
┌─────────────────────────────────────────────────────┐
│                 手机 / 电脑浏览器                      │
│              http://<ESP32_IP> (80端口)               │
└────────────────────────┬────────────────────────────┘
                         │ HTTP (按钮 / AI 文本)
                         ▼
┌─────────────────────────────────────────────────────┐
│              ESP32（大脑） esp32/                     │
│  ┌──────────┐ ┌──────────┐ ┌──────────────────────┐ │
│  │ WiFi/HTTP│ │  OLED    │ │ DeepSeek AI 理解      │ │
│  └──────────┘ └──────────┘ └──────────────────────┘ │
│  ┌──────────────────────────────────────────────┐   │
│  │ 串口指令映射：动作名 → 单字节 (0x29~0x50)        │   │
│  └──────────────────────────────────────────────┘   │
└────────────────────────┬────────────────────────────┘
                         │ UART 9600 单字节指令
                         ▼
┌─────────────────────────────────────────────────────┐
│       STM32F103C8（身体） 根目录 Keil 工程           │
│  ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌────────┐ │
│  │ 舵机动作  │ │ 表情 OLED│ │  灯光    │ │ 电量检测│ │
│  └──────────┘ └──────────┘ └──────────┘ └────────┘ │
└─────────────────────────────────────────────────────┘
```

## 目录结构

```
robot_dog/
├── esp32/                    ESP32 控制端（Arduino 工程）
│   ├── wifi.ino              主程序：网页服务器 / AI 控制 / 指令映射
│   ├── src/                  模块化（wifi/oled/ntp/button/uart）
│   ├── web/web_page.h        网页前端（动作按钮 + AI 文本输入）
│   ├── secrets.h             WiFi 密码 + API Key（已 gitignore，需自行创建）
│   └── libraries/            第三方库（Adafruit / ESPAsyncWebServer 等）
├── User/                     STM32 主程序（main.c 等）
├── HardWare/                 外设驱动（Servo / OLED / BlueTooth / 电量等）
├── FreeRTOS/                 FreeRTOS 内核（双任务调度）
├── Library/                  标准外设库
├── Start/                    启动文件
├── Project.uvprojx           Keil 工程（STM32 端）
└── README.md
```

## 硬件清单

| 器件 | 型号/规格 | 角色 |
|---|---|---|
| ESP32 最小系统板 | 经典 ESP32 | 大脑：WiFi / 网页 / AI |
| STM32 最小系统板 | STM32F103C8T6 | 身体：四足动作执行 |
| 舵机 × 多个 | SG90 类 | 四足动作 |
| OLED | 128x64 I2C × 2 | 宠物表情 + ESP32 状态 |
| 离线语音模块 | USART1 外设 | 已被 ESP32 替换 |

## 接线（ESP32 ↔ STM32）

```
ESP32 GPIO7 (TX) ──→ STM32 PA10 (USART1_RX)   ← 原离线语音模块位置
GND ──────────────── GND                        （必须共地）
```

- 波特率 **9600**，单字节 ASCII 指令 `0x29`~`0x50`
- 接上后 **STM32 端无需任何修改**（ESP32 直接复用语音模块的 USART1 协议）

## 指令协议

| 动作名 | 字节 | 动作名 | 字节 |
|---|---|---|---|
| relax 放松趴下 | 0x29 | tail 摇尾巴 | 0x40 |
| squat 蹲下 | 0x30 | jump_f 向前跳 | 0x41 |
| stand 直立 | 0x31 | jump_b 向后跳 | 0x42 |
| lie 趴下 | 0x32 | greet 打招呼 | 0x43 |
| walk 前进 | 0x33 | light_on 开灯 | 0x44 |
| back 后退 | 0x34 | light_off 关灯 | 0x45 |
| left 左转 | 0x35 | breath_on 呼吸灯开 | 0x46 |
| right 右转 | 0x36 | breath_off 呼吸灯关 | 0x47 |
| waggle 摇摆 | 0x37 | stretch 伸懒腰 | 0x48 |
| speed_up 移动加速 | 0x38 | leg_stretch 拉伸腿 | 0x49 |
| swing_up 摇摆加速 | 0x39 | battery 显示电量 | 0x50 |

## 编译烧录

### STM32 端（Keil MDK）
1. 打开根目录 `Project.uvprojx`
2. 编译下载到 STM32F103C8T6（需先配置芯片型号）

### ESP32 端（Arduino IDE）
1. 安装 ESP32 开发板支持（core 3.x）
2. 工程内 `esp32/libraries/` 已包含所需库（ESPAsyncWebServer 3.x fork / Async_TCP / ArduinoJson 7 / Adafruit）
3. 复制 `esp32/secrets.h.example` 为 `esp32/secrets.h`，填入 WiFi 密码与 DeepSeek API Key
4. 打开 `esp32/wifi.ino` 编译烧录
5. 手机浏览器访问 `http://<ESP32_IP>` 控制

> ⚠️ `esp32/secrets.h`、`certs.h` 已加入 .gitignore，请勿提交任何密钥到仓库。

## 技术栈

ESP32 Arduino · ESPAsyncWebServer · DeepSeek API · STM32 FreeRTOS · 串口协议 · I2S（开发中）

## 后续计划

- [ ] INMP441 麦克风 + MAX98357A 功放（本地语音控制，硬件已采购）
- [ ] STM32 回传状态（USART1 双向通信）
- [ ] TTS 语音反馈
