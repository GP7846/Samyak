#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../hal/hal_clint.h"
#include "pmp.h"
#include "sched.h"
#include "syscall.h"
#include "ipc.h"

extern void trap_entry(void);

__attribute__((section(".user.text")))
static uint32_t user_call3(uint32_t n, uint32_t a0, uint32_t a1, uint32_t a2)
{
    register uint32_t r_a0 __asm__("a0") = a0;
    register uint32_t r_a1 __asm__("a1") = a1;
    register uint32_t r_a2 __asm__("a2") = a2;
    register uint32_t r_a7 __asm__("a7") = n;
    __asm__ volatile("ecall" : "+r"(r_a0) : "r"(r_a1), "r"(r_a2), "r"(r_a7) : "memory");
    return r_a0;
}

__attribute__((section(".user.text")))
static uint32_t user_call1(uint32_t n, uint32_t a0)
{
    register uint32_t r_a0 __asm__("a0") = a0;
    register uint32_t r_a7 __asm__("a7") = n;
    __asm__ volatile("ecall" : "+r"(r_a0) : "r"(r_a7) : "memory");
    return r_a0;
}

__attribute__((section(".user.text")))
static int user_recv(uint32_t *from, uint32_t *ptr, uint32_t *size)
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

/* Producer task — sends 5 messages to task 1 (consumer) */
__attribute__((section(".user.text")))
static void task_producer(void)
{
    char *buf = (char *)0x80500000UL;
    buf[0]='H'; buf[1]='I'; buf[2]=0;

    for (uint32_t i = 0; i < 5; i++) {
        user_call3(SYS_SEND, 1, (uint32_t)buf, 3);
        user_call1(SYS_SLEEP, 10);   /* 10 ticks = 1 second between sends */
    }
    user_call1(SYS_EXIT, 0);
    while (1) { }
}

/* Consumer task — blocks on recv until message arrives */
__attribute__((section(".user.text")))
static void task_consumer(void)
{
    char *print = (char *)0x80504000UL;
    print[0]='R'; print[1]='X'; print[2]='\n'; print[3]=0;

    while (1) {
        uint32_t from, ptr, size;
        if (user_recv(&from, &ptr, &size) == 0) {
            (void)ptr; (void)size;
            user_call1(SYS_PUTS, (uint32_t)print);
        }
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
    sched_init();
    ipc_init();

    sched_create(task_producer, 0);   /* id=0 */
    sched_create(task_consumer, 0);   /* id=1 */
    sched_create(task_idle, 31);      /* id=2 */

    hal_clint_init();
    enable_interrupts();

    hal_uart_puts("Producer sends 5 msgs, consumer blocks until received.\n");
    sched_start();

    while (1) { __asm__ volatile("wfi"); }
}
