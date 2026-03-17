#ifndef KASPERSKY_TEST_SOCKET_H
#define KASPERSKY_TEST_SOCKET_H

#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#define BLOCK_SIZE 4096

class Socket {
    int fd;
public:
    Socket() : fd(-1) {}
    explicit Socket(int sockfd) : fd(sockfd) {}
    ~Socket() {
        if (fd != -1)
            close(fd);
    }

    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    Socket(Socket&& other) noexcept : fd(other.fd) {
        other.fd = -1;
    }

    Socket& operator=(Socket&& other) noexcept {
        if (this != &other) {
            if (fd != -1)
                close(fd);
            fd = other.fd;
            other.fd = -1;
        }

        return *this;
    }

    int get() const {
        return fd;
    }

    void destroy() {
        this->~Socket();
    }
};


#endif //KASPERSKY_TEST_SOCKET_H
