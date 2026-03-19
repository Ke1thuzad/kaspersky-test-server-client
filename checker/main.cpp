#include "checker.h"

int main(int argc, char **argv) {
    if (argc != 4) {
        return -1;
    }

    int client_fd = safe_int_parse(argv[1]);
    int pipe_fd = safe_int_parse(argv[3]);

    if (client_fd < 0 || pipe_fd < 0) {
        return -1;
    }

    Socket client(client_fd);
    std::vector<std::string> patterns = load_patterns(argv[2]);

    std::unordered_map<std::string, int> found_pattern = handle_connection(client, patterns);

    std::string pattern_str = generate_pattern_freq_string(found_pattern);

    if (found_pattern.empty()) {
        send(client.get(), "1", 1, 0);  // SAFE, NO PATTERN FOUND
    } else {
        send(client.get(), "0", 1, 0);  // UNSAFE, MALICIOUS PATTERN FOUND
    }

    write(pipe_fd, pattern_str.c_str(), pattern_str.length());

    close(pipe_fd);

    return found_pattern.empty() ? 0 : 1;
}