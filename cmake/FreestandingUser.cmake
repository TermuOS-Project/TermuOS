set(TERMUOS_USER_CC clang)
find_program(TERMUOS_LLD ld.lld REQUIRED)

set(TERMUOS_USER_CFLAGS
    -target x86_64-elf
    -ffreestanding
    -fno-stack-protector
    -fno-pic
    -fno-builtin
    -m64
    -mno-mmx -mno-sse -mno-sse2
    -O2
    -Wall
    -fcf-protection=none
    -fno-asynchronous-unwind-tables
)

set(TERMUOS_USER_LDFLAGS
    -fuse-ld=lld
    -target x86_64-elf
    -nostdlib
    -static
    -Wl,--no-dynamic-linker
)

set(TSYS_CRT0 "${CMAKE_SOURCE_DIR}/tsys/lib/crt0.S")

function(add_tsys name source)
    set(target "${name}.tsys")

    add_executable(${target}
        ${TSYS_CRT0}
        ${source}    
    )

    target_compile_options(${target} PRIVATE ${TERMUOS_USER_CFLAGS})
    target_link_options(${target} PRIVATE ${TERMUOS_USER_LDFLAGS})

    target_include_directories(${target} PRIVATE
        ${CMAKE_SOURCE_DIR}/usr/lib/tlibc/include
        ${CMAKE_SOURCE_DIR}/usr/lib/libtermuos/include
    )

    target_link_libraries(${target} PRIVATE termuos tlibc ${ARGN})

    set_target_properties(${target} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tsys"
        OUTPUT_NAME "${name}.tsys"
        SUFFIX ""
    )

    set_source_files_properties(${TSYS_CRT0} PROPERTIES LANGUAGE ASM)

    if(TARGET tsys_all)
        add_dependencies(tsys_all ${target})
    endif()
endfunction()
