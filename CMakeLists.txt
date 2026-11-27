cmake_minimum_required(VERSION 3.20)
project(orderbook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(ORDERBOOK_SANITIZE "Build with AddressSanitizer + UBSan" OFF)

# Core library
add_library(orderbook src/OrderBook.cpp)
target_include_directories(orderbook PUBLIC include)
target_compile_options(orderbook PRIVATE -Wall -Wextra -Wpedantic -Werror)
if(ORDERBOOK_SANITIZE)
  target_compile_options(orderbook PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
  target_link_options(orderbook PUBLIC -fsanitize=address,undefined)
endif()

# CLI app and benchmark
add_executable(orderbook_cli apps/main.cpp)
target_link_libraries(orderbook_cli PRIVATE orderbook)

add_executable(orderbook_bench bench/Benchmark.cpp)
target_link_libraries(orderbook_bench PRIVATE orderbook)

# Tests: use an installed GoogleTest if present, otherwise download it
find_package(GTest QUIET)
if(NOT GTest_FOUND)
  include(FetchContent)
  FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
  FetchContent_MakeAvailable(googletest)
endif()

enable_testing()
add_executable(orderbook_tests tests/OrderBookTests.cpp)
target_link_libraries(orderbook_tests PRIVATE orderbook GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(orderbook_tests)
