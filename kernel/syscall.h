#ifndef KERNEL_SYSCALL_H
#define KERNEL_SYSCALL_H

#include <stdint.h>

#define SYS_PUTS     1
#define SYS_YIELD    2
#define SYS_EXIT     3
#define SYS_SEND     4
#define SYS_RECV     5
#define SYS_SLEEP    6
#define SYS_TIME     7
#define SYS_GETPID   8
#define SYS_ALLOC    9
#define SYS_FREE     10
#define SYS_PEEK_U32 11
#define SYS_SPAWN    12

uint32_t syscall_dispatch(uint32_t sp, uint32_t mepc);

#endif
