#include "checker.h"

// Get patterns. Separated by newline (\n).
std::vector<std::string> load_patterns(const std::string& path) {
    std::vector<std::string> patterns;
    std::ifstream file(path);
    if (file.bad() || !file.is_open()) {
        throw std::runtime_error("File error");
    }
    std::string line;

    while (std::getline(file, line)) {
        if (!line.empty()) {
            patterns.push_back(line);
        }
    }
    return patterns;
}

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

    std::string found_pattern = handle_connection(client, patterns);

    if (found_pattern.empty()) {
        send(client.get(), "1", 1, 0);  // SAFE, NO PATTERN FOUND

        write(pipe_fd, "SAFE", 4);
    } else {
        send(client.get(), "0", 1, 0);  // UNSAFE, MALICIOUS PATTERN FOUND

        write(pipe_fd, found_pattern.c_str(), found_pattern.length());
    }

    close(pipe_fd);

    return found_pattern.empty() ? 0 : 1;
}

std::string handle_connection(Socket& client, const std::vector<std::string>& patterns) {
    client.set_timeout(10);

    size_t max_pattern_len = 0;
    for (const auto& p : patterns) {
        if (p.length() > max_pattern_len) {
            max_pattern_len = p.length();
        }
    }

    char buffer[BLOCK_SIZE];
    std::string overlap;

    while (true) {
        int bytes_read = recv(client.get(), buffer, BLOCK_SIZE, 0);
        if (bytes_read < 0) {
            throw std::runtime_error("Receive from client error or timeout");
        } else if (bytes_read == 0 || buffer[0] == -1) {
            break;
        }

        std::string current_data = overlap + std::string(buffer, bytes_read);

        std::string infected_pattern = is_chunk_safe(current_data, patterns);

        // TODO : ADD SUPPORT FOR MULTIPLE PATTERNS
        if (!infected_pattern.empty()) {
            return infected_pattern;
        }

        if (max_pattern_len > 1 && current_data.length() >= max_pattern_len - 1) {
            overlap = current_data.substr(current_data.length() - (max_pattern_len - 1));
        } else {
            overlap = current_data;
        }
    }

    return "";
}

// Returns empty string if no malicious pattern found. Returns pattern if it's found.
std::string is_chunk_safe(const std::string& data, const std::vector<std::string>& patterns) {
    for (const auto& pattern : patterns) {
        if (data.find(pattern) != std::string::npos) {
            return pattern;
        }
    }
    return "";
}