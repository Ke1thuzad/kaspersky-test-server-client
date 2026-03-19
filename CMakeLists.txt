cmake_minimum_required(VERSION 3.30.3)
project(kaspersky_test)

set(CMAKE_CXX_STANDARD 20)

include_directories(utils)

add_executable(server server/server.cpp server/server.h
        utils/socket.h
        utils/process.h
        utils/fifo.h
        utils/str_utils.cpp
        utils/str_utils.h
        server/main.cpp)
add_executable(client client/client.cpp client/client.h
        utils/str_utils.cpp
        utils/socket.h
        utils/str_utils.h
        client/main.cpp)
add_executable(checker checker/checker.cpp checker/checker.h
        utils/str_utils.h
        utils/str_utils.cpp
        checker/main.cpp)
add_executable(stats stats/stats.cpp stats/stats.h
        utils/fifo.h
        utils/str_utils.cpp
        utils/str_utils.h)

add_dependencies(server checker)