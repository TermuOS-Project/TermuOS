include(${CMAKE_SOURCE_DIR}/cmake/FreestandingUser.cmake)

set(TERMUOS_SRCS
    src/fb.c
    src/input.c
    src/rtc.c
    src/dirent.c
    src/tcp.c
    src/http.c
    src/ipc.c
    src/pci.c
)

add_library(termuos STATIC ${TERMUOS_SRCS})

target_include_directories(termuos PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_include_directories(termuos PRIVATE
    ${CMAKE_SOURCE_DIR}/usr/lib/tlibc/include
)

target_compile_options(termuos PRIVATE ${TERMUOS_USER_CFLAGS})

target_link_libraries(termuos PUBLIC tlibc)

set_target_properties(termuos PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
