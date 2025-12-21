cmake_minimum_required(VERSION 3.16)

project(Calc VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(http_calc_server src/http_calc_server.cpp)

add_executable(calc_cli src/cli_client.cpp)

set_target_properties(calc_cli PROPERTIES OUTPUT_NAME "calc")