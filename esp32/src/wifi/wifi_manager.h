#pragma once

#include <WiFi.h>
#include "secrets.h"

// 连接 WiFi，成功返回 true，超时(约20秒)返回 false
bool connectWiFi();

// 打印当前 IP 地址和信号强度
void printWiFiInfo();

// 检查连接状态，断开则自动重连
void keepWiFiAlive();
