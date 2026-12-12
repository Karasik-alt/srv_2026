cmake_minimum_required(VERSION 3.15)
project(srv_labs CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Сборка Лабы 1
add_executable(lab_1 lab_1/main.cpp)

# Сборка Лабы 2
add_executable(lab_2 lab_2/main.cpp)

# Сборка Лабы 3
add_executable(lab_3 lab_3/main.cpp)
