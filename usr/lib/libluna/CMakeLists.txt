include(${CMAKE_SOURCE_DIR}/cmake/FreestandingUser.cmake)

add_library(libluna STATIC
    src/luna_client.c
)

target_include_directories(libluna PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_include_directories(libluna PRIVATE
    ${CMAKE_SOURCE_DIR}/usr/lib/tlibc/include
    ${CMAKE_SOURCE_DIR}/usr/lib/libtermuos/include
)

target_compile_options(libluna PRIVATE ${TERMUOS_USER_CFLAGS})

target_link_libraries(libluna PUBLIC termuos tlibc)

set_target_properties(libluna PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
