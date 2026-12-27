#pragma once

#include "history_buffer.h"
#include "scenario_record.h"
#include <string>
#include <vector>

namespace adapter_logic {

// Побудова запису сценарію з вмісту TCP-кадру SCENARIO <id> <model>\n<body...>
bool process_tcp_frame(const std::string& frame_payload, HistoryBuffer& history);

// Обробка вхідного UDP-запиту від клієнта.
// Приймає сирий рядок датаграми (з CRC), перевіряє CRC, обробляє команду
// та повертає список закодованих UDP-відповідей (кожна з підрахованим CRC).
// Якщо датаграма пошкоджена або некоректна — повертає порожній вектор.
std::vector<std::string> handle_udp_request(const std::string& raw_datagram, const HistoryBuffer& history);

} // namespace adapter_logic
