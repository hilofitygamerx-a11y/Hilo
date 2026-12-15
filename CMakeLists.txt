cmake_minimum_required(VERSION 3.21)

project(hilo VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "GEODE_SDK environment variable is not set")
endif()

add_library(${PROJECT_NAME} SHARED
    src/main.cpp
)

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

setup_geode_mod(${PROJECT_NAME})

# fmt 11 enables consteval automatically under C++20. Its consteval
# format-string checks fail with the Android NDK Clang toolchain used here.
# Compile only fmt as C++17; keep the actual Geode mod on C++20.
if (TARGET fmt)
    set_target_properties(fmt PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
