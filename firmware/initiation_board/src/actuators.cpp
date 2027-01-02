#include "actuators.h"
#include <esp_arduino_version.h>

// 1. Ініціалізація периферії виконавчих пристроїв
void initActuators() {
    // Налаштування піна світлодіода як виходу
    pinMode(PIN_LED_ARMED, OUTPUT);
    digitalWrite(PIN_LED_ARMED, LOW);

    // Налаштування PWM для сервоприводу (Сумісність Arduino-ESP32 2.x та 3.x)
#if defined(ESP_ARDUINO_VERSION) && ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
    ledcAttach(PIN_SERVO, SERVO_FREQ, SERVO_RES_BITS);
#else
    ledcSetup(0, SERVO_FREQ, SERVO_RES_BITS);
    ledcAttachPin(PIN_SERVO, 0);
#endif

    // Встановлення початкового положення сервоприводу: 0 градусів (зачинено)
    setServoAngle(0);
}

// 2. Керування світлодіодом індикації стану ARMED
void setArmedLed(bool enable) {
    digitalWrite(PIN_LED_ARMED, enable ? HIGH : LOW);
}

// 3. Установка кута повороту сервоприводу (0..180 градусів)
void setServoAngle(int angle) {
    // Захист та обмеження кута в межах 0..180 градусів
    if (angle < 0) angle = 0;
    if (angle > 180) angle = 180;

    // Перетворення кута (0..180 deg) у тривалість імпульсу в мікросекундах (500..2500 us)
    // 0 deg -> 500 us (0.5 ms), 180 deg -> 2500 us (2.5 ms)
    uint32_t pulse_us = 500 + (static_cast<uint32_t>(angle) * 2000 / 180);

    // Перетворення тривалості імпульсу в значення duty cycle для 16-бітного PWM 50 Гц (період = 20000 us)
    // duty = (pulse_us / 20000.0) * (2^16 - 1)
    uint32_t duty = (pulse_us * 65535) / 20000;

    // Запис PWM значення (Сумісність Arduino-ESP32 2.x та 3.x)
#if defined(ESP_ARDUINO_VERSION) && ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
    ledcWrite(PIN_SERVO, duty);
#else
    ledcWrite(0, duty);
#endif
}


