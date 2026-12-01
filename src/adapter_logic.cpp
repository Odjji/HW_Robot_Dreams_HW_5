#include "adapter_logic.h"
#include "core.h"
#include "net_codec.h"
#include "trajectory.h"

#include <iomanip>
#include <memory>
#include <sstream>
#include <vector>

namespace adapter_logic {

namespace {

const std::vector<Ammo> kStandardAmmoList{
    {"Frag", 60.0, 25.0, 35.0},
    {"HE", 35.0, 55.0, 20.0},
    {"HEAT", 15.0, 130.0, 45.0}
};

std::string format_pos_2d(const Position_2D& pos) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << pos.x << " " << pos.y;
    return oss.str();
}

std::string format_double_2d(double value) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << value;
    return oss.str();
}

} // namespace

bool process_tcp_frame(const std::string& frame_payload, HistoryBuffer& history) {
    std::stringstream ss(frame_payload);
    std::string header_tag;
    int id = 0;
    std::string model;

    if (!(ss >> header_tag >> id >> model) || header_tag != "SCENARIO") {
        return false;
    }

    // Зсуваємось до кінця першого рядка (заголовка)
    std::string dummy;
    std::getline(ss, dummy);

    // Збираємо залишок потоку для розбору сцени
    std::string scene_text;
    std::string line;
    std::vector<std::string> raw_scene_lines;

    while (std::getline(ss, line)) {
        if (line.empty() || line == "\r") continue;
        // Очищаємо carriage return \r якщо є
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        raw_scene_lines.push_back(line);
        scene_text += line + "\n";
    }

    std::stringstream scene_ss(scene_text);
    Scene scene;
    if (!parseScene(scene_ss, scene)) {
        return false;
    }

    std::unique_ptr<ITrajectorySource> trajectory;
    if (model == "forward") {
        trajectory = std::make_unique<ForwardTrajectory>();
    } else {
        trajectory = std::make_unique<HoverTrajectory>();
    }

    Sol_Candidate solution = calculate_best_solution(scene, kStandardAmmoList, *trajectory);

    // Шукаємо радіус ураження обраного боєприпасу
    double ammo_radius = 0.0;
    for (const auto& ammo : kStandardAmmoList) {
        if (ammo.getNameAmmo() == solution.ammo_name) {
            ammo_radius = ammo.getDefetRad();
            break;
        }
    }

    ScenarioRecord record;
    record.id = id;

    // Формуємо частинки (parts)
    // 0: модель
    record.parts.push_back(model);

    // 1..3+count: оригінальні рядки вхідного сценарію
    for (const auto& l : raw_scene_lines) {
        record.parts.push_back(l);
    }

    // 4+count: точка влучання
    record.parts.push_back(format_pos_2d(solution.impact));

    // 5+count: точка скиду
    record.parts.push_back(format_pos_2d(solution.release));

    // 6+count: назва боєприпасу
    record.parts.push_back(solution.ammo_name);

    // 7+count: знищено, цінність, ціна, нетто
    std::ostringstream sol_info;
    sol_info << solution.destroyed << " "
             << static_cast<int>(solution.value_sum) << " "
             << static_cast<int>(solution.price_ammo) << " "
             << static_cast<int>(solution.max_netto);
    record.parts.push_back(sol_info.str());

    // 8+count: радіус ураження
    record.parts.push_back(format_double_2d(ammo_radius));

    record.total_parts = static_cast<int>(record.parts.size());

    history.addRecord(record);
    return true;
}

std::vector<std::string> handle_udp_request(const std::string& raw_datagram, const HistoryBuffer& history) {
    std::vector<std::string> responses;
    std::string payload;

    // 1. Перевірка CRC
    if (!net_codec::decode_datagram(raw_datagram, payload)) {
        return responses; // Пошкоджена датаграма -> ігноруємо
    }

    std::stringstream ss(payload);
    std::string command;
    if (!(ss >> command)) {
        return responses;
    }

    if (command == "STATUS") {
        auto [oldest, newest] = history.getState();
        std::string resp_payload = "STATE " + std::to_string(oldest) + " " + std::to_string(newest);
        responses.push_back(net_codec::encode_datagram(resp_payload));
        return responses;
    }

    if (command == "GET") {
        int id = 0;
        int part = -1;
        if (!(ss >> id)) {
            return responses;
        }

        if (!(ss >> part)) {
            part = -1;
        }

        const ScenarioRecord* rec = history.findRecord(id);
        if (!rec) {
            auto [oldest, newest] = history.getState();
            std::string err_type = "UNKNOWN";
            if (oldest > 0 && id < oldest) {
                err_type = "EXPIRED";
            }
            std::string resp_payload = "ERR " + std::to_string(id) + " " + err_type;
            responses.push_back(net_codec::encode_datagram(resp_payload));
            return responses;
        }

        if (part == -1) {
            // Усі частини
            for (int p = 0; p < rec->total_parts; ++p) {
                std::string resp_payload = "DATA " + std::to_string(id) + " " +
                                           std::to_string(p) + " " +
                                           std::to_string(rec->total_parts) + " " +
                                           rec->parts[p];
                responses.push_back(net_codec::encode_datagram(resp_payload));
            }
        } else if (part >= 0 && part < rec->total_parts) {
            // Одна частина
            std::string resp_payload = "DATA " + std::to_string(id) + " " +
                                       std::to_string(part) + " " +
                                       std::to_string(rec->total_parts) + " " +
                                       rec->parts[part];
            responses.push_back(net_codec::encode_datagram(resp_payload));
        }
        // Неіснуючий part (> total_parts) -> ігнорується
    }

    return responses;
}

} // namespace adapter_logic
