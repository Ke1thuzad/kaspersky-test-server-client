#include "stats.h"

int main() {
    std::string request_path = REQUEST_STATS_PATH;
    std::string get_path = GET_STATS_PATH;
    try {
        NamedPipe request_fifo(request_path);
        NamedPipe get_fifo(get_path);

        request_fifo.enter_w();
        request_fifo.send("STATS REQUEST");

        get_fifo.enter_r();
        // GET MESSAGE FORMAT: [SIZE (uint32)][CHAR* of SIZE bytes]
        unsigned int size;
        get_fifo.receive_raw(reinterpret_cast<char *>(&size), sizeof(size));

        size = ntohl(size);

        std::string message = get_fifo.receive(size);

        std::cout << message << std::endl;
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
