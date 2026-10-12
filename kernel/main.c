#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../hal/hal_clint.h"
#include "pmp.h"
#include "sched.h"
#include "syscall.h"
#include "ipc.h"
#include "alloc.h"

extern void trap_entry(void);

__attribute__((section(".user.text")))
static uint32_t u_call1(uint32_t n, uint32_t a)
{
    register uint32_t a0 __asm__("a0") = a;
    register uint32_t a7 __asm__("a7") = n;
    __asm__ volatile("ecall" : "+r"(a0) : "r"(a7) : "memory");
    return a0;
}

__attribute__((section(".user.text")))
static uint32_t u_call3(uint32_t n, uint32_t a, uint32_t b, uint32_t c)
{
    register uint32_t a0 __asm__("a0") = a;
    register uint32_t a1 __asm__("a1") = b;
    register uint32_t a2 __asm__("a2") = c;
    register uint32_t a7 __asm__("a7") = n;
    __asm__ volatile("ecall" : "+r"(a0) : "r"(a1), "r"(a2), "r"(a7) : "memory");
    return a0;
}

__attribute__((section(".user.text")))
static int u_recv(uint32_t *from, uint32_t *ptr, uint32_t *size)
{
    register uint32_t a0 __asm__("a0") = 0;
    register uint32_t a1 __asm__("a1") = 0;
    register uint32_t a2 __asm__("a2") = 0;
    register uint32_t a7 __asm__("a7") = SYS_RECV;
    __asm__ volatile("ecall" : "+r"(a0), "+r"(a1), "+r"(a2) : "r"(a7) : "memory");
    if ((int32_t)a0 < 0) return -1;
    *from = a0; *ptr = a1; *size = a2;
    return 0;
}

__attribute__((section(".user.text")))
static uint32_t fmt_u32(char *buf, uint32_t v)
{
    char tmp[10];
    uint32_t n = 0;
    if (v == 0) { buf[0] = '0'; return 1; }
    while (v > 0 && n < 10) { tmp[n++] = '0' + (v % 10); v /= 10; }
    for (uint32_t i = 0; i < n; i++) buf[i] = tmp[n - 1 - i];
    return n;
}

__attribute__((section(".user.text")))
static void task_sensor(void)
{
    uint32_t *value = (uint32_t *)0x80500000UL;
    *value = 100;
    while (1) {
        u_call3(SYS_SEND, 1, (uint32_t)value, sizeof(uint32_t));
        (*value) += 10;
        u_call1(SYS_SLEEP, 10);
    }
}

__attribute__((section(".user.text")))
static void task_processor(void)
{
    uint32_t *out = (uint32_t *)0x80504000UL;
    while (1) {
        uint32_t from, ptr, size;
        if (u_recv(&from, &ptr, &size) == 0) {
            uint32_t v = u_call1(SYS_PEEK_U32, ptr);
            *out = v * 2;
            u_call3(SYS_SEND, 2, (uint32_t)out, sizeof(uint32_t));
        }
    }
}

__attribute__((section(".user.text")))
static void task_logger(void)
{
    char *line = (char *)0x80508000UL;
    while (1) {
        uint32_t from, ptr, size;
        if (u_recv(&from, &ptr, &size) == 0) {
            uint32_t v = u_call1(SYS_PEEK_U32, ptr);
            line[0]='L'; line[1]='=';
            uint32_t n = fmt_u32(line + 2, v);
            line[2+n] = '\n';
            line[3+n] = 0;
            u_call1(SYS_PUTS, (uint32_t)line);
        }
    }
}

__attribute__((section(".user.text")))
static void task_bad(void)
{
    u_call1(SYS_SLEEP, 5);
    volatile uint32_t *kernel = (volatile uint32_t *)0x80000000UL;
    *kernel = 0xDEADBEEFUL;
    while (1) { }
}

__attribute__((section(".user.text")))
static void task_idle(void)
{
    register uint32_t a7 __asm__("a7") = SYS_YIELD;
    while (1) {
        __asm__ volatile("ecall" : : "r"(a7) : "memory");
    }
}

static void enable_interrupts(void)
{
    uint32_t mtvec_val = (uint32_t)&trap_entry;
    __asm__ volatile("csrw mtvec, %0" : : "r"(mtvec_val));

    uint32_t mie_val;
    __asm__ volatile("csrr %0, mie" : "=r"(mie_val));
    mie_val |= (1UL << 7);
    __asm__ volatile("csrw mie, %0" : : "r"(mie_val));

    uint32_t mstatus_val;
    __asm__ volatile("csrr %0, mstatus" : "=r"(mstatus_val));
    mstatus_val |= (1UL << 3);
    __asm__ volatile("csrw mstatus, %0" : : "r"(mstatus_val));
}

void kmain(void)
{
    hal_uart_init();
    hal_uart_puts("Samyak RTOS [OK]\n");

    pmp_init();
    sched_init();
    ipc_init();
    alloc_init();

    sched_create(task_sensor,    0);
    sched_create(task_processor, 0);
    sched_create(task_logger,    1);
    sched_create(task_bad,       2);
    sched_create(task_idle,      31);

    hal_clint_init();
    enable_interrupts();

    hal_uart_puts("System demo: sensor -> processor -> logger\n");
    sched_start();

    while (1) { __asm__ volatile("wfi"); }
}
