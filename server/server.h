#ifndef KASPERSKY_TEST_SERVER_H
#define KASPERSKY_TEST_SERVER_H

#include <stdexcept>
#include <iostream>
#include <unordered_map>
#include <mutex>
#include <filesystem>

#include "socket.h"
#include "process.h"
#include "str_utils.h"

#define MAXCONNS 10

class Server {
    Socket sock;
    bool is_working = false;

    int count_found_patterns = 0;
    std::unordered_map<std::string, int> found_patterns_frequency;
    std::mutex stats_mutex{};

    Socket accept_client() {
        sockaddr_in client_addr{};
        socklen_t len = sizeof(client_addr);

        int client_fd = accept(sock.get(), reinterpret_cast<struct sockaddr*>(&client_addr), &len);
        if (client_fd < 0) {
            throw std::runtime_error("Client accept error");
        }

        return Socket(client_fd);
    }

    void start_client_process(Socket client, const std::string &config_path) {
        int pipe_fd[2];

        if (pipe(pipe_fd) < 0) {
            throw std::runtime_error("Pipe error");
        }

        SubProcess process;

        if (process.is_child()) {
            sock.destroy();
            close(pipe_fd[0]);

            std::vector<std::string> argv {
                std::to_string(client.get()),
                config_path,
                std::to_string(pipe_fd[0])
            };

            process.execute("./checker", argv);  // Pass client socket fd, config path, pipe fd to checker process
        } else if (process.is_parent()) {
            close(pipe_fd[1]);

            char buffer[256] = "";
            ssize_t bytes_read = read(pipe_fd[0], buffer, sizeof(buffer) - 1);
            if (bytes_read > 0) {
                std::string pattern(buffer);

                std::lock_guard<std::mutex> lock(stats_mutex);
                ++found_patterns_frequency[pattern];
                ++count_found_patterns;
                // TODO: Add logging pipe
            }

            close(pipe_fd[0]);
        }
    }
public:
    explicit Server(int port) {
        if (port <= 0) {
            throw std::invalid_argument("Port is invalid");
        }

        int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (sock_fd < 0) {
            throw std::runtime_error("Socket error");
        }

        sock = Socket(sock_fd);

        sockaddr_in server_addr{};
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(port);
        server_addr.sin_addr.s_addr = INADDR_ANY;

        if (bind(sock.get(), reinterpret_cast<struct sockaddr*>(&server_addr), sizeof(server_addr)) < 0) {
            throw std::runtime_error("Bind error");
        }

        if (listen(sock.get(), MAXCONNS) < 0) {
            throw std::runtime_error("Listen error");
        }
    }

    int run(const std::string &config_path) {
        is_working = true;

        while (is_working) {
            Socket client = accept_client();

            start_client_process(std::move(client), config_path);
        }

        return 0;
    }

    void stop() {
        is_working = false;
    }
};

#endif //KASPERSKY_TEST_SERVER_H
