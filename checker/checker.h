#ifndef KASPERSKY_TEST_CHECKER_H
#define KASPERSKY_TEST_CHECKER_H

#include <vector>
#include <unordered_map>
#include <fstream>
#include <stdexcept>
#include <algorithm>
#include <iostream>
#include <filesystem>
#include <sstream>

#include "str_utils.h"
#include "socket.h"

#define KEEP_LIMIT 4096

std::vector<std::string> load_patterns(const std::string& path);
std::unordered_map<std::string, int> handle_connection(Socket& client, const std::vector<std::string>& patterns);
std::string generate_pattern_freq_string(std::unordered_map<std::string, int> pattern_freq);
std::vector<std::string> is_chunk_safe(const std::string& data, const std::vector<std::string>& patterns);

#endif //KASPERSKY_TEST_CHECKER_H
