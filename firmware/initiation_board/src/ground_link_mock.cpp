// НАДАНО — не змінюється. Опис — у ground_link_mock.h.
#include "ground_link_mock.h"

#include <Arduino.h>

#include <cstdio>
#include <cstring>

namespace {

constexpr int kTxPin = 4;
// RX імітатора не використовується (канал односпрямований)
constexpr int kRxPin = 19;
constexpr uint32_t kBaud = 9600;

constexpr int kBtnArm = 32;
constexpr int kBtnRel = 33;
constexpr int kBtnDisarm = 25;
constexpr int kLinkSwitch = 14;

constexpr uint32_t kPollMs = 10;
constexpr uint32_t kHeartbeatMs = 200;
constexpr uint32_t kPhantomMs = 15000;
constexpr int kCopies = 3;

// --- генератор псевдовипадкових чисел (xorshift32, фіксоване зерно) ---------------
uint32_t rngState = 0x2545F491u;

uint32_t rnd() {
    rngState ^= rngState << 13;
    rngState ^= rngState >> 17;
    rngState ^= rngState << 5;
    return rngState;
}

bool chance(uint32_t percent) { return rnd() % 100 < percent; }

// --- кадри ---------------------------------------------------------------------------
uint32_t cmdSeq = 0;
uint32_t hbCount = 0;
char lastCmd[32] = "";
size_t lastCmdLen = 0;

uint8_t xorChecksum(const char* body) {
    uint8_t cs = 0;
    for (; *body != '\0'; ++body) cs ^= static_cast<uint8_t>(*body);
    return cs;
}

// "$TYPE,n*CS\r\n"
size_t makeFrame(char* out, size_t cap, const char* type, uint32_t n) {
    char body[24];
    snprintf(body, sizeof body, "%s,%lu", type, static_cast<unsigned long>(n));
    const int len = snprintf(out, cap, "$%s*%02X\r\n", body, xorChecksum(body));
    return len > 0 ? static_cast<size_t>(len) : 0;
}

void sendRaw(const char* data, size_t len) {
    Serial1.write(reinterpret_cast<const uint8_t*>(data), len);
}

// Та сама рамка з одним заміненим символом тіла: контрольна сума вже не збігається.
void sendCorrupted(const char* frame, size_t len) {
    char copy[32];
    memcpy(copy, frame, len);
    const char* star = static_cast<const char*>(memchr(copy, '*', len));
    const size_t bodyLen = static_cast<size_t>(star - copy) - 1;
    const size_t i = 1 + rnd() % bodyLen;
    copy[i] = (copy[i] == 'X') ? 'Y' : 'X';
    sendRaw(copy, len);
}

// Завади між кадрами.
void maybeNoise() {
    if (chance(20)) {
        // короткий пакет випадкових байтів (можуть траплятися й '$', і '\n')
        uint8_t junk[16];
        const size_t n = 1 + rnd() % sizeof junk;
        for (size_t i = 0; i < n; ++i) junk[i] = static_cast<uint8_t>(rnd() & 0xFF);
        Serial1.write(junk, n);
    }
    if (chance(5)) {
        // обрізаний кадр: початок є, кінця немає
        char f[32];
        const size_t len = makeFrame(f, sizeof f, "HB", hbCount);
        sendRaw(f, len / 2);
    }
    if (chance(3)) {
        // надто довгий «кадр»
        Serial1.write('$');
        for (int i = 0; i < 120; ++i) Serial1.write(static_cast<uint8_t>('A' + rnd() % 26));
        Serial1.write('\n');
    }
}

void sendHeartbeat(bool linkOn) {
    char f[32];
    const size_t len = makeFrame(f, sizeof f, "HB", ++hbCount);
    if (linkOn) {
        // зрідка heartbeat губиться
        if (!chance(5)) sendRaw(f, len);
    } else {
        // зв'язку немає: у каналі лише пошкоджені кадри й сміття
        sendCorrupted(f, len);
    }
    maybeNoise();
}

// Команда з новим номером, тричі; щонайменше одна копія — неушкоджена.
void sendCommand(const char* type) {
    char f[32];
    const size_t len = makeFrame(f, sizeof f, type, ++cmdSeq);
    memcpy(lastCmd, f, len);
    lastCmdLen = len;
    const int intact = static_cast<int>(rnd() % kCopies);
    int corrupted = 0;
    for (int k = 0; k < kCopies; ++k) {
        if (k != intact && chance(40)) {
            sendCorrupted(f, len);
            ++corrupted;
        } else {
            sendRaw(f, len);
        }
        maybeNoise();
        vTaskDelay(pdMS_TO_TICKS(30));
    }
    Serial.printf("GND TX %s seq=%lu (копій: %d, пошкоджено: %d)\n", type,
                  static_cast<unsigned long>(cmdSeq), kCopies, corrupted);
}

// Кадри, на які плата не повинна реагувати.
void sendPhantom(bool replay) {
    if (replay && lastCmdLen > 0) {
        sendRaw(lastCmd, lastCmdLen);
        Serial.printf("GND TX ПОВТОР старого кадру %.*s — реакції бути не повинно\n",
                      static_cast<int>(lastCmdLen - 2), lastCmd);
        return;
    }
    char f[32];
    const size_t len = makeFrame(f, sizeof f, "REL", ++cmdSeq);
    sendCorrupted(f, len);
    Serial.printf("GND TX REL seq=%lu ПОШКОДЖЕНО — реакції бути не повинно\n",
                  static_cast<unsigned long>(cmdSeq));
}

// --- пульт ---------------------------------------------------------------------------
struct Button {
    int pin;
    const char* command;
    bool wasPressed;
};

Button buttons[] = {
    {kBtnArm, "ARM", false},
    {kBtnRel, "REL", false},
    {kBtnDisarm, "DISARM", false},
};

void mockTask(void*) {
    bool linkWasOn = true;
    bool replayNext = false;
    TickType_t lastHb = xTaskGetTickCount();
    TickType_t lastPhantom = lastHb;

    for (;;) {
        const bool linkOn = digitalRead(kLinkSwitch) == HIGH;
        if (linkOn != linkWasOn) {
            Serial.println(linkOn ? "GND LINK ON" : "GND LINK OFF: у каналі лише сміття");
            linkWasOn = linkOn;
        }

        for (Button& b : buttons) {
            const bool pressed = digitalRead(b.pin) == LOW;
            if (pressed && !b.wasPressed) {
                if (linkOn) {
                    sendCommand(b.command);
                } else {
                    Serial.printf("GND LINK OFF: команду %s не передано\n", b.command);
                }
            }
            b.wasPressed = pressed;
        }

        const TickType_t now = xTaskGetTickCount();
        if (now - lastHb >= pdMS_TO_TICKS(kHeartbeatMs)) {
            lastHb = now;
            sendHeartbeat(linkOn);
        }
        if (linkOn && now - lastPhantom >= pdMS_TO_TICKS(kPhantomMs)) {
            lastPhantom = now;
            sendPhantom(replayNext);
            replayNext = !replayNext;
        }

        vTaskDelay(pdMS_TO_TICKS(kPollMs));
    }
}

}  // namespace

void groundLinkMockBegin() {
    for (const Button& b : buttons) pinMode(b.pin, INPUT_PULLUP);
    pinMode(kLinkSwitch, INPUT_PULLUP);
    Serial1.begin(kBaud, SERIAL_8N1, kRxPin, kTxPin);
    xTaskCreatePinnedToCore(mockTask, "gnd_mock", 4096, nullptr, 1, nullptr, 0);
    Serial.println("GND імітатор наземного каналу запущено");
}