cmake_minimum_required(VERSION 3.16)

project(Calc LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_executable(http_calc_server
    src/http_calc_server.cpp
)

add_executable(calc_cli
    src/cli_client.cpp
)

# -------------------- Тесты --------------------

enable_testing()
add_executable(test_cli
    tests/test_cli.cpp
)
target_include_directories(test_cli PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

add_executable(test_server
    tests/test_server.cpp
)
target_include_directories(test_server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

add_test(NAME cli_unit_tests COMMAND test_cli)
add_test(NAME server_unit_tests COMMAND test_server)