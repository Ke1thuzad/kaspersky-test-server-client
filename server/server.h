#ifndef KASPERSKY_TEST_SERVER_H
#define KASPERSKY_TEST_SERVER_H

#include <stdexcept>
#include <iostream>
#include <unordered_map>
#include <mutex>
#include <filesystem>
#include <thread>
#include <csignal>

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
    std::unordered_map<std::string, uint32_t> found_patterns_frequency;
    std::mutex stats_mutex;

    std::vector<pid_t> child_processes;
    std::mutex children_mutex;

    std::thread stats_thread;
    std::atomic<bool>& is_working;

    Socket accept_client();
    void start_client_process(Socket client, const std::string &config_path);
    static std::unordered_map<std::string, uint32_t> get_checker_info(int fd);

    void handle_stats_requests();
    std::string build_stats_string();

public:
    explicit Server(uint16_t port, std::atomic<bool>& is_working);

    void run(const std::string &config_path);

    ~Server();
};

#endif //KASPERSKY_TEST_SERVER_H
