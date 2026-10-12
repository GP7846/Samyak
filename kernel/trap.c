#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../hal/hal_clint.h"
#include "sched.h"

#define MCAUSE_INT_FLAG 0x80000000UL
#define IRQ_M_TIMER     7UL

static uint32_t g_tick_count = 0;

uint32_t trap_handler(uint32_t mcause, uint32_t mepc, uint32_t sp)
{
    if ((mcause & MCAUSE_INT_FLAG) != 0U) {
        uint32_t code = mcause & ~MCAUSE_INT_FLAG;
        if (code == IRQ_M_TIMER) {
            g_tick_count++;
            hal_uart_putc('T');
            hal_clint_set_timer_delta(CLINT_TIMER_FREQ);
            return sched_tick(sp);
        }
        return sp;
    }

    hal_uart_puts("[PANIC] mcause=");
    hal_uart_puthex(mcause);
    hal_uart_puts(" mepc=");
    hal_uart_puthex(mepc);
    hal_uart_puts("\n");
    while (1) { __asm__ volatile("wfi"); }
}
