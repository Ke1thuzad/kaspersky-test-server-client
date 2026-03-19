#ifndef KASPERSKY_TEST_CLIENT_H
#define KASPERSKY_TEST_CLIENT_H

#include <iostream>
#include <filesystem>
#include <fstream>

#include "socket.h"
#include "str_utils.h"

class Client {
    Socket sock;
public:
    explicit Client(uint16_t port);

    void send_file(std::ifstream &file_stream);
    int get_response_is_file_safe();
};

#endif //KASPERSKY_TEST_CLIENT_H
