#include <chrono>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include "rclcpp/rclcpp.hpp"
#include "drop_interfaces/srv/solve_scenario.hpp"
#include "drop_interfaces/msg/scenario_result.hpp"

#include "adapter_logic.h"
#include "core.h"
#include "history_buffer.h"
#include "net_codec.h"

using namespace std::chrono_literals;

class CoreAdapterNode : public rclcpp::Node {
public:
    CoreAdapterNode() : Node("core_adapter"), last_id_(0), udp_fd_(-1) {
        this->declare_parameter<int>("udp_port", 9000);
        this->declare_parameter<int>("history_size", 16);

        int udp_port = this->get_parameter("udp_port").as_int();
        int history_size = this->get_parameter("history_size").as_int();

        RCLCPP_INFO(this->get_logger(), "Starting Core Adapter Node: UDP 0.0.0.0:%d, history %d", udp_port, history_size);

        init_udp_socket(udp_port);

        service_ = this->create_service<drop_interfaces::srv::SolveScenario>(
            "solve_scenario",
            std::bind(&CoreAdapterNode::handle_solve_scenario, this, std::placeholders::_1, std::placeholders::_2)
        );

        publisher_ = this->create_publisher<drop_interfaces::msg::ScenarioResult>("results", 10);
        udp_timer_ = this->create_wall_timer(10ms, [this] { poll_udp(); });
    }

