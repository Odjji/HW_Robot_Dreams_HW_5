#pragma once

#include <cstdint>
#include "sensors.h"
#include "frame.h"

// Перераховування станів плати ініціації
enum class BoardState {
    SAFE,       // Початковий безпечний стан
    ARMED,      // Озброєно (очікує команду скиду)
    RELEASING   // Відбувається скид (триває 1 секунду)
};

// Причини відхилення команд (REJECT)
enum class RejectReason {
    NONE,
    SWITCH,     // Відсутній дозвіл перемикача ARM SW
    STATE,      // Недопустимий стан пристрою для виконання команди
    ENVELOPE    // Порушення умов безпеки (висота < 30 м або швидкість > 10 м/с)
};

// Ініціалізація автомата станів
void initBoardLogic();

// Обробка підтвердженого кадру UART
void processFrame(const Frame& frame, const Sensors& sensors);

// Періодична перевірка тумблера та таймеру скиду у loop()
void updateBoardLogic(const Sensors& sensors);

// Геттери для телеметрії
BoardState getBoardState();
const char* getBoardStateString();
uint32_t getOkCount();
uint32_t getBadCount();

// Збільшення лічильника пошкоджених/відхилених кадрів
void incrementBadCount();

