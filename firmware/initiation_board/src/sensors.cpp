#include "sensors.h"



void initSensors () {
    pinMode(PIN_ALTITUDE, INPUT);
    pinMode(PIN_SPEED, INPUT);
    pinMode(PIN_ARM_SW, INPUT);
}

float mapAdcToRange(float adcValue, float minVal, float maxVal) { 
    float norm = adcValue / ADC_MAX;

    return minVal + norm * (maxVal - minVal);   
} 

Sensors readSensors() {
    Sensors data;

    // 1. Зчитуємо АЦП для висоти та швидкості
    int rawAlt = analogRead(PIN_ALTITUDE);
    int rawSpd = analogRead(PIN_SPEED);

    // 2. Зчитуємо стан вимикача
    data.arm_switch = (digitalRead(PIN_ARM_SW) == HIGH); 

    // 3. Масштабуємо значення АЦП у фізичні величини
    data.altitude = mapAdcToRange(static_cast<float>(rawAlt), ALTITUDE_MIN, ALTITUDE_MAX);
    data.speed = mapAdcToRange(static_cast<float>(rawSpd), SPEED_MIN, SPEED_MAX);
 
    return data;
} 