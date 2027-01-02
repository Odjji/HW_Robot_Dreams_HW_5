#include "board_logic.h"
#include "actuators.h"
#include <Arduino.h>

// Глобальний внутрішній стан модуля
static BoardState g_state = BoardState::SAFE;
static uint32_t g_last_processed_seq = 0;

static uint32_t g_ok_count = 0;
static uint32_t g_bad_count = 0;

static unsigned long g_release_start_ms = 0;

void initBoardLogic() {
    g_state = BoardState::SAFE;
    g_last_processed_seq = 0;
    g_ok_count = 0;
    g_bad_count = 0;
    setArmedLed(false);
    setServoAngle(0);
}

BoardState getBoardState() {
    return g_state;
}

const char* getBoardStateString() {
    switch (g_state) {
        case BoardState::SAFE:      return "SAFE";
        case BoardState::ARMED:     return "ARMED";
        case BoardState::RELEASING: return "RELEASING";
    }
    return "SAFE";
}

uint32_t getOkCount() {
    return g_ok_count;
}

uint32_t getBadCount() {
    return g_bad_count;
}

void incrementBadCount() {
    g_bad_count++;
}

void processFrame(const Frame& frame, const Sensors& sensors) {
    if (!frame.valid) {
        g_bad_count++;
        return;
    }

    // Будь-який коректний кадр збільшує ok_count
    g_ok_count++;

    // Heartbeat (HB) лише збільшує ok_count, але не змінює стан і не має seq для команд
    if (frame.type == CmdType::HB) {
        return;
    }

    // Фільтрація дублікатів та застарілих кадрів (seq <= last_processed_seq)
    if (frame.seq <= g_last_processed_seq) {
        // Застаріла команда/повтор — ігноруємо без виводу EVT та без зміни стану
        return;
    }

    // Оновлюємо sequence-номер останньої валідної нової команди
    g_last_processed_seq = frame.seq;

    switch (frame.type) {
        case CmdType::ARM: {
            // Перевірка тумблера
            if (!sensors.arm_switch) {
                Serial.printf("EVT REJECT seq=%u cmd=ARM reason=SWITCH\n", frame.seq);
                return;
            }
            // Перевірка стану (ARM дозволено лише з SAFE)
            if (g_state != BoardState::SAFE) {
                Serial.printf("EVT REJECT seq=%u cmd=ARM reason=STATE\n", frame.seq);
                return;
            }
            // Успішне озброєння
            g_state = BoardState::ARMED;
            setArmedLed(true);
            Serial.printf("EVT ARMED seq=%u\n", frame.seq);
            break;
        }

        case CmdType::REL: {
            // Перевірка стану (REL дозволено лише з ARMED)
            if (g_state != BoardState::ARMED) {
                Serial.printf("EVT REJECT seq=%u cmd=REL reason=STATE\n", frame.seq);
                return;
            }
            // Перевірка умов безпеки (Envelope: alt >= 30 м та spd <= 10 м/с)
            if (sensors.altitude < 30.0f || sensors.speed > 10.0f) {
                Serial.printf("EVT REJECT seq=%u cmd=REL reason=ENVELOPE\n", frame.seq);
                // Стан НЕ змінюється!
                return;
            }
            // Успішний початок скиду
            g_state = BoardState::RELEASING;
            g_release_start_ms = millis();
            setServoAngle(90); // Серво у 90 градусів
            Serial.printf("EVT RELEASE seq=%u alt=%.1f spd=%.1f\n", frame.seq, sensors.altitude, sensors.speed);
            break;
        }

        case CmdType::DISARM: {
            if (g_state == BoardState::ARMED) {
                g_state = BoardState::SAFE;
                setArmedLed(false);
                Serial.printf("EVT DISARMED seq=%u\n", frame.seq);
            }
            // Якщо стан != ARMED, DISARM ігнорується без виводу EVT
            break;
        }

        default:
            break;
    }
}

void updateBoardLogic(const Sensors& sensors) {
    // 1. Асинхронна перевірка вимкнення тумблера у стані ARMED
    if (g_state == BoardState::ARMED && !sensors.arm_switch) {
        g_state = BoardState::SAFE;
        setArmedLed(false);
        Serial.println("EVT DISARMED reason=SWITCH");
        return;
    }

    // 2. Асинхронна перевірка завершення 1 секунди скиду у стані RELEASING
    if (g_state == BoardState::RELEASING) {
        if (millis() - g_release_start_ms >= 1000) {
            setServoAngle(0); // Серво назад у 0 градусів
            g_state = BoardState::SAFE;
            setArmedLed(false);
            Serial.println("EVT RELEASE_DONE");
        }
    }
}

