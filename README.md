# 🐶 桌面宠物机器人（AI 智能控制）

**Smart Desktop Pet Robot** —— ESP32（AI 大脑）+ STM32F103（四足执行）双 MCU 协作的桌面宠物，支持手机网页实时控制与 DeepSeek AI 自然语言控制。

## 功能

- 🌐 **网页控制**：手机访问 `http://<ESP32_IP>`，21 个动作按钮即时响应
- 🤖 **AI 控制**：接入 DeepSeek，理解自然语言组合指令（"向前走两步，然后摇尾巴"）
- 🦾 **四足动作**：STM32 FreeRTOS 双任务，21 种动作（趴下/前进/摇摆/摇尾巴/打招呼/跳跃等）
- 🎤 **本地语音**（开发中）：INMP441 + MAX98357A 离线拾音

## 架构

```
手机浏览器 ──HTTP──> ESP32（大脑：WiFi/网页/DeepSeek）
                        │ UART 9600 单字节指令 (0x29~0x50)
                        ▼
              STM32F103（身体：舵机/表情OLED/灯光/电量）
```

## 接线

```
ESP32 GPIO7 (TX) ──→ STM32 PA10 (USART1_RX)   ← 原离线语音模块位置
GND ──────────────── GND                        （必须共地）
```

STM32 端零修改，ESP32 直接复用语音模块的 USART1 协议。

## 指令协议（21 条）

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
├── esp32/          ESP32 控制端（Arduino，含全部依赖库）
│   ├── wifi.ino    主程序（网页/AI/指令映射）
│   ├── src/        模块化（wifi/oled/ntp/button/uart）
│   ├── web/        网页前端
│   └── secrets.h   WiFi + API Key（gitignore 保护）
├── User/  HardWare/  FreeRTOS/  Library/  Start/   STM32 工程
└── Project.uvprojx   Keil 工程
```

## 编译烧录

**STM32**：Keil 打开 `Project.uvprojx` 编译下载（STM32F103C8T6）。

**ESP32**：
1. Arduino IDE + ESP32 core 3.x，库已在 `esp32/libraries/` 内置
2. 复制 `esp32/secrets.h.example` → `esp32/secrets.h`，填 WiFi 密码和 DeepSeek API Key
3. 编译烧录 `esp32/wifi.ino`，手机访问 `http://<ESP32_IP>`

> ⚠️ `secrets.h` 已 gitignore，切勿提交任何密钥。

## 后续计划

- [ ] 本地语音控制（INMP441 + MAX98357A，硬件已采购）
- [ ] STM32 状态回传（电量/姿态显示在网页）
- [ ] TTS 语音反馈
