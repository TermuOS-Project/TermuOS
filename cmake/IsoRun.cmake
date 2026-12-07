find_program(XORRISO xorriso REQUIRED)
find_program(QEMU_SYSTEM_X86_64 qemu-system-x86_64 REQUIRED)

set(TERMUOS_ISO_DIR     "${CMAKE_BINARY_DIR}/iso")
set(TERMUOS_ISO_FILE    "${CMAKE_BINARY_DIR}/termuos.iso")
set(TERMUOS_DISK_IMG    "${CMAKE_BINARY_DIR}/disk.img")
set(TERMUOS_LIMINE_DIR  "${CMAKE_SOURCE_DIR}/limine")
set(TERMUOS_LIMINE_CONF "${CMAKE_SOURCE_DIR}/limine.conf")

# Kernel output
set(TERMUOS_KERNEL_ELF "${CMAKE_BINARY_DIR}/kernel.elf")
if(TARGET kernel.elf)
    # if add_executable(kernel.elf) puts it under kernel/
    set(TERMUOS_KERNEL_ELF "$<TARGET_FILE:kernel.elf>")
endif()
# Prefer absolute path after build; custom command uses build/kernel.elf
set(TERMUOS_KERNEL_PATH "${CMAKE_BINARY_DIR}/kernel.elf")

set(TERMUOS_TSYS_DIR "${CMAKE_BINARY_DIR}/tsys")

set(TERMUOS_ISO_APPS
    echo.tsys
    uname.tsys
    cat.tsys
    edit.tsys
    lsdrv.tsys
    help.tsys
    fetch.tsys
    hello_tlibc.tsys
    httpget.tsys
    tup.tsys
    tls_toy.tsys
    luna.tsys
)

# disk.img
add_custom_command(
    OUTPUT ${TERMUOS_DISK_IMG}
    COMMAND $<TARGET_FILE:mkfs_tfs> ${TERMUOS_DISK_IMG} 64
    DEPENDS mkfs_tfs
    COMMENT "mkfs disk.img (64 MB TFS)"
    VERBATIM
)
add_custom_target(disk DEPENDS ${TERMUOS_DISK_IMG})

set(_ISO_COPY_CMDS "")
foreach(app ${TERMUOS_ISO_APPS})
    list(APPEND _ISO_COPY_CMDS
        COMMAND ${CMAKE_COMMAND} -E echo "  [ISO]   boot/bin/${app}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${TERMUOS_TSYS_DIR}/${app}
                ${TERMUOS_ISO_DIR}/boot/bin/${app}
    )
endforeach()

add_custom_command(
    OUTPUT ${_ISO_STAMP} ${TERMUOS_ISO_FILE}
    COMMAND ${CMAKE_COMMAND} -E rm -rf ${TERMUOS_ISO_DIR}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${TERMUOS_ISO_DIR}/boot/bin
    COMMAND ${CMAKE_COMMAND} -E make_directory ${TERMUOS_ISO_DIR}/boot/icons

    COMMAND ${CMAKE_COMMAND} -E copy ${TERMUOS_KERNEL_PATH} ${TERMUOS_ISO_DIR}/boot/kernel.elf

    COMMAND ${CMAKE_COMMAND} -E copy
            ${TERMUOS_LIMINE_DIR}/limine-bios.sys
            ${TERMUOS_LIMINE_DIR}/limine-bios-cd.bin
            ${TERMUOS_LIMINE_DIR}/limine-uefi-cd.bin
            ${TERMUOS_LIMINE_DIR}/BOOTX64.EFI
            ${TERMUOS_ISO_DIR}/boot/

    COMMAND ${CMAKE_COMMAND} -E copy ${TERMUOS_LIMINE_CONF} ${TERMUOS_ISO_DIR}/limine.conf

    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets/icons ${TERMUOS_ISO_DIR}/boot/icons
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_SOURCE_DIR}/assets/logo.png ${TERMUOS_ISO_DIR}/boot/logo.png

    ${_ISO_COPY_CMDS}

    COMMAND ${XORRISO} -as mkisofs
            -b boot/limine-bios-cd.bin
            -no-emul-boot -boot-load-size 4 -boot-info-table
            --efi-boot boot/limine-uefi-cd.bin
            -efi-boot-part --efi-boot-image --protective-msdos-label
            -graft-points
            boot/=${TERMUOS_ISO_DIR}/boot
            limine.conf=${TERMUOS_ISO_DIR}/limine.conf
            -o ${TERMUOS_ISO_FILE}

    COMMAND ${CMAKE_COMMAND} -E touch ${_ISO_STAMP}

    DEPENDS
        kernel
        tsys_all
        luna
        ${TERMUOS_LIMINE_CONF}
    COMMENT "ISO termuos.iso"
    VERBATIM
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

add_custom_target(iso DEPENDS ${TERMUOS_ISO_FILE})

# run
add_custom_target(run
    DEPENDS iso disk
    COMMAND ${QEMU_SYSTEM_X86_64}
            -cdrom ${TERMUOS_ISO_FILE}
            -cpu qemu64,+syscall
            -m 125M
            -netdev user,id=net0,hostfwd=tcp::8080-:8080
            -device virtio-net-pci,netdev=net0,disable-modern=on
            -device virtio-gpu-pci
            -audiodev sdl,id=snd
            -device virtio-sound-pci,audiodev=snd
            -drive file=${TERMUOS_DISK_IMG},format=raw,if=ide
            -serial stdio
    USES_TERMINAL
    COMMENT "QEMU TermuOS"
)
