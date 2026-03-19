#ifndef KASPERSKY_TEST_SOCKET_H
#define KASPERSKY_TEST_SOCKET_H

#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#define BLOCK_SIZE (2 << 13)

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

    void set_timeout(int seconds) {
        struct timeval tv;
        tv.tv_sec = seconds;
        tv.tv_usec = 0;
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
    }

    void destroy() {
        this->~Socket();
    }
};


#endif //KASPERSKY_TEST_SOCKET_H
