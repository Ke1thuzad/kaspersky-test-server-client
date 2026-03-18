#ifndef KASPERSKY_TEST_CHECKER_H
#define KASPERSKY_TEST_CHECKER_H

#include <vector>
#include <fstream>
#include <stdexcept>
#include <algorithm>
#include <iostream>
#include <filesystem>

#include "str_utils.h"
#include "socket.h"

std::string handle_connection(Socket& client, const std::vector<std::string>& patterns);
std::string is_chunk_safe(const std::string& data, const std::vector<std::string>& patterns);

#endif //KASPERSKY_TEST_CHECKER_H
