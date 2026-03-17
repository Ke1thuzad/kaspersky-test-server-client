#include "server.h"

int main(int argc, char **argv) {
    try {
        if (argc != 3) {
            throw std::invalid_argument("Use: ./server <config path> <port>");
        }

        std::filesystem::path config_filepath(argv[1]);

        int port = safe_int_parse(argv[2]);
        if (port <= 0) {
            throw std::invalid_argument("Incorrect port has been used!");
        }

        Server server(port);
        server.run(config_filepath);
    } catch (const std::exception &e) {
        std::cout << "Error: " << e.what() << std::endl;

        return 1;
    }

    return 0;
}