cmake_minimum_required(VERSION 3.20)
project(TermuOS LANGUAGES C ASM)

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

add_subdirectory(tools)
add_subdirectory(usr/lib/tlibc)
add_subdirectory(usr/lib/libtermuos)
add_subdirectory(tsys)

message(STATUS "Build: cmake -B build && cmake --build build")
message(STATUS "Kernel: still use make iso / make run")
