#ifndef KASPERSKY_TEST_PROCESS_H
#define KASPERSKY_TEST_PROCESS_H

#include <unistd.h>
#include <stdexcept>
#include <vector>
#include <sys/wait.h>

class SubProcess {
    pid_t pid;
public:
    SubProcess() {
        pid = fork();
        if (pid < 0) {
            throw std::runtime_error("Fork error");
        }
    }

    ~SubProcess() {
        if (is_parent()) {
            waitpid(pid, nullptr, 0);
        }
    }

    bool is_child() {
        return pid == 0;
    }

    bool is_parent() {
        return pid > 0;
    }

    pid_t get_pid() {
        return pid;
    }

    SubProcess(const SubProcess&) = delete;
    SubProcess& operator=(const SubProcess&) = delete;

    SubProcess(SubProcess&& other) noexcept : pid(other.pid) {
        other.pid = -1;
    }

    SubProcess& operator=(SubProcess&& other) noexcept {
        if (this != &other) {
            pid = other.pid;
            other.pid = -1;
        }
        return *this;
    }

    void execute(const std::string &path, const std::vector<std::string> &args) {
        if (is_parent()) {
            throw std::runtime_error("Execute only for children");
        }

        std::vector<char*> argv(args.size() + 2);
        argv.push_back(const_cast<char*>(path.c_str()));

        for (std::string arg : args) {
            argv.push_back(const_cast<char*>(arg.c_str()));
        }

        argv.push_back(nullptr);

        execvp(path.c_str(), argv.data());

        throw std::runtime_error("Execvp error");
    }
};

#endif //KASPERSKY_TEST_PROCESS_H
