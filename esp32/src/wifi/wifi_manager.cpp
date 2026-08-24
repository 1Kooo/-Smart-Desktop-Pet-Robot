#include "wifi_manager.h"

bool connectWiFi() {
    Serial.print("正在连接 WiFi: ");
    Serial.println(WIFI_SSID);

    WiFi.begin(WIFI_SSID, WIFI_PASS);

    int tries = 0;
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
        tries++;
        if (tries > 40) {   // 约 20 秒仍连不上
            Serial.println("\n连接失败，请检查 WiFi 名称和密码");
            return false;
        }
    }

    Serial.println("\nWiFi 已连接!");
    return true;
}

void printWiFiInfo() {
    Serial.print("IP 地址: ");
    Serial.println(WiFi.localIP());
    Serial.print("信号强度(RSSI): ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
}

void keepWiFiAlive() {
    if (WiFi.status() != WL_CONNECTED) {
        WiFi.reconnect();
    }
}
