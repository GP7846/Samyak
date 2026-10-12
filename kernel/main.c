#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../hal/hal_clint.h"
#include "pmp.h"
#include "sched.h"
#include "syscall.h"

extern void trap_entry(void);

__attribute__((section(".user.text")))
static uint32_t user_call1(uint32_t n, uint32_t a0)
{
    register uint32_t r_a0 __asm__("a0") = a0;
    register uint32_t r_a7 __asm__("a7") = n;
    __asm__ volatile("ecall" : "+r"(r_a0) : "r"(r_a7) : "memory");
    return r_a0;
}

__attribute__((section(".user.text")))
static uint32_t user_call0(uint32_t n)
{
    register uint32_t r_a0 __asm__("a0") = 0;
    register uint32_t r_a7 __asm__("a7") = n;
    __asm__ volatile("ecall" : "+r"(r_a0) : "r"(r_a7) : "memory");
    return r_a0;
}

__attribute__((section(".user.text")))
static void task_a(void)
{
    char *buf = (char *)0x80500000UL;
    buf[0]='A'; buf[1]='\n'; buf[2]=0;
    while (1) {
        user_call1(SYS_PUTS, (uint32_t)buf);
        user_call1(SYS_SLEEP, 5);
    }
}

__attribute__((section(".user.text")))
static void task_b(void)
{
    char *buf = (char *)0x80504000UL;
    buf[0]='B'; buf[1]='\n'; buf[2]=0;
    while (1) {
        user_call1(SYS_PUTS, (uint32_t)buf);
        user_call1(SYS_SLEEP, 7);
    }
}

__attribute__((section(".user.text")))
static void task_idle(void)
{
    while (1) {
        user_call0(SYS_YIELD);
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

    sched_create(task_a, 0);       /* A: priority 0, sleeps 5 */
    sched_create(task_b, 0);       /* B: priority 0, sleeps 7 */
    sched_create(task_idle, 31);   /* idle task, lowest priority */

    hal_clint_init();
    enable_interrupts();

    hal_uart_puts("Starting sleep demo (A=5, B=7)...\n");
    sched_start();

    while (1) { __asm__ volatile("wfi"); }
}
