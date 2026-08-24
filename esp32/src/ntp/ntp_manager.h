#pragma once

#include <WiFi.h>
#include <time.h>

// 配置 NTP 并同步时间（东八区=北京时间 UTC+8）
// 成功返回 true
bool ntpInit();

// 把当前时间格式化成 "YYYY-MM-DD HH:MM:SS" 字符串
// 调用前 buf 至少 21 字节
void ntpGetTimeString(char* buf, size_t len);

// 打印当前时间到串口
void ntpPrintTime();
