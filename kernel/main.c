#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../hal/hal_clint.h"
#include "pmp.h"
#include "sched.h"
#include "syscall.h"

extern void trap_entry(void);

__attribute__((section(".user.text")))
static uint32_t user_syscall(uint32_t n, uint32_t a)
{
    register uint32_t r_a0 __asm__("a0") = a;
    register uint32_t r_a7 __asm__("a7") = n;
    __asm__ volatile(
        "ecall"
        : "+r"(r_a0)
        : "r"(r_a7)
        : "memory"
    );
    return r_a0;
}

static const char msg_a[] __attribute__((section(".user.data"))) = "Hello from Task A";
static const char msg_b[] __attribute__((section(".user.data"))) = "Hello from Task B";

__attribute__((section(".user.text")))
static void task_a(void)
{
    while (1) {
        user_syscall(SYS_PUTS, (uint32_t)msg_a);
        for (volatile int i = 0; i < 800000; i++) { }
    }
}

__attribute__((section(".user.text")))
static void task_b(void)
{
    while (1) {
        user_syscall(SYS_PUTS, (uint32_t)msg_b);
        for (volatile int i = 0; i < 800000; i++) { }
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

    sched_create(task_a);
    sched_create(task_b);

    hal_clint_init();
    enable_interrupts();

    hal_uart_puts("Starting...\n");
    sched_start();

    while (1) { __asm__ volatile("wfi"); }
}
