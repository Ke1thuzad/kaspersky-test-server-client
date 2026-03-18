cmake_minimum_required(VERSION 3.30.3)
project(kaspersky_test)

set(CMAKE_CXX_STANDARD 20)

include_directories(utils)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -g -O0")

add_executable(server server/server.cpp server/server.h
        utils/socket.h
        utils/process.h
        utils/fifo.h
        utils/str_utils.cpp
        utils/str_utils.h)
add_executable(client client/client.cpp client/client.h
        utils/str_utils.cpp
        utils/socket.h
        utils/str_utils.h)
add_executable(checker checker/checker.cpp checker/checker.h
        utils/str_utils.h
        utils/str_utils.cpp)
add_executable(stats stats/stats.cpp stats/stats.h
        utils/fifo.h
        utils/str_utils.cpp
        utils/str_utils.h)

add_dependencies(server checker)

add_custom_target(full_start
        COMMAND $<TARGET_FILE:server> ./test/config.txt 27009
        COMMAND $<TARGET_FILE:client>
        COMMAND $<TARGET_FILE:stats>
        DEPENDS server client stats
        COMMENT "Full test start"
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)