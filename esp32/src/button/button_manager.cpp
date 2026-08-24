#include "button_manager.h"
#include "Arduino.h"

static int btnPin = -1;
static bool lastState = HIGH;     // 上一次读取到的原始电平（用于检测变化）
static bool stableState = HIGH;   // 消抖后确认的稳定电平
static unsigned long lastDebounce = 0;
static const unsigned long DEBOUNCE_MS = 50;

void buttonInit(int pin) {
    btnPin = pin;
    pinMode(pin, INPUT_PULLUP);    // 内部上拉，按钮另一端接 GND
    lastState = digitalRead(pin);
    stableState = lastState;
    lastDebounce = 0;
}

// 每次"按下沿"返回一次 true（消抖后）
bool buttonPressed() {
    if (btnPin < 0) return false;

    bool reading = digitalRead(btnPin);
    bool triggered = false;

    // 任何电平变化都重启消抖计时
    if (reading != lastState) {
        lastDebounce = millis();
    }

    // 当前电平已稳定超过消抖时间，才提交为"稳定状态"
    if ((millis() - lastDebounce) > DEBOUNCE_MS) {
        if (reading != stableState) {
            stableState = reading;
            // 从 HIGH(松开) 稳定变为 LOW(按下) → 刚按下
            if (reading == LOW) {
                triggered = true;
            }
        }
    }

    lastState = reading;
    return triggered;
}

bool buttonIsDown() {
    if (btnPin < 0) return false;
    return digitalRead(btnPin) == LOW;
}
