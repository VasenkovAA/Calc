cmake_minimum_required(VERSION 3.16)

project(Calc VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# HTTP Echo server (Level 5)
add_executable(echo_server src/echo_server.cpp)

# Консольный калькулятор (REPL, Level 6)
add_executable(calc_repl src/calculator.cpp)

# HTTP Calculator Server (Level 7)
add_executable(http_calc_server src/http_calc_server.cpp)

# CLI-клиент для HTTP Calculator Server (Level 8)
add_executable(calc_cli src/cli_client.cpp)

# Название бинарника CLI-клиента сделаем "calc", как в ТЗ
set_target_properties(calc_cli PROPERTIES OUTPUT_NAME "calc")