#include <Arduino.h>
#include "sensors.h"
#include "frame.h"
#include "actuators.h"
#include "board_logic.h"
#include "ground_link_mock.h"

// Період виводу телеметрії у мілісекундах (500 мс)
constexpr unsigned long kTlmPeriodMs = 500;
static unsigned long g_last_tlm_ms = 0;

// Обробка успішно розібраного кадру
static void handleFrameReceived(const Frame& frame) {
    Sensors current_sensors = readSensors();
    processFrame(frame, current_sensors);
}

void setup() {
    // 1. Ініціалізація Serial для логів та телеметрії (115200 бод)
    Serial.begin(115200);

    // 2. Ініціалізація UART2 для прийому кадрів від імітатора (RX=16, TX=17, 9600 бод)
    Serial2.begin(9600, SERIAL_8N1, 16, 17);

    // 3. Ініціалізація периферійних модулів
    initSensors();
    initActuators();
    initBoardLogic();

    // 4. Запуск імітатора наземного каналу (FreeRTOS задача)
    groundLinkMockBegin();
}

void loop() {
    // 1. Неблокуюче вичитування усіх байтів з буфера UART2
    Sensors sensors = readSensors();
    while (Serial2.available() > 0) {
        char c = static_cast<char>(Serial2.read());
        processUartByte(c, handleFrameReceived);
    }

    // 2. Оновлення логіки таймеру скиду (1 с) та перевірка вимкнення тумблера
    updateBoardLogic(sensors);

    // 3. Періодичний вивід телеметрії TLM кожні 500 мс
    unsigned long current_ms = millis();
    if (current_ms - g_last_tlm_ms >= kTlmPeriodMs) {
        g_last_tlm_ms = current_ms;

        Serial.printf("TLM alt=%.1f spd=%.1f sw=%d state=%s ok=%u bad=%u\n",
                      sensors.altitude,
                      sensors.speed,
                      sensors.arm_switch ? 1 : 0,
                      getBoardStateString(),
                      getOkCount(),
                      getBadCount());
    }

    // Невелика затримка для передачі керування IDLE-тасці FreeRTOS (запобігання Watchdog panic)
    delay(1);
}


