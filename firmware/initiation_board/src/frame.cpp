#include "frame.h"
#include "board_logic.h"
#include <cstring>
#include <cstdlib>
#include <cctype>
#include <limits>

// Приховані статичні змінні модуля прийому
static char g_rx_buffer[MAX_FRAME_LEN + 1];
static size_t g_rx_index = 0;
static bool g_overflow = false;
static bool g_in_frame = false;

// 1. Перевірка чи є символ шістнадцятковою цифрою у ВЕРХНЬОМУ регістрі
static bool isUpperHex(char c) {
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F');
}

// 2. Перетворення символу '0'-'9', 'A'-'F' у числове значення 0..15
static uint8_t hexCharToNibble(char c) {
    if (c >= '0' && c <= '9') return static_cast<uint8_t>(c - '0');
    if (c >= 'A' && c <= 'F') return static_cast<uint8_t>(c - 'A' + 10);
    return 0;
}

// 3. Розбір типу команди з рядка
static CmdType parseCmdType(const char* str, size_t len) {
    if (len == 2 && std::strncmp(str, "HB", 2) == 0) return CmdType::HB;
    if (len == 3 && std::strncmp(str, "ARM", 3) == 0) return CmdType::ARM;
    if (len == 6 && std::strncmp(str, "DISARM", 6) == 0) return CmdType::DISARM;
    if (len == 3 && std::strncmp(str, "REL", 3) == 0) return CmdType::REL;
    return CmdType::UNKNOWN;
}

uint8_t calculateChecksum(const char* data, size_t len) {
    uint8_t c_sum = 0;
    for (size_t i = 0; i < len; ++i) {
        c_sum ^= static_cast<uint8_t>(data[i]);
    }
    return c_sum;
}

bool parseFrame(const char* str, Frame& out_frame) {
    if (!str || str[0] != '$') {
        return false;
    }

    const char* dollar_ptr = str + 1;
    const char* asterisk_ptr = std::strchr(dollar_ptr, '*');

    if (asterisk_ptr == nullptr || asterisk_ptr == dollar_ptr) {
        return false;
    }

    const size_t dollar_len = static_cast<size_t>(asterisk_ptr - dollar_ptr);

    // Перевірка що шістнадцяткові цифри CS після '*' є у ВЕРХНЬОМУ регістрі
    if (!isUpperHex(asterisk_ptr[1]) || !isUpperHex(asterisk_ptr[2])) {
        return false;
    }

    const char* tail = asterisk_ptr + 3; 
    if (*tail == '\r') {
        ++tail;
    }
    if (*tail == '\n') {
        ++tail;
    }
    if (*tail != '\0') {
        return false;
    }

    const uint8_t hi_nibble = hexCharToNibble(asterisk_ptr[1]);
    const uint8_t lo_nibble = hexCharToNibble(asterisk_ptr[2]);
    const uint8_t frame_cs = static_cast<uint8_t>((hi_nibble << 4) | lo_nibble);
    
    const uint8_t calc_cs = calculateChecksum(dollar_ptr, dollar_len);
    if (calc_cs != frame_cs) {
        return false;
    }

    const void* comma_row = std::memchr(dollar_ptr, ',', dollar_len);
    if (comma_row == nullptr) {
        return false;
    }
    const char* comma_ptr = static_cast<const char*>(comma_row);

    const size_t cmd_len = static_cast<size_t>(comma_ptr - dollar_ptr);
    const char* seq_start = comma_ptr + 1;

    if (cmd_len == 0 || seq_start >= asterisk_ptr) {
        return false;
    }

    const CmdType parsed_type = parseCmdType(dollar_ptr, cmd_len);
    if (parsed_type == CmdType::UNKNOWN) {
        return false;
    }

    uint32_t seq_val = 0;
    const uint32_t max_u32 = std::numeric_limits<uint32_t>::max();

    for (const char* p = seq_start; p < asterisk_ptr; ++p) {
        if (*p < '0' || *p > '9') {
            return false;
        }
        const uint32_t digit = static_cast<uint32_t>(*p - '0');
        if (seq_val > (max_u32 - digit) / 10) {
            return false;
        }
        seq_val = seq_val * 10 + digit;
    }

    out_frame.type = parsed_type;
    out_frame.seq = seq_val;
    out_frame.valid = true;
    
    return true;
}

void processUartByte(char byte, void (*onFrameReceived)(const Frame&)) {
    // 1. Початок кадру: символ '$' завжди ресинхронізує накопичувач
    if (byte == '$') {
        // Якщо попередній кадр був розпочатий, але не завершився \n — вважаємо його відхиленим
        if (g_in_frame && !g_overflow) {
            incrementBadCount();
        }
        g_rx_index = 0;
        g_overflow = false;
        g_in_frame = true;
        g_rx_buffer[g_rx_index++] = byte;
        return;
    }

    // Поза кадром усі байти ігноруються
    if (!g_in_frame) {
        return;
    }

    // 2. Кінець кадру: символ '\n'
    if (byte == '\n') {
        if (!g_overflow && g_rx_index > 0) {
            g_rx_buffer[g_rx_index] = '\0';
            
            Frame frame;
            if (parseFrame(g_rx_buffer, frame)) {
                if (onFrameReceived) {
                    onFrameReceived(frame);
                }
            } else {
                incrementBadCount();
            }
        } else {
            incrementBadCount();
        }
        g_rx_index = 0;
        g_overflow = false;
        g_in_frame = false;
        return;
    }

    // Якщо нуль-символ у кадрі
    if (byte == '\0') {
        g_overflow = true;
        return;
    }

    // 3. Накопичення символів із захистом від переповнення (макс 32 символи)
    if (g_rx_index < MAX_FRAME_LEN) {
        g_rx_buffer[g_rx_index++] = byte;
    } else {
        g_overflow = true;
    }
}



