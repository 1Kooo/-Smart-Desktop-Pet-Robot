# 🐶 桌面宠物机器人（AI 智能控制）

**Smart Desktop Pet Robot** —— ESP32（AI 大脑）+ STM32F103（四足执行）双 MCU 协作的桌面宠物。支持 **网页控制** 与 **实时语音对话控制** 两套方案。

## 功能

- 🎙️ **实时语音对话**：离线唤醒词 + 流式识别（基于小智 XiaoZhi 二次开发），说"让小狗打个招呼"它就动
- 🌐 **网页控制**：手机访问 `http://<ESP32_IP>`，21 个动作按钮即时响应
- 🤖 **AI 理解**：DeepSeek 大模型理解自然语言，支持组合动作（"向前走两步，然后摇尾巴"）
- 🦾 **四足动作**：STM32 FreeRTOS，21 种动作 + 双向串口回传确认

## 两套 ESP32 固件（二选一烧录）

| 方案 | 入口 | 特点 |
|---|---|---|
| **语音控制**（小智二次开发） | [xiaozhi/](xiaozhi/) | 唤醒词 + 实时对话 + MCP 控制，体验最完整 |
| **网页控制**（Arduino） | [esp32/](esp32/) | HTTP 按钮 + DeepSeek 文本 AI，简单轻量 |

两套固件共享同一套 STM32 单字节指令协议，STM32 端零改动。

## 架构

```
[ 语音方案 ] 用户说话 → 小智(ESP32-S3) → DeepSeek → MCP do_action → UART 单字节
[ 网页方案 ] 手机浏览器 → ESP32(Arduino) → DeepSeek → UART 单字节
                                        │ 9600 8N1, 0x29~0x50
                                        ▼
                          STM32F103（舵机/表情/灯光/电量 + 回传确认）
```

## 接线

```
小智方案：ESP32 GPIO12(TX) → STM32 PA10 (USART1_RX)，GPIO13 ← PA9，GND 共地
网页方案：ESP32 GPIO7(TX)  → STM32 PA10 (USART1_RX)，GND 共地
（详情见 xiaozhi/README.md 或 esp32/wifi.ino 文件头）
```

## 指令协议（21 条，单字节）

| 动作 | 字节 | 动作 | 字节 |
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

## 目录

```
robot_dog/
├── esp32/          Arduino 网页控制固件（含依赖库）
├── xiaozhi/        小智语音控制二次开发（dog_controller + 板型配置）
├── User/ HardWare/ FreeRTOS/ Library/ Start/   STM32 工程
└── Project.uvprojx   Keil 工程（含 USART1 双向回传）
```

## 编译烧录

**STM32**：Keil 打开 `Project.uvprojx` 编译下载（STM32F103C8T6）。

**语音方案**（ESP-IDF ≥ 6.0）：获取[官方小智工程](https://github.com/78/xiaozhi-esp32) → 按 [xiaozhi/README.md](xiaozhi/README.md) 放置改动文件 → 目标 esp32s3 编译 → App 配网。

**网页方案**（Arduino）：打开 `esp32/wifi.ino`（库已内置）→ 填 `esp32/secrets.h` → 编译烧录。

> ⚠️ `esp32/secrets.h` 已 gitignore，切勿提交任何密钥。

## 后续计划

- [x] 网页控制 + DeepSeek 文本 AI
- [x] 小智实时语音对话 + MCP 控制宠物
- [x] STM32 双向串口回传确认
- [ ] TTS 自定义音色 / 多语言
