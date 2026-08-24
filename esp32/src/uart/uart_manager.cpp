#include "uart_manager.h"
#include <HardwareSerial.h>

// 自定义串口，绑定空闲 GPIO，不占用 USB( Serial )
static HardwareSerial stm32Serial(1);   // UART1

// RX=GPIO5, TX=GPIO7（避开 Strapping 脚与已占用脚）
static const int UART_RX_PIN = 5;
static const int UART_TX_PIN = 7;

void uartInit(unsigned long baud) {
    stm32Serial.begin(baud, SERIAL_8N1, UART_RX_PIN, UART_TX_PIN);
}

void uartSend(const String &s) {
    stm32Serial.print(s);
}

void uartSend(const char *s) {
    stm32Serial.print(s);
}

void uartWrite(uint8_t b) {
    stm32Serial.write(b);
}

bool uartAvailable() {
    return stm32Serial.available() > 0;
}

int uartRead() {
    return stm32Serial.read();
}
