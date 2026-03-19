#include "server.h"

std::atomic<bool> g_is_working{true};

void signal_handler(int signum) {
    g_is_working = false;
}

int main(int argc, char **argv) {
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    try {
        if (argc != 3) {
            throw std::invalid_argument("Use: ./server <config path> <port>");
        }

        std::filesystem::path config_filepath(argv[1]);

        if (!std::filesystem::exists(config_filepath)) {
            throw std::invalid_argument("Config path doesn't exist or invalid");
        }

        uint16_t port = safe_int_parse(argv[2]);
        if (port <= 0) {
            throw std::invalid_argument("Incorrect port has been used!");
        }

        Server server(port, g_is_working);

        server.run(config_filepath);
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}