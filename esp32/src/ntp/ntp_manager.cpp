#include "ntp_manager.h"

// 北京时间 = UTC+8，秒偏移 = 8 * 3600
const long GMT_OFFSET_SEC = 8 * 3600;
const int DAYLIGHT_OFFSET_SEC = 0;   // 中国不走夏令时

bool ntpInit() {
    configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC,
               "pool.ntp.org", "cn.ntp.org.cn", "time.nist.gov");

    // 等待时间同步，最多约 10 秒
    struct tm timeinfo;
    int tries = 0;
    while (!getLocalTime(&timeinfo)) {
        delay(500);
        if (++tries > 20) {
            Serial.println("NTP 时间同步失败");
            return false;
        }
    }
    Serial.println("NTP 时间已同步");
    return true;
}

void ntpGetTimeString(char* buf, size_t len) {
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        strncpy(buf, "时间未同步", len);
        buf[len - 1] = '\0';
        return;
    }
    // 格式化：YYYY-MM-DD HH:MM:SS
    strftime(buf, len, "%Y-%m-%d %H:%M:%S", &timeinfo);
}

void ntpPrintTime() {
    char buf[32];
    ntpGetTimeString(buf, sizeof(buf));
    Serial.println(buf);
}
