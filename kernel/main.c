#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../hal/hal_clint.h"
#include "pmp.h"
#include "sched.h"

extern void trap_entry(void);

__attribute__((section(".user.text")))
static void task_a(void)
{
    volatile uint32_t *c = (volatile uint32_t *)0x80500000UL;
    while (1) { (*c)++; }
}

__attribute__((section(".user.text")))
static void task_b(void)
{
    volatile uint32_t *c = (volatile uint32_t *)0x80504000UL;
    uint32_t n = 0;
    while (1) {
        (*c)++;
        n++;
        if (n == 500U) {
            /* Write to own guard page (0x80505000) — no PMP entry → fault */
            volatile uint32_t *guard = (volatile uint32_t *)0x80505000UL;
            *guard = 0xDEADBEEFUL;
        }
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

    hal_uart_puts("Starting stack guard demo...\n");
    sched_start();

    while (1) { __asm__ volatile("wfi"); }
}
