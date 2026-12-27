#include "adapter_logic.h"
#include "history_buffer.h"
#include "net_codec.h"
#include "net_tcp.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

namespace {

int create_udp_server_socket(int port) {
    int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        std::cerr << "[Adapter] Failed to create UDP socket\n";
        return -1;
    }

    int opt = 1;
    ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "[Adapter] Failed to bind UDP socket on port " << port << "\n";
        ::close(fd);
        return -1;
    }

    return fd;
}

int try_connect_tcp_server(const std::string& host, int port) {
    sockaddr_in server_addr{};
    if (!net_tcp::resolve_ipv4(host, port, server_addr)) {
        return -1;
    }

    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;

    int flags = ::fcntl(fd, F_GETFL, 0);
    if (flags >= 0) {
        ::fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    }

    int res = ::connect(fd, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr));
    if (res < 0) {
        if (errno != EINPROGRESS) {
            ::close(fd);
            return -1;
        }

        fd_set wset;
        FD_ZERO(&wset);
        FD_SET(fd, &wset);
        timeval tv{1, 0};
        if (::select(fd + 1, nullptr, &wset, nullptr, &tv) <= 0) {
            ::close(fd);
            return -1;
        }

        int err = 0;
        socklen_t len = sizeof(err);
        if (::getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &len) < 0 || err != 0) {
            ::close(fd);
            return -1;
        }
    }

    if (flags >= 0) {
        ::fcntl(fd, F_SETFL, flags);
    }

    std::cout << "[Adapter] Connected to TCP server at " << host << ":" << port << "\n";
    return fd;
}

} // namespace


int main(int argc, char* argv[]) {
    std::string tcp_host = "server";
    int tcp_port = 7000;
    int udp_port = 9000;

    if (const char* env_host = std::getenv("SERVER_HOST")) tcp_host = env_host;
    if (const char* env_tport = std::getenv("SERVER_PORT")) tcp_port = std::atoi(env_tport);
    if (const char* env_uport = std::getenv("UDP_PORT")) udp_port = std::atoi(env_uport);

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--tcp-host" && i + 1 < argc) tcp_host = argv[++i];
        else if (arg == "--tcp-port" && i + 1 < argc) tcp_port = std::atoi(argv[++i]);
        else if (arg == "--udp-port" && i + 1 < argc) udp_port = std::atoi(argv[++i]);
    }

    int udp_fd = create_udp_server_socket(udp_port);
    if (udp_fd < 0) {
        return 1;
    }

    std::cout << "[Adapter] UDP server started on port " << udp_port << "\n";

    HistoryBuffer history;
    int tcp_fd = -1;
    std::string tcp_rx_buffer;

    while (true) {
        if (tcp_fd < 0) {
            tcp_fd = try_connect_tcp_server(tcp_host, tcp_port);
        }

        fd_set rset;
        FD_ZERO(&rset);
        FD_SET(udp_fd, &rset);
        int max_fd = udp_fd;

        if (tcp_fd >= 0) {
            FD_SET(tcp_fd, &rset);
            if (tcp_fd > max_fd) max_fd = tcp_fd;
        }

        timeval tv{1, 0};
        int sel_res = ::select(max_fd + 1, &rset, nullptr, nullptr, &tv);

        if (sel_res < 0) {
            if (errno == EINTR) continue;
            std::cerr << "[Adapter] select() error\n";
            break;
        }

        // 1. Обслуговування TCP
        if (tcp_fd >= 0 && FD_ISSET(tcp_fd, &rset)) {
            char chunk[2048];
            ssize_t n = ::recv(tcp_fd, chunk, sizeof(chunk), 0);
            if (n <= 0) {
                std::cout << "[Adapter] TCP connection closed or error. Will retry...\n";
                ::close(tcp_fd);
                tcp_fd = -1;
                tcp_rx_buffer.clear();
            } else {
                tcp_rx_buffer.append(chunk, static_cast<size_t>(n));

                while (tcp_rx_buffer.size() >= net_tcp::kHeaderSize) {
                    const auto* header = reinterpret_cast<const uint8_t*>(tcp_rx_buffer.data());
                    uint32_t frame_len = net_tcp::get_u32_be(header);

                    if (frame_len > net_tcp::kMaxFrame) {
                        std::cerr << "[Adapter] Invalid frame length: " << frame_len << "\n";
                        ::close(tcp_fd);
                        tcp_fd = -1;
                        tcp_rx_buffer.clear();
                        break;
                    }

                    if (tcp_rx_buffer.size() < net_tcp::kHeaderSize + frame_len) {
                        break;
                    }

                    std::string frame_payload = tcp_rx_buffer.substr(net_tcp::kHeaderSize, frame_len);
                    tcp_rx_buffer.erase(0, net_tcp::kHeaderSize + frame_len);

                    adapter_logic::process_tcp_frame(frame_payload, history);
                }
            }
        }

        // 2. Обслуговування UDP
        if (FD_ISSET(udp_fd, &rset)) {
            char udp_buf[net_codec::kMaxDatagram + 128];
            sockaddr_in client_addr{};
            socklen_t client_len = sizeof(client_addr);

            ssize_t n = ::recvfrom(udp_fd, udp_buf, sizeof(udp_buf) - 1, 0,
                                   reinterpret_cast<sockaddr*>(&client_addr), &client_len);

            if (n > 0) {
                std::string raw_datagram(udp_buf, static_cast<size_t>(n));
                auto responses = adapter_logic::handle_udp_request(raw_datagram, history);

                for (const auto& resp : responses) {
                    ::sendto(udp_fd, resp.data(), resp.size(), 0,
                             reinterpret_cast<const sockaddr*>(&client_addr), client_len);
                }
            }
        }
    }

    if (tcp_fd >= 0) ::close(tcp_fd);
    if (udp_fd >= 0) ::close(udp_fd);

    return 0;
}

