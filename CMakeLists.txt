cmake_minimum_required(VERSION 3.16)

project(Calc VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(echo_server src/echo_server.cpp)
target_compile_features(echo_server PRIVATE cxx_std_17)
