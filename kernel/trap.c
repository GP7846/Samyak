#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../hal/hal_clint.h"
#include "sched.h"
#include "syscall.h"

#define MCAUSE_INT_FLAG 0x80000000UL
#define IRQ_M_TIMER     7UL
#define MCAUSE_ECALL_U  8UL

uint32_t trap_handler(uint32_t mcause, uint32_t mepc, uint32_t sp)
{
    if ((mcause & MCAUSE_INT_FLAG) != 0U) {
        uint32_t code = mcause & ~MCAUSE_INT_FLAG;
        if (code == IRQ_M_TIMER) {
            hal_clint_set_timer_delta(1000000ULL);
            sched_on_tick();
            return sched_tick(sp);
        }
        return sp;
    }

    if (mcause == MCAUSE_ECALL_U) {
        return syscall_dispatch(sp, mepc);
    }

    hal_uart_puts("[FAULT] mcause=");
    hal_uart_puthex(mcause);
    hal_uart_puts(" mepc=");
    hal_uart_puthex(mepc);
    hal_uart_puts(" - killing task\n");

    sched_kill_current();
    return sched_tick(sp);
}
