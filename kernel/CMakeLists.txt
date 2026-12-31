include(${CMAKE_SOURCE_DIR}/cmake/KernelFlags.cmake)

enable_language(ASM_NASM)
set(CMAKE_ASM_NASM_OBJECT_FORMAT elf64)
set(CMAKE_ASM_NASM_FLAGS "-f elf64")

find_program(RUSTC rustc REQUIRED)
find_program(LD_LLD ld.lld REQUIRED)

# C
set(KERNEL_C_SRCS
    main.c
    arch/x86_64/gdt.c
    arch/x86_64/idt.c
    arch/x86_64/pic.c
    arch/x86_64/pit.c
    arch/x86_64/fpu.c
    drivers/rtc/rtc.c
    mm/pmm.c
    mm/vmm.c
    mm/heap.c
    lib/printf.c
    lib/string.c
    drivers/input/keyboard.c
    drivers/input/mouse.c
    proc/process.c
    ob/object.c
    ob/event.c
    io/ioman.c
    drivers/storage/ata_ioman.c
    drivers/input/keyboard_ioman.c
    ipc/port.c
    proc/launch.c
    proc/exec.c
    drivers/video/fb.c
    drivers/video/terminal.c
    drivers/serial/serial.c
    drivers/net/pci.c
    drivers/net/virtio_net.c
    drivers/net/e1000.c
    drivers/gpu/virtio_gpu_vq.c
    drivers/sound/virtio_snd.c
    drivers/speaker/speaker.c
    net/net.c
    net/tcp.c
    drivers/driver.c
    drivers/storage/ata.c
    drivers/storage/disk.c
    fs/vfs.c
    fs/ramfs.c
    fs/tfs.c
    fs/devfs.c
    fs/install.c
    shell/shell.c
    user/syscall.c
    user/uaccess.c
    user/userspace.c
)

# C++
set(KERNEL_CXX_SRCS
    lib/cxxabi.cpp
    sched/scheduler.cpp
)

# NASM
set(KERNEL_ASM_SRCS
    arch/x86_64/entry.asm
    arch/x86_64/gdt_asm.asm
    arch/x86_64/isr.asm
    sched/context_switch.asm
    user/syscall_asm.asm
    user/userspace_asm.asm
)

# Rust
set(KERNEL_RUST_SRC ${CMAKE_CURRENT_SOURCE_DIR}/rust/root.rs)
set(KERNEL_RUST_OBJ ${CMAKE_CURRENT_BINARY_DIR}/rust/root.o)

add_custom_command(
    OUTPUT ${KERNEL_RUST_OBJ}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/rust
    COMMAND ${RUSTC} ${KERNEL_RUSTFLAGS}
            -o ${KERNEL_RUST_OBJ}
            ${KERNEL_RUST_SRC}
    DEPENDS ${KERNEL_RUST_SRC}
    COMMENT "RUSTC kernel/rust/root.rs"
    VERBATIM   
)
add_custom_target(kernel_rust DEPENDS ${KERNEL_RUST_OBJ})

# Executable
add_executable(kernel.elf
    ${KERNEL_C_SRCS}
    ${KERNEL_CXX_SRCS}
    ${KERNEL_ASM_SRCS}
    ${KERNEL_RUST_OBJ}
)

add_dependencies(kernel.elf kernel_rust)

target_include_directories(kernel.elf PRIVATE
    ${CMAKE_SOURCE_DIR}/kernel
    ${CMAKE_SOURCE_DIR}/limine
)

target_compile_options(kernel.elf PRIVATE
    $<$<COMPILE_LANGUAGE:C>:${KERNEL_CFLAGS}>
    $<$<COMPILE_LANGUAGE:CXX>:${KERNEL_CXXFLAGS}>
)

set_source_files_properties(${KERNEL_ASM_SRCS} PROPERTIES LANGUAGE ASM_NASM)

set_target_properties(kernel.elf PROPERTIES
    LINKER_LANGUAGE C
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
    SUFFIX ""
)

target_link_options(kernel.elf PRIVATE
    -fuse-ld=lld
    -nostdlib
    -Wl,-T,${CMAKE_SOURCE_DIR}/kernel/arch/x86_64/linker.ld
    -Wl,-m,elf_x86_64
    -Wl,--build-id=none
)
