#include "server.h"

Socket Server::accept_client() {
    sockaddr_in client_addr{};
    socklen_t len = sizeof(client_addr);

    int client_fd = accept(sock.get(), reinterpret_cast<struct sockaddr*>(&client_addr), &len);
    if (client_fd < 0) {
        return Socket(-1);
    }

    return Socket(client_fd);
}

void Server::start_client_process(Socket client, const std::string &config_path) {
    try {
        int pipe_fd[2];

        if (pipe(pipe_fd) < 0) {
            throw std::runtime_error("Pipe error");
        }

        SubProcess process;

        if (process.is_child()) {
            sock.destroy();
            close(pipe_fd[0]);

            std::vector<std::string> argv{
                    std::to_string(client.get()),
                    config_path,
                    std::to_string(pipe_fd[1]),
            };

            process.execute("./checker", argv);

            throw std::runtime_error("Fork child execution error");
        } else if (process.is_parent()) {
            close(pipe_fd[1]);

            {
                std::lock_guard<std::mutex> lock(children_mutex);
                child_processes.push_back(process.get_pid());
            }

            auto pattern_frequencies = get_checker_info(pipe_fd[0]);

            std::lock_guard<std::mutex> lock(stats_mutex);
            for (auto &[pat, freq]: pattern_frequencies) {
                found_patterns_frequency[pat] += freq;
            }

            total_checked_files++;

            close(pipe_fd[0]);
        }
    } catch(const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
}

std::unordered_map<std::string, uint32_t> Server::get_checker_info(int fd) {
    char buffer[sizeof(uint32_t) + 1] = "";
    unsigned int bytes_read = read(fd, buffer, sizeof(uint32_t));
    if (bytes_read == -1) {
        throw std::runtime_error("Pipe read from checker error");
    } else if (bytes_read != sizeof(uint32_t)) {
        throw std::runtime_error("Wrong format of answer from checker");
    }

    std::unordered_map<std::string, uint32_t> pat_freq;

    uint32_t count = ntohl(*reinterpret_cast<uint32_t*>(buffer));

    for (int i = 0; i < count; ++i) {
        bytes_read = read(fd, buffer, sizeof(uint32_t));
        if (bytes_read == -1) {
            throw std::runtime_error("Pipe read from checker error");
        } else if (bytes_read != sizeof(uint32_t)) {
            throw std::runtime_error("Wrong format of answer from checker (in data block, length)");
        }

        uint32_t length = ntohl(*reinterpret_cast<uint32_t*>(buffer));

        std::vector<char> pat_buf(length);
        bytes_read = read(fd, pat_buf.data(), length);
        if (bytes_read == -1) {
            throw std::runtime_error("Pipe read from checker error");
        } else if (bytes_read != length) {
            throw std::runtime_error("Wrong format of answer from checker (in data block, data)");
        }

        bytes_read = read(fd, buffer, sizeof(uint32_t));
        if (bytes_read == -1) {
            throw std::runtime_error("Pipe read from checker error");
        } else if (bytes_read != sizeof(uint32_t)) {
            throw std::runtime_error("Wrong format of answer from checker (in data block, count)");
        }

        uint32_t freq = ntohl(*reinterpret_cast<uint32_t*>(buffer));

        std::string pattern(pat_buf.begin(), pat_buf.end());

        pat_freq[pattern] = freq;
    }

    return pat_freq;
}

void Server::handle_stats_requests() {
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
                        unsigned int size = htonl(stats_data.size());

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
        std::cerr << "Error: " << e.what() << std::endl;
        is_working = false;
    }
}

std::string Server::build_stats_string() {
    std::lock_guard<std::mutex> lock(stats_mutex);
    std::ostringstream oss;
    oss << "Total checked files: " << total_checked_files << "\n";
    oss << "Infected patterns found:\n";
    for (const auto& [pattern, count] : found_patterns_frequency) {
        oss << " - " << pattern << ": " << count << "\n";
    }
    return oss.str();
}

Server::Server(uint16_t port, std::atomic<bool> &is_working) : is_working(is_working) {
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

void Server::run(const std::string &config_path) {
    stats_thread = std::thread(&Server::handle_stats_requests, this);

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
            std::cout << "CLIENT ACTIVITY DETECTED" << std::endl;
            Socket client = accept_client();
            if (client.get() >= 0) {
                start_client_process(std::move(client), config_path);
            }
        }
    }
}

Server::~Server() {
    is_working = false;

    if (stats_thread.joinable()) {
        stats_thread.join();
    }

    std::lock_guard<std::mutex> lock(children_mutex);
    for (pid_t pid : child_processes) {
        waitpid(pid, nullptr, 0);
    }
}
