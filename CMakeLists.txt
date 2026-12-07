cmake_minimum_required(VERSION 3.16)
project(bank_management_app LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(bank_core src/bank.cpp)
target_include_directories(bank_core PUBLIC include)
target_compile_options(bank_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(bank_app src/main.cpp)
target_link_libraries(bank_app PRIVATE bank_core)

enable_testing()
add_executable(bank_tests tests/test_bank.cpp)
target_link_libraries(bank_tests PRIVATE bank_core)
add_test(NAME bank_tests COMMAND bank_tests)
