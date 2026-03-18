#ifndef KASPERSKY_TEST_FIFO_H
#define KASPERSKY_TEST_FIFO_H

#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string>
#include <stdexcept>
#include <fcntl.h>
#include <climits>
#include <vector>

class NamedPipe {
    int fd = -1;
    std::string &path;
    bool is_owner = false;
public:
    explicit NamedPipe(std::string &path) : path(path) { }

    void create(__mode_t mode = 0666) {
        unlink(path.c_str());

        if (mkfifo(path.c_str(), mode) < 0) {
            throw std::runtime_error("Mkfifo error");
        }

        is_owner = true;
    }

    void enter(int oflag) {
        if ((fd = open(path.c_str(), oflag)) < 0) {
            throw std::runtime_error("Open fifo error");
        }
    }

    void enter_r() { enter(O_RDONLY); }
    void enter_w() { enter(O_WRONLY); }
    void enter_rw() { enter(O_RDWR); }

    bool try_enter_r_nonblock() {
        fd = open(path.c_str(), O_RDONLY | O_NONBLOCK);
        return fd >= 0;
    }

    bool try_enter_w_nonblock() {
        fd = open(path.c_str(), O_WRONLY | O_NONBLOCK);
        return fd >= 0;
    }

    void leave() {
        if (fd != -1) {
            close(fd);
            fd = -1;
        }
    }

    void send(const std::string &msg) const {
        if (write(fd, msg.c_str(), msg.size()) < 0) {
            throw std::runtime_error("Named Pipe write error");
        }
    }

    void send(const void *msg, int n) const {
        if (write(fd, msg, n) < 0) {
            throw std::runtime_error("Named Pipe write error");
        }
    }

    std::string receive(size_t n = PIPE_BUF) const {
        std::vector<char> buffer(n);
        size_t bytes_read = read(fd, buffer.data(), n);
        if (bytes_read < 0) {
            throw std::runtime_error("Named Pipe read error");
        }

        return std::string(buffer.data(), bytes_read);
    }

    size_t receive_raw(char* buffer, size_t n) const {
        return read(fd, buffer, n);
    }

    void destroy() {
        if (is_owner)
            unlink(path.c_str());
    };

    ~NamedPipe() {
        destroy();
        leave();
    }
};

#endif //KASPERSKY_TEST_FIFO_H
