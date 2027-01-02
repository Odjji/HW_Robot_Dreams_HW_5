#pragma once

#include <cstdint>
#include <cstddef>


constexpr size_t MAX_FRAME_LEN = 32;

enum class CmdType {
    UNKNOWN,
    HB,
    ARM,
    DISARM,
    REL
};

struct Frame {
    CmdType type = CmdType::UNKNOWN;
    uint32_t seq = 0;
    bool valid = false;
};

uint8_t calculateChecksum(const char* data, size_t len);
bool parseFrame(const char* str,  Frame& out_frame);
void processUartByte(char c, void (*onFrameReceived)(const Frame&));