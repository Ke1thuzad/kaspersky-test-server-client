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

// Scans user file by chunks of BLOCK_SIZE and returns found malicious patterns with their frequencies
std::unordered_map<std::string, int> handle_connection(Socket& client, const std::vector<std::string>& patterns) {
    client.set_timeout(10);

    size_t max_pattern_len = 0;
    for (const auto& p : patterns) {
        if (p.length() > max_pattern_len) {
            max_pattern_len = p.length();
        }
    }

    std::unordered_map<std::string, int> found_pattern_freq;

    if (max_pattern_len == 0) {
        char buffer[BLOCK_SIZE];
        while (true) {
            ssize_t bytes_read = recv(client.get(), buffer, BLOCK_SIZE, 0);
            if (bytes_read <= 0) break;
        }
        return found_pattern_freq;
    }

    char buffer[BLOCK_SIZE];
    std::string window;

    size_t absolute_file_offset_of_window_start = 0;
    std::vector<size_t> next_valid_absolute_pos(patterns.size(), 0);

    while (true) {
        ssize_t bytes_read = recv(client.get(), buffer, BLOCK_SIZE, 0);
        if (bytes_read < 0) {
            throw std::runtime_error("Receive from client error or timeout");
        } else if (bytes_read == 0) {
            break;
        }

        size_t prev_len = window.length();
        window.append(buffer, bytes_read);

        for (size_t i = 0; i < patterns.size(); ++i) {
            const auto& pattern = patterns[i];
            if (pattern.empty()) continue;

            size_t search_start = 0;
            if (prev_len >= pattern.length()) {
                search_start = prev_len - pattern.length() + 1;
            }

            size_t next_valid_in_window = 0;
            if (next_valid_absolute_pos[i] > absolute_file_offset_of_window_start) {
                next_valid_in_window = next_valid_absolute_pos[i] - absolute_file_offset_of_window_start;
            }

            search_start = std::max(search_start, next_valid_in_window);

            size_t pos = search_start;
            while ((pos = window.find(pattern, pos)) != std::string::npos) {
                found_pattern_freq[pattern]++;
                pos += pattern.length();
                next_valid_absolute_pos[i] = absolute_file_offset_of_window_start + pos;
            }
        }

        size_t keep_limit = std::max<size_t>(max_pattern_len * 2, KEEP_LIMIT);
        if (window.length() > keep_limit) {
            size_t keep = std::min(window.length(), max_pattern_len - 1);
            size_t discard = window.length() - keep;
            window = window.substr(discard);
            absolute_file_offset_of_window_start += discard;
        }
    }

    return found_pattern_freq;
}

// Generate out data with pattern frequencies.
// Format: [uint32_t pattern_count][uint32_t pattern_length][ [char* of pattern_length bytes][uint32_t frequency] ] ...
std::string generate_pattern_freq_string(std::unordered_map<std::string, int> pattern_freq) {
    std::ostringstream out;

    unsigned int pat_count = htonl(pattern_freq.size());
    out.write(reinterpret_cast<const char *>(&pat_count), sizeof(pat_count));

    for (auto & [pattern, freq] : pattern_freq) {
        unsigned int pat_len = htonl(pattern.size());
        out.write(reinterpret_cast<const char *>(&pat_len), sizeof(pat_len));

        out << pattern;

        unsigned int pat_freq = htonl(freq);
        out.write(reinterpret_cast<const char *>(&pat_freq), sizeof(pat_freq));
    }

    return out.str();
}

// Returns empty string if no malicious pattern found. Returns pattern if it's found.
std::vector<std::string> is_chunk_safe(const std::string& data, const std::vector<std::string>& patterns) {
    std::vector<std::string> found;

    for (const auto& pattern : patterns) {
        if (data.find(pattern) != std::string::npos) {
            found.push_back(pattern);
        }
    }
    return found;
}