#pragma once
#include <stdint.h>

/*
 * Syscall numbers match the Linux x86-64 ABI so musl can be used
 * without modification.
 */
#define SYS_READ 0
#define SYS_WRITE 1
#define SYS_OPEN 2
#define SYS_CLOSE 3
#define SYS_STAT 4
#define SYS_FSTAT 5
#define SYS_MMAP 9
#define SYS_MUNMAP 11
#define SYS_BRK 12
#define SYS_FB_PRESENT 13
#define SYS_YIELD 24 /* sched_yield */
#define SYS_SLEEP 35 /* nanosleep */
#define SYS_GETPID 39
#define SYS_FB_INFO 50
#define SYS_FB_CLEAR 51
#define SYS_FB_FILL_RECT 52
#define SYS_FB_PUTPIXEL 53
#define SYS_KBD_HASCHAR 54
#define SYS_KBD_GETCHAR 55
#define SYS_MOUSE_GET_STATE 56
#define SYS_SPAWN 57
#define SYS_FB_GETPIXEL 58
#define SYS_MOUSE_SET_BOUNDS 59
#define SYS_EXIT 60
#define SYS_WAIT 61
#define SYS_RTC_READ 62
#define SYS_READDIR 63
#define SYS_FB_BLIT 64
#define SYS_TCP_CONNECT 70
#define SYS_TCP_SEND 71
#define SYS_TCP_RECV 72
#define SYS_TCP_CLOSE 73
#define SYS_OB_OPEN 80
#define SYS_OB_CLOSE 81
#define SYS_OB_DUP 82
#define SYS_EVENT_CREATE 83
#define SYS_EVENT_SET 84
#define SYS_EVENT_RESET 85
#define SYS_EVENT_WAIT 86
#define SYS_UPTIME 201
#define SYS_PORT_FIND 300
#define SYS_PORT_SEND 301
#define SYS_PORT_RECEIVE 302
#define SYS_PORT_CREATE 303
#define SYS_PORT_TRYRECEIVE 304
#define SYS_LSDRV 501
#define SYS_PCI_LIST 502

void syscall_init(void);
uint64_t syscall_dispatch(uint64_t num, uint64_t a, uint64_t b, uint64_t c,
                          uint64_t d, uint64_t e, uint64_t f);
