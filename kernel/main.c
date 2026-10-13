#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../hal/hal_clint.h"
#include "pmp.h"
#include "sched.h"
#include "syscall.h"
#include "ipc.h"
#include "alloc.h"
#include "../user/lib.h"

extern void trap_entry(void);
extern void selftest_run(void);

__attribute__((section(".user.rodata")))
static const char msg_worker[] = "worker tick\n";

__attribute__((section(".user.rodata")))
static const char msg_logger[] = "logger tick\n";

__attribute__((section(".user.rodata")))
static const char msg_fault[]  = "fault task starting\n";

__attribute__((section(".user.text")))
static void task_worker(void)
{
    while (1) {
        print(msg_worker);
        task_sleep(10);
    }
}

__attribute__((section(".user.text")))
static void task_logger(void)
{
    while (1) {
        print(msg_logger);
        task_sleep(15);
    }
}

__attribute__((section(".user.text")))
static void task_bad(void)
{
    print(msg_fault);
    task_sleep(5);
    volatile uint32_t *kernel = (volatile uint32_t *)0x80000000UL;
    *kernel = 0xDEADBEEFUL;
    while (1) { }
}

__attribute__((section(".user.text")))
static void task_idle(void)
{
    while (1) { task_yield(); }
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
    selftest_run();

    sched_init();
    ipc_init();
    alloc_init();

    sched_create(task_logger, 0);
    sched_create(task_worker, 1);
    sched_create(task_bad,    2);
    sched_create(task_idle,   31);

    hal_clint_init();
    enable_interrupts();

    hal_uart_puts("libsamyak demo:\n");
    sched_start();

    while (1) { __asm__ volatile("wfi"); }
}
