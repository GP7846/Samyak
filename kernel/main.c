#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../hal/hal_clint.h"
#include "pmp.h"
#include "sched.h"
#include "syscall.h"
#include "ipc.h"

extern void trap_entry(void);

/* ---- syscall helpers in U-mode ---- */

__attribute__((section(".user.text")))
static uint32_t sys_puts(uint32_t ptr)
{
    register uint32_t a0 __asm__("a0") = ptr;
    register uint32_t a7 __asm__("a7") = SYS_PUTS;
    __asm__ volatile("ecall" : "+r"(a0) : "r"(a7) : "memory");
    return a0;
}

__attribute__((section(".user.text")))
static uint32_t sys_send(uint32_t target, uint32_t ptr, uint32_t size)
{
    register uint32_t a0 __asm__("a0") = target;
    register uint32_t a1 __asm__("a1") = ptr;
    register uint32_t a2 __asm__("a2") = size;
    register uint32_t a7 __asm__("a7") = SYS_SEND;
    __asm__ volatile("ecall" : "+r"(a0) : "r"(a1), "r"(a2), "r"(a7) : "memory");
    return a0;
}

__attribute__((section(".user.text")))
static int sys_recv(uint32_t *from, uint32_t *ptr, uint32_t *size)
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

/* ---- user data buffers ---- */

static const char ping[] __attribute__((section(".user.data"))) = "PING";
static const char pong[] __attribute__((section(".user.data"))) = "PONG";

__attribute__((section(".user.text")))
static void task_a(void)
{
    while (1) {
        sys_send(1, (uint32_t)ping, 5);
        for (volatile int i = 0; i < 400000; i++) { }

        uint32_t from, ptr, size;
        if (sys_recv(&from, &ptr, &size) == 0) {
            sys_puts(ptr);
        }
        for (volatile int i = 0; i < 400000; i++) { }
    }
}

__attribute__((section(".user.text")))
static void task_b(void)
{
    while (1) {
        uint32_t from, ptr, size;
        if (sys_recv(&from, &ptr, &size) == 0) {
            sys_puts(ptr);
            sys_send(0, (uint32_t)pong, 5);
        }
        for (volatile int i = 0; i < 400000; i++) { }
    }
}

/* ---- kernel side ---- */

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

    sched_create(task_a);
    sched_create(task_b);

    hal_clint_init();
    enable_interrupts();

    hal_uart_puts("Starting IPC demo...\n");
    sched_start();

    while (1) { __asm__ volatile("wfi"); }
}
