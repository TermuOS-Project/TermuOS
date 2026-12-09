cmake_minimum_required(VERSION 3.20)
project(TermuOS LANGUAGES C CXX ASM)

enable_testing()

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

enable_language(ASM_NASM)

option(TERMUOS_BUILD_LUNA "Build Luna compositor (.tsys)" ON)
option(TERMUOS_BUILD_TIDE "Build Tide shell (.tsys)" ON)

add_subdirectory(tools)
add_subdirectory(usr/lib/tlibc)
add_subdirectory(usr/lib/libtermuos)
add_subdirectory(usr/lib/libluna)
add_subdirectory(tsys)
add_subdirectory(kernel)
add_subdirectory(tests)

if(TERMUOS_BUILD_LUNA)
    if(EXISTS "${CMAKE_SOURCE_DIR}/usr/src/luna/CMakeLists.txt")
        set(TERMUOS_ROOT "${CMAKE_SOURCE_DIR}")
        add_subdirectory(usr/src/luna)
    else()
        message(WARNING "Luna CMakeLists missing - run: git submodule update --init usr/src/luna")
    endif()
endif()

if (TERMUOS_BUILD_TIDE)
    if(EXISTS "${CMAKE_SOURCE_DIR}/usr/src/tide/CMakeLists.txt")
        set(TERMUOS_ROOT "${CMAKE_SOURCE_DIR}")
        add_subdirectory(usr/src/tide)
    else()
        message(WARNING "Tide CMakeLists missing - run: git submodule update --init usr/src/tide")
    endif()
endif()

include(${CMAKE_SOURCE_DIR}/cmake/IsoRun.cmake)

message(STATUS "cmake --build build --target luna")
