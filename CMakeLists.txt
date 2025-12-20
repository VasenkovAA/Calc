cmake_minimum_required(VERSION 3.16)

project(Calc VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(echo_server src/echo_server.cpp)
add_executable(calc src/calculator.cpp)
add_executable(http_calc_server src/http_calc_server.cpp)