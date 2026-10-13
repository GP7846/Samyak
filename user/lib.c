#include "lib.h"
#include "syscall.h"

__attribute__((section(".user.text")))
uint32_t task_getpid(void) { return __sc0(SYS_GETPID); }

__attribute__((section(".user.text")))
void task_exit(void) { __sc0(SYS_EXIT); while (1) { } }

__attribute__((section(".user.text")))
void task_yield(void) { __sc0(SYS_YIELD); }

__attribute__((section(".user.text")))
void task_sleep(uint32_t ticks) { __sc1(SYS_SLEEP, ticks); }

__attribute__((section(".user.text")))
uint32_t time_now(void) { return __sc0(SYS_TIME); }

__attribute__((section(".user.text")))
int msg_send(uint32_t target, const void *ptr, uint32_t size)
{
    uint32_t r = __sc3(SYS_SEND, target, (uint32_t)(uintptr_t)ptr, size);
    return (int32_t)r;
}

__attribute__((section(".user.text")))
int msg_recv(uint32_t *from, uint32_t *ptr, uint32_t *size)
{
    register uint32_t a0 __asm__("a0") = 0;
    register uint32_t a1 __asm__("a1") = 0;
    register uint32_t a2 __asm__("a2") = 0;
    register uint32_t a7 __asm__("a7") = SYS_RECV;
    __asm__ volatile("ecall" : "+r"(a0), "+r"(a1), "+r"(a2) : "r"(a7) : "memory");
    if ((int32_t)a0 < 0) return -1;
    *from = a0;
    *ptr  = a1;
    *size = a2;
    return 0;
}

__attribute__((section(".user.text")))
void print(const char *s) { __sc1(SYS_PUTS, (uint32_t)(uintptr_t)s); }

__attribute__((section(".user.text")))
void print_hex(uint32_t v)
{
    char buf[11];
    const char *h = "0123456789ABCDEF";
    buf[0] = '0'; buf[1] = 'x';
    for (int i = 0; i < 8; i++) {
        buf[2 + i] = h[(v >> (28 - i * 4)) & 0xF];
    }
    buf[10] = 0;
    print(buf);
}

__attribute__((section(".user.text")))
void print_dec(uint32_t v)
{
    char buf[12];
    char tmp[10];
    uint32_t n = 0;
    if (v == 0) {
        buf[0] = '0'; buf[1] = 0;
        print(buf);
        return;
    }
    while (v > 0 && n < 10) {
        tmp[n++] = (char)('0' + (v % 10));
        v /= 10;
    }
    for (uint32_t i = 0; i < n; i++) buf[i] = tmp[n - 1 - i];
    buf[n] = 0;
    print(buf);
}

__attribute__((section(".user.text")))
void *mem_alloc(void)
{
    return (void *)(uintptr_t)__sc0(SYS_ALLOC);
}

__attribute__((section(".user.text")))
int mem_free(void *ptr)
{
    return (int32_t)__sc1(SYS_FREE, (uint32_t)(uintptr_t)ptr);
}

__attribute__((section(".user.text")))
int task_spawn(uint32_t template_id, uint8_t priority)
{
    return (int32_t)__sc2(SYS_SPAWN, template_id, priority);
}

__attribute__((section(".user.text")))
uint32_t peek_u32(uint32_t addr) { return __sc1(SYS_PEEK_U32, addr); }
