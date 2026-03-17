#include "client.h"

int main(int argc, char **argv) {
    try {
        if (argc != 3) {
            throw std::invalid_argument("Use: ./client <filepath> <port>");
        }

        std::filesystem::path input_filepath(argv[1]);

        int port = safe_int_parse(argv[2]);
        if (port <= 0) {
            throw std::invalid_argument("Incorrect port has been used!");
        }

        Client client(port);

        client.send_file(input_filepath);

        int res = client.get_response_is_file_safe();
        if (res < 0)
            throw std::runtime_error("Response is invalid");
        else if (res == 0) {
            std::cout << "File is unsafe" << std::endl;
        } else {
            std::cout << "File is safe" << std::endl;
        }
    } catch (const std::exception &e) {
        std::cout << "Error: " << e.what() << std::endl;

        return 1;
    }

    return 0;
}