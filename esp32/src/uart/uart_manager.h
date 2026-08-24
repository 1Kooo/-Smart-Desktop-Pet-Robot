#pragma once

#include <Arduino.h>

// ESP32 -> 桌面宠物 STM32 串口模块（单向控制）
// 使用 HardwareSerial（UART1），避免占用 USB 调试串口(Serial)
// 接线：
//   ESP32 GPIO7 (TX) -> STM32 PA10 (USART1_RX，原离线语音模块位置)
//   GND 共地
// 波特率 9600（对齐桌面宠物 USART1 语音模块协议）
// 协议：单字节动作指令 0x29~0x50

// 初始化 UART（默认 9600）
void uartInit(unsigned long baud = 9600);

// 发送字符串
void uartSend(const String &s);
void uartSend(const char *s);

// 发送单字节指令（桌面宠物动作码）
void uartWrite(uint8_t b);

// 是否有数据可读
bool uartAvailable();

// 读取一个字节（无数据返回 -1）
int uartRead();
