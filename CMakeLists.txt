cmake_minimum_required(VERSION 3.15)
project(srv_labs CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Сборка Лабы 1
add_executable(lab_1 lab_1/main.cpp)

# Сборка Лабы 2
add_executable(lab_2 lab_2/main.cpp)

# Сборка Лабы 3
add_executable(lab_3 lab_3/main.cpp)

# Сборка Лабы 4
add_executable(lab_4 lab_4/main.cpp)

# Сборка Лабы 5
add_executable(lab_5 lab_5/main.cpp)

# Сборка Лабы 6
add_executable(lab_6 lab_6/main.cpp)

# Сборка Лабы 7
add_executable(lab_7_udp_server lab_7/udp_server.cpp)
add_executable(lab_7_udp_client lab_7/udp_client.cpp)
add_executable(lab_7_tcp_server lab_7/tcp_server.cpp)
add_executable(lab_7_tcp_client lab_7/tcp_client.cpp)

# Сборка Лабы 8
#add_executable(lab_8 lab_8/main.cpp)