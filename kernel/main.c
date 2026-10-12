#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../hal/hal_clint.h"
#include "pmp.h"
#include "sched.h"
#include "syscall.h"
#include "alloc.h"

extern void trap_entry(void);

__attribute__((section(".user.text")))
static uint32_t user_call0(uint32_t n)
{
    register uint32_t a0 __asm__("a0") = 0;
    register uint32_t a7 __asm__("a7") = n;
    __asm__ volatile("ecall" : "+r"(a0) : "r"(a7) : "memory");
    return a0;
}

__attribute__((section(".user.text")))
static uint32_t user_call1(uint32_t n, uint32_t a)
{
    register uint32_t a0 __asm__("a0") = a;
    register uint32_t a7 __asm__("a7") = n;
    __asm__ volatile("ecall" : "+r"(a0) : "r"(a7) : "memory");
    return a0;
}

/* Print 8-hex-digit value + newline. buf must be in task's data region. */
__attribute__((section(".user.text")))
static void print_hex(uint32_t buf, uint32_t v)
{
    char *out = (char *)buf;
    const char *h = "0123456789ABCDEF";
    out[0]='0'; out[1]='x';
    for (int i = 0; i < 8; i++) {
        out[2+i] = h[(v >> (28 - i*4)) & 0xF];
    }
    out[10] = '\n';
    out[11] = 0;
    user_call1(SYS_PUTS, buf);
}

__attribute__((section(".user.text")))
static void task_a(void)
{
    /* A's data region: 0x80500000, size 4KB */
    uint32_t tbuf = 0x80500000UL;

    uint32_t p1 = user_call0(SYS_ALLOC);
    uint32_t p2 = user_call0(SYS_ALLOC);
    uint32_t p3 = user_call0(SYS_ALLOC);

    print_hex(tbuf, p1);
    print_hex(tbuf, p2);
    print_hex(tbuf, p3);

    user_call1(SYS_FREE, p2);           /* free middle */

    uint32_t p4 = user_call0(SYS_ALLOC); /* should reuse p2 */
    print_hex(tbuf, p4);

    user_call1(SYS_EXIT, 0);
    while (1) { }
}

__attribute__((section(".user.text")))
static void task_b(void)
{
    uint32_t tbuf = 0x80504000UL;   /* B's data region */

    uint32_t p1 = user_call0(SYS_ALLOC);
    print_hex(tbuf, p1);   /* should be 0x80504000, in B's region */

    user_call1(SYS_EXIT, 0);
    while (1) { }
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
    alloc_init();

    sched_create(task_a, 0);
    sched_create(task_b, 0);

    hal_clint_init();
    enable_interrupts();

    hal_uart_puts("Heap alloc demo: A alloc 3, free middle, alloc 1 -> reuse. B alloc 1.\n");
    sched_start();

    while (1) { __asm__ volatile("wfi"); }
}
