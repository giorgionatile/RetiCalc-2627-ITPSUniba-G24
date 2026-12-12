cmake_minimum_required(VERSION 3.10)
project(clientUDP_G24 C)

set(CMAKE_C_STANDARD 11)

add_executable(clientUDP_G24 clientUDP_G24.c)

if(WIN32)
    target_link_libraries(clientUDP_G24 PRIVATE ws2_32)
endif()