    ~CoreAdapterNode() override {
        if (udp_fd_ >= 0) {
            ::close(udp_fd_);
        }
    }

private:
    void init_udp_socket(int port) {
        udp_fd_ = ::socket(AF_INET, SOCK_DGRAM, 0);
        if (udp_fd_ < 0) {
            RCLCPP_ERROR(this->get_logger(), "Failed to create UDP socket: %s", std::strerror(errno));
            return;
        }

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(static_cast<uint16_t>(port));

        int reuse = 1;
        ::setsockopt(udp_fd_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

        if (::bind(udp_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
            RCLCPP_ERROR(this->get_logger(), "Failed to bind UDP socket to port %d: %s", port, std::strerror(errno));
            ::close(udp_fd_);
            udp_fd_ = -1;
        }
    }

    void handle_solve_scenario(
        const std::shared_ptr<drop_interfaces::srv::SolveScenario::Request> request,
        std::shared_ptr<drop_interfaces::srv::SolveScenario::Response> response
    );

    void poll_udp();

    int64_t last_id_;
    int udp_fd_;
    HistoryBuffer history_;

    rclcpp::Service<drop_interfaces::srv::SolveScenario>::SharedPtr service_;
void CoreAdapterNode::handle_solve_scenario(
    const std::shared_ptr<drop_interfaces::srv::SolveScenario::Request> request,
    std::shared_ptr<drop_interfaces::srv::SolveScenario::Response> response
) {
    if (request->id <= last_id_) {
        response->accepted = false;
        std::ostringstream oss;
        oss << "id " << request->id << " is not greater than newest " << last_id_;
        response->error = oss.str();
        RCLCPP_WARN(this->get_logger(), "Rejected request: %s", response->error.c_str());
        return;
    }

    if (request->model != "hover" && request->model != "forward") {
        response->accepted = false;
        response->error = "unknown model " + request->model;
        RCLCPP_WARN(this->get_logger(), "Rejected request: %s", response->error.c_str());
        return;
    }

    Scene scene;
    scene.altitude = request->scenario.altitude_m;
    scene.wind.x = request->scenario.wind_x;
    scene.wind.y = request->scenario.wind_y;

    std::vector<std::string> raw_scene_lines;
    std::ostringstream scene_oss;

    auto format_double_1d = [](double val) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(1) << val;
        return oss.str();
    };

    raw_scene_lines.push_back(format_double_1d(request->scenario.altitude_m));
    scene_oss << format_double_1d(request->scenario.altitude_m) << "\n";

    std::ostringstream wind_oss;
    wind_oss << std::fixed << std::setprecision(1) << request->scenario.wind_x << " " << request->scenario.wind_y;
    raw_scene_lines.push_back(wind_oss.str());
    scene_oss << wind_oss.str() << "\n";

    for (const auto& t_msg : request->scenario.targets) {
        Target t;
        t.pos.x = t_msg.x;
        t.pos.y = t_msg.y;
        t.hp = t_msg.hp;
        t.type = t_msg.type;
        scene.targets.push_back(t);

        std::ostringstream oss;
        oss << std::fixed << std::setprecision(1) << t_msg.x << " " << t_msg.y << " " << t_msg.hp << " " << t_msg.type;
        raw_scene_lines.push_back(oss.str());
        scene_oss << oss.str() << "\n";
    }

    std::vector<Ammo> ammo_list{
        {"Frag", 60.0, 25.0, 35.0},
        {"HE", 35.0, 55.0, 20.0},
        {"HEAT", 15.0, 130.0, 45.0}
    };

    std::unique_ptr<ITrajectorySource> trajectory;
    if (request->model == "forward") {
        trajectory = std::make_unique<ForwardTrajectory>();
    } else {
        trajectory = std::make_unique<HoverTrajectory>();
    }

    Sol_Candidate solution = calculate_best_solution(scene, ammo_list, *trajectory);

    double ammo_radius = 0.0;
    for (const auto& ammo : ammo_list) {
        if (ammo.getNameAmmo() == solution.ammo_name) {
            ammo_radius = ammo.getDefetRad();
            break;
        }
    }

    response->accepted = true;
    response->error = "";
    response->solution.impact_x = solution.impact.x;
    response->solution.impact_y = solution.impact.y;
    response->solution.release_x = solution.release.x;
    response->solution.release_y = solution.release.y;
    response->solution.ammo = solution.ammo_name;
    response->solution.radius_m = ammo_radius;
    response->solution.destroyed = solution.destroyed;
    response->solution.value_sum = static_cast<int32_t>(solution.value_sum);
    response->solution.price = static_cast<int32_t>(solution.price_ammo);
    response->solution.net = static_cast<int32_t>(solution.max_netto);

    ScenarioRecord record;
    record.id = static_cast<int>(request->id);
    record.parts.push_back(request->model);
    for (const auto& l : raw_scene_lines) {
        record.parts.push_back(l);
    }

    auto format_pos = [](const Position_2D& pos) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << pos.x << " " << pos.y;
        return oss.str();
    };

    record.parts.push_back(format_pos(solution.impact));
    record.parts.push_back(format_pos(solution.release));
    record.parts.push_back(solution.ammo_name);

    std::ostringstream sol_info;
    sol_info << solution.destroyed << " "
             << static_cast<int>(solution.value_sum) << " "
             << static_cast<int>(solution.price_ammo) << " "
             << static_cast<int>(solution.max_netto);
    record.parts.push_back(sol_info.str());

    std::ostringstream rad_oss;
    rad_oss << std::fixed << std::setprecision(2) << ammo_radius;
    record.parts.push_back(rad_oss.str());

    record.total_parts = static_cast<int>(record.parts.size());

    history_.addRecord(record);
    last_id_ = request->id;

    drop_interfaces::msg::ScenarioResult res_msg;
    res_msg.id = request->id;
    res_msg.model = request->model;
    res_msg.scenario = request->scenario;
    res_msg.solution = response->solution;
    publisher_->publish(res_msg);

    RCLCPP_INFO(this->get_logger(), "#%ld -> %s at (%.2f, %.2f), R = %.2f",
                request->id, solution.ammo_name.c_str(), solution.impact.x, solution.impact.y, ammo_radius);
}

void CoreAdapterNode::poll_udp() {
    if (udp_fd_ < 0) return;

    char buf[net_codec::kMaxDatagram + 1];
    for (;;) {
        sockaddr_in from{};
        socklen_t from_len = sizeof(from);
        const ssize_t n = ::recvfrom(
            udp_fd_, buf, sizeof(buf),
            MSG_DONTWAIT,
            reinterpret_cast<sockaddr*>(&from), &from_len
        );

        if (n < 0) break;

        std::string raw_datagram(buf, static_cast<std::size_t>(n));
        auto responses = adapter_logic::handle_udp_request(raw_datagram, history_);

        for (const auto& resp : responses) {
            ::sendto(udp_fd_, resp.data(), resp.size(), 0, reinterpret_cast<sockaddr*>(&from), from_len);
        }
    }
}

    rclcpp::Publisher<drop_interfaces::msg::ScenarioResult>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr udp_timer_;
};

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<CoreAdapterNode>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}
