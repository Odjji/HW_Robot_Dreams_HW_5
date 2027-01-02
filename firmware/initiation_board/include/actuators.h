#pragma once

#include <Arduino.h>

// 1. Константи пінів для виконавчих пристроїв
constexpr uint8_t PIN_SERVO = 18; // PWM вихід сервоприводу скиду
constexpr uint8_t PIN_LED_ARMED = 26; // Світлодіод індикації стану ARMED

// 2. Налаштування PWM сервоприводу (Arduino-ESP32 3.x API)
constexpr uint32_t SERVO_FREQ = 50; // Частота керування сервоприводом (50 Гц)
constexpr uint8_t SERVO_RES_BITS = 16; // Розрядність PWM (16 біт)

// 3. Оголошення функцій керування
void initActuators();
void setArmedLed(bool enable);
void setServoAngle(int angle);
 