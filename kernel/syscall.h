#ifndef KERNEL_SYSCALL_H
#define KERNEL_SYSCALL_H

#include <stdint.h>

#define SYS_PUTS  1
#define SYS_YIELD 2
#define SYS_EXIT  3

uint32_t syscall_dispatch(uint32_t sp, uint32_t mepc);

#endif
