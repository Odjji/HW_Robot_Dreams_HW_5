#pragma once

#include <Arduino.h>

// 1. Константи пінів (використовуємо  constexpr uint8_t)
constexpr uint8_t PIN_ALTITUDE = 34;
constexpr uint8_t PIN_SPEED = 35;
constexpr uint8_t PIN_ARM_SW = 27;


// 2. Константи для фізичних меж та АЦП
constexpr float ADC_MIN = 0.0f;
constexpr float ADC_MAX = 4095.0f; // Максимальне значення АЦП (12-бітний)

constexpr float ALTITUDE_MIN = 0.0f; // Мінімальна висота
constexpr float ALTITUDE_MAX = 200.0f; // Максимальна висота
constexpr float SPEED_MIN = 0.0f; // Мінімальна швидкість
constexpr float SPEED_MAX = 30.0f; // Максимальна швидкість


// 3. Структура даних сенсорів
struct Sensors {
    float altitude;  // висота у метрах (0.0 ... 200.0)
    float speed;     // швидкість у м/с (0.0 ... 30.0)
    bool arm_switch; // стан тумблера (true - HIGH / дозволено)
};


// 4. Функції для роботи з сенсорами (оголошення)
void initSensors();
Sensors readSensors();
float mapAdcToRange(float adcValue, float minVal, float maxVal);

