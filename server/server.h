#ifndef KASPERSKY_TEST_SERVER_H
#define KASPERSKY_TEST_SERVER_H

#include <stdexcept>
#include <iostream>
#include <unordered_map>
#include <mutex>
#include <filesystem>
#include <thread>

#include "socket.h"
#include "process.h"
#include "str_utils.h"
#include "fifo.h"

#define MAXCONNS 10
#define REQUEST_STATS_PATH "/tmp/request_stats"
#define GET_STATS_PATH "/tmp/get_stats"

class Server {
    Socket sock;

    int total_checked_files = 0;
    std::unordered_map<std::string, int> found_patterns_frequency;
    std::mutex stats_mutex;

    std::vector<pid_t> child_processes;
    std::mutex children_mutex;

    std::thread stats_thread;

    Socket accept_client() {
        sockaddr_in client_addr{};
        socklen_t len = sizeof(client_addr);

        int client_fd = accept(sock.get(), reinterpret_cast<struct sockaddr*>(&client_addr), &len);
        if (client_fd < 0) {
            return Socket(-1);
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
                    std::to_string(pipe_fd[1]),
            };

            process.execute("./checker", argv);  // set follow-fork-mode child set detach-on-fork off catch exec set follow-exec-mode same

            throw std::runtime_error("Fork child execution error");
        } else if (process.is_parent()) {
            close(pipe_fd[1]);

            {
                std::lock_guard<std::mutex> lock(children_mutex);
                child_processes.push_back(process.get_pid());
            }

            char buffer[256] = {0};
            ssize_t bytes_read = read(pipe_fd[0], buffer, sizeof(buffer) - 1);
            if (bytes_read > 0) {
                std::string pattern(buffer);

                std::lock_guard<std::mutex> lock(stats_mutex);
                if (pattern != "SAFE") {
                    ++found_patterns_frequency[pattern];
                }
            }
            std::lock_guard<std::mutex> lock(stats_mutex);
            total_checked_files++;

            close(pipe_fd[0]);
        }
    }

    void handle_stats_requests(std::atomic<bool>& is_working) {
        std::string req_path = REQUEST_STATS_PATH;
        std::string get_path = GET_STATS_PATH;

        try {
            NamedPipe request_pipe(req_path);
            NamedPipe get_pipe(get_path);

            request_pipe.create();
            get_pipe.create();

            std::cout << "STATS THREAD WORKING" << std::endl;

            while (is_working) {
                if (request_pipe.try_enter_r_nonblock()) {
                    char buf[128];

                    if (request_pipe.receive_raw(buf, sizeof(buf)) > 0) {
                        std::string stats_data = build_stats_string();

                        while (is_working && !get_pipe.try_enter_w_nonblock()) {
                            std::this_thread::sleep_for(std::chrono::milliseconds(100));
                        }

                        if (is_working) {
                            unsigned int size = stats_data.size();

                            get_pipe.send(&size, sizeof(size));
                            get_pipe.send(stats_data);
                            get_pipe.leave();
                        }
                    }

                    request_pipe.leave();
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
            }
        } catch (const std::exception &e) {
            std::cout << "Error: " << e.what() << std::endl;
            is_working = false;
        }
    }

    std::string build_stats_string() {
        std::lock_guard<std::mutex> lock(stats_mutex);
        std::ostringstream oss;
        oss << "Total checked files: " << total_checked_files << "\n";
        oss << "Infected patterns found:\n";
        for (const auto& [pattern, count] : found_patterns_frequency) {
            oss << " - " << pattern << ": " << count << "\n";
        }
        return oss.str();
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

        int opt = 1;
        setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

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

    void run(const std::string &config_path, std::atomic<bool>& is_working) {
        stats_thread = std::thread(&Server::handle_stats_requests, this, std::ref(is_working));

        fd_set readfds;
        struct timeval tv{};

        std::cout << "SERVER STARTED" << std::endl;

        while (is_working) {
            FD_ZERO(&readfds);
            FD_SET(sock.get(), &readfds);

            tv.tv_sec = 1;
            tv.tv_usec = 0;

            int activity = select(sock.get() + 1, &readfds, nullptr, nullptr, &tv);

            if (activity < 0 && is_working) {
                break;
            }

            if (activity > 0 && FD_ISSET(sock.get(), &readfds)) {
                std::cout << "ACTIVITY DETECTED" << std::endl;
                Socket client = accept_client();
                if (client.get() >= 0) {
                    start_client_process(std::move(client), config_path);
                }
            }
        }

        shutdown();
    }

    void shutdown() {
        if (stats_thread.joinable()) {
            stats_thread.join();
        }

        std::lock_guard<std::mutex> lock(children_mutex);
        for (pid_t pid : child_processes) {
            waitpid(pid, nullptr, 0);
        }
    }
};

#endif //KASPERSKY_TEST_SERVER_H
