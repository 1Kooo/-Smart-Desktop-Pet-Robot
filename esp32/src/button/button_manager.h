#pragma once

// 按钮模块：检测 GPIO 按键，带软件消抖
// 接线：按钮一端接 GPIO，另一端接 GND（使用内部上拉，按下读 LOW）

// 初始化按钮，pin 为 GPIO 编号
void buttonInit(int pin);

// 返回 true 表示"刚按下"（带消抖，每次按下只触发一次）
bool buttonPressed();

// 返回当前是否按住（true=按住）
bool buttonIsDown();
