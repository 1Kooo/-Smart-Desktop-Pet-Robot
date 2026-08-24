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
    // 每行高度约 8*size 像素，这里按 size=1 行高 10、size=2 行高 18 估算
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
