cmake_minimum_required(VERSION 3.14)
project(MyProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Header-only библиотека.
add_library(my_lib INTERFACE)
target_include_directories(my_lib INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# MSVC: корректная обработка UTF-8 в исходниках.
if (MSVC)
    target_compile_options(my_lib INTERFACE /utf-8)
endif()

# GoogleTest.
include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Консольный транслятор.
add_executable(translator src/main.cpp)
target_link_libraries(translator PRIVATE my_lib)

# Тесты.
enable_testing()
add_subdirectory(tests)
