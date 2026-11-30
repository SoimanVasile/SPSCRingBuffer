cmake_minimum_required(VERSION 3.20)
project(spsc_ring_buffer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Threads REQUIRED)

add_executable(spsc_buffer ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)
target_include_directories(spsc_buffer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(spsc_buffer PRIVATE Threads::Threads)

target_compile_options(spsc_buffer PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Release>:-O3 -march=native>
    $<$<CONFIG:Debug>:-O0 -g -fsanitize=address,undefined>
)

target_link_options(spsc_buffer PRIVATE
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)
