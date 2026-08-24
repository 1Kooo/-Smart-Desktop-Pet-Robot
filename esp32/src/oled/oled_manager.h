#pragma once

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED 硬件参数
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_ADDR     0x3C
#define SDA_PIN 8
#define SCL_PIN 9

// 初始化 OLED，成功返回 true
bool oledInit();

// 在屏幕第 row 行显示一行文字（row: 0=顶, 1,2,3...）
void oledPrintLine(int row, const char* text, int size = 1);

// 清屏
void oledClear();

// 清除指定行（用背景色填充该行区域，避免旧字残影）
void oledClearLine(int row, int size = 1);

// 刷新显示（改完内容后必须调用）
void oledUpdate();
