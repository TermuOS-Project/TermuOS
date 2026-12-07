set(KERNEL_CFLAGS
    -target x86_64-elf
    -ffreestanding
    -fno-stack-protector
    -fno-pic
    -m64
    -mno-red-zone
    -mno-mmx -mno-sse -mno-sse2
    -mcmodel=kernel
    -O2
    -Wall -Wextra
)

set(KERNEL_CXXFLAGS
    ${KERNEL_CFLAGS}
    -fno-exceptions
    -fno-rtti
    -fno-use-cxa-atexit
    -nostdinc++
    -std=c++20
)

set(KERNEL_RUSTFLAGS
    --emit=obj
    -C panic=abort
    -C opt-level=2
    -C relocation-model=static
    -C code-model=kernel
    -C target-feature=-sse,-sse2
    --target x86_64-unknown-none
)
