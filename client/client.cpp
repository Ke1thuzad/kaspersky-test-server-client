#include "client.h"

Client::Client(uint16_t port) {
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

    if (connect(sock.get(), reinterpret_cast<struct sockaddr*>(&server_addr), sizeof(server_addr)) < 0) {
        throw std::runtime_error("Connection error");
    }

    sock.set_timeout(15);
}

// Sends file to the server via TCP and file stream
void Client::send_file(std::ifstream &file_stream) {
    if (sock.get() == -1)
        throw std::runtime_error("Socket is not set");

    char buffer[BLOCK_SIZE + 1] = "";
    buffer[BLOCK_SIZE] = '\0';

    while (!file_stream.eof() && file_stream.good()) {
        file_stream.read(buffer, BLOCK_SIZE);

        send(sock.get(), buffer, file_stream.gcount(), 0);
    }

    shutdown(sock.get(), SHUT_WR);

    file_stream.close();
}

// Gets response from server. '0' - unsafe, '1' - safe, -1 if message is invalid.
int Client::get_response_is_file_safe() {
    char msg[2];

    if (recv(sock.get(), msg, 1, 0) < 0) {
        throw std::runtime_error("Bad response from server");
    }

    if (msg[0] == '0')
        return 0;
    if (msg[0] == '1')
        return 1;
    return -1;
}
