cmake_minimum_required(VERSION 3.10)
project(serverUDP_G24 C)

set(CMAKE_C_STANDARD 11)

add_executable(serverUDP_G24 serverUDP_G24.c)

if(WIN32)
    target_link_libraries(serverUDP_G24 PRIVATE ws2_32)
endif()
