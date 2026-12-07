cmake_minimum_required(VERSION 3.20)
project(TermuOS LANGUAGES C)

add_subdirectory(tools)

message(STATUS "Build: cmake -B build && cmake --build build")
message(STATUS "Kernel: still use make iso / make run")
