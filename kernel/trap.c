#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../hal/hal_clint.h"

#define MCAUSE_INT_FLAG 0x80000000UL
#define IRQ_M_TIMER     7UL

void trap_handler(uint32_t mcause, uint32_t mepc)
{
    if ((mcause & MCAUSE_INT_FLAG) != 0U) {
        uint32_t code = mcause & ~MCAUSE_INT_FLAG;
        if (code == IRQ_M_TIMER) {
            hal_uart_puts("tick\n");
            hal_clint_set_timer_delta(CLINT_TIMER_FREQ);
        } else {
            hal_uart_puts("[IRQ] unknown code=");
            hal_uart_puthex(code);
            hal_uart_puts("\n");
        }
    } else {
        hal_uart_puts("[PANIC] mcause=");
        hal_uart_puthex(mcause);
        hal_uart_puts(" mepc=");
        hal_uart_puthex(mepc);
        hal_uart_puts("\n");
        while (1) { __asm__ volatile("wfi"); }
    }
}
