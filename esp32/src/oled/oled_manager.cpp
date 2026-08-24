#include "oled_manager.h"

// 全局 display 对象（模块内使用）
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

bool oledInit() {
    Wire.begin(SDA_PIN, SCL_PIN);

    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
        Serial.println("OLED init failed!");
        return false;
    }

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.display();
    return true;
}

void oledPrintLine(int row, const char* text, int size) {
    // 行高按字号估算：size=1 用 10px（8px 字高 + 间距）、size=2 用 18px（16px 字高 + 间距）
    int lineHeight = (size == 2) ? 18 : 10;
    int y = row * lineHeight;

    display.setTextSize(size);
    display.setCursor(0, y);
    display.print(text);
}

void oledClear() {
    display.clearDisplay();
}

void oledClearLine(int row, int size) {
    int lineHeight = (size == 2) ? 18 : 10;
    int y = row * lineHeight;
    // 用黑色(背景)填充该行区域，把旧字擦掉
    display.fillRect(0, y, SCREEN_WIDTH, lineHeight, SSD1306_BLACK);
}

void oledUpdate() {
    display.display();
}
