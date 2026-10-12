#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../hal/hal_clint.h"
#include "pmp.h"
#include "sched.h"
#include "syscall.h"
#include "ipc.h"
#include "alloc.h"

extern void trap_entry(void);
extern void selftest_run(void);

__attribute__((section(".user.text")))
static uint32_t u_call1(uint32_t n, uint32_t a)
{
    register uint32_t a0 __asm__("a0") = a;
    register uint32_t a7 __asm__("a7") = n;
    __asm__ volatile("ecall" : "+r"(a0) : "r"(a7) : "memory");
    return a0;
}

__attribute__((section(".user.text")))
static uint32_t u_call2(uint32_t n, uint32_t a, uint32_t b)
{
    register uint32_t a0 __asm__("a0") = a;
    register uint32_t a1 __asm__("a1") = b;
    register uint32_t a7 __asm__("a7") = n;
    __asm__ volatile("ecall" : "+r"(a0) : "r"(a1), "r"(a7) : "memory");
    return a0;
}

__attribute__((section(".user.rodata")))
static const char w_msg[] = "W\n";

__attribute__((section(".user.rodata")))
static const char m_msg[] = "M\n";

__attribute__((section(".user.text")))
static void worker(void)
{
    while (1) {
        u_call1(SYS_PUTS, (uint32_t)(uintptr_t)w_msg);
        u_call1(SYS_SLEEP, 10);
    }
}

__attribute__((section(".user.text")))
static void manager(void)
{
    u_call2(SYS_SPAWN, 0, 1);
    u_call2(SYS_SPAWN, 0, 1);

    while (1) {
        u_call1(SYS_PUTS, (uint32_t)(uintptr_t)m_msg);
        u_call1(SYS_SLEEP, 15);
    }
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

    /* Run tests before real work */
    selftest_run();

    /* Reset state cleanly for the real boot */
    sched_init();
    ipc_init();
    alloc_init();

    sched_register_template(worker, 1);

    sched_create(manager, 0);
    sched_create(task_idle, 31);

    hal_clint_init();
    enable_interrupts();

    hal_uart_puts("Runtime demo:\n");
    sched_start();

    while (1) { __asm__ volatile("wfi"); }
}
