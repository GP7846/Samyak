#ifndef USER_SYSCALL_H
#define USER_SYSCALL_H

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

static inline uint32_t __sc0(uint32_t n)
{
    register uint32_t a0 __asm__("a0") = 0;
    register uint32_t a7 __asm__("a7") = n;
    __asm__ volatile("ecall" : "+r"(a0) : "r"(a7) : "memory");
    return a0;
}

static inline uint32_t __sc1(uint32_t n, uint32_t a)
{
    register uint32_t a0 __asm__("a0") = a;
    register uint32_t a7 __asm__("a7") = n;
    __asm__ volatile("ecall" : "+r"(a0) : "r"(a7) : "memory");
    return a0;
}

static inline uint32_t __sc2(uint32_t n, uint32_t a, uint32_t b)
{
    register uint32_t a0 __asm__("a0") = a;
    register uint32_t a1 __asm__("a1") = b;
    register uint32_t a7 __asm__("a7") = n;
    __asm__ volatile("ecall" : "+r"(a0) : "r"(a1), "r"(a7) : "memory");
    return a0;
}

static inline uint32_t __sc3(uint32_t n, uint32_t a, uint32_t b, uint32_t c)
{
    register uint32_t a0 __asm__("a0") = a;
    register uint32_t a1 __asm__("a1") = b;
    register uint32_t a2 __asm__("a2") = c;
    register uint32_t a7 __asm__("a7") = n;
    __asm__ volatile("ecall" : "+r"(a0) : "r"(a1), "r"(a2), "r"(a7) : "memory");
    return a0;
}

#endif
