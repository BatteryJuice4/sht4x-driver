# sht4x-driver — a small, MCU-independent C driver for the Sensirion SHT4x sensors.
cmake_minimum_required(VERSION 3.13)
project(sht4x_driver C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# The library: pure C, no platform dependencies. Implement the sht4x_bus_t I2C callback
# for your MCU; see README.md.
add_library(sht4x STATIC src/sht4x.c)
target_include_directories(sht4x PUBLIC include)

# Host unit test against a fake sensor. Opt out with -DSHT4X_BUILD_TESTS=OFF.
option(SHT4X_BUILD_TESTS "Build the host unit test" ON)
if(SHT4X_BUILD_TESTS)
    enable_testing()
    add_executable(test_sht4x test/test_sht4x.c)
    target_link_libraries(test_sht4x PRIVATE sht4x)
    target_include_directories(test_sht4x PRIVATE test)
    if(NOT MSVC)
        target_compile_options(test_sht4x PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_sht4x COMMAND test_sht4x)
endif()
