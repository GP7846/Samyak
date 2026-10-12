#include <stdint.h>
#include "pmp.h"
#include "../hal/hal_uart.h"

#define USER_CODE_BASE 0x80400000UL
#define USER_CODE_ADDR ((USER_CODE_BASE >> 2) | 0x1FFUL)  /* 4KB NAPOT */
#define CFG_CODE_RX    0x1DUL                              /* NAPOT, R+X, U */
#define CFG_TASK_RW    0x1BUL                              /* NAPOT, R+W, U */

static uint32_t g_granularity = 0;

uint32_t pmp_get_granularity(void) { return g_granularity; }

void pmp_init(void)
{
    uint32_t saved;
    __asm__ volatile("csrr %0, pmpaddr0" : "=r"(saved));
    __asm__ volatile("csrw pmpaddr0, %0" : : "r"(0xFFFFFFFFUL));
    uint32_t test;
    __asm__ volatile("csrr %0, pmpaddr0" : "=r"(test));
    __asm__ volatile("csrw pmpaddr0, %0" : : "r"(saved));

    if (test != 0) {
        for (uint32_t i = 0; i < 32; i++) {
            if ((test & (1UL << i)) != 0U) { g_granularity = i; break; }
        }
    }

    hal_uart_puts("[PMP] granularity G=");
    hal_uart_puthex(g_granularity);
    hal_uart_puts("\n");

    /* Entry 0: user code region (R+X, U). Entry 1: disabled for now. */
    __asm__ volatile("csrw pmpaddr0, %0" : : "r"(USER_CODE_ADDR));
    __asm__ volatile("csrw pmpcfg0, %0" : : "r"(CFG_CODE_RX));

    hal_uart_puts("[PMP] code region 0x80400000-0x80400FFF (RX, U)\n");
    hal_uart_puts("[PMP] init done\n");
}

void pmp_set_task_region(uint32_t base)
{
    uint32_t addr = (base >> 2) | 0x3FFUL;  /* 8KB NAPOT */

    /* Disable entry 1 first, update addr, re-enable both */
    __asm__ volatile("csrw pmpcfg0, %0" : : "r"(CFG_CODE_RX));
    __asm__ volatile("csrw pmpaddr1, %0" : : "r"(addr));
    uint32_t cfg = CFG_CODE_RX | (CFG_TASK_RW << 8);
    __asm__ volatile("csrw pmpcfg0, %0" : : "r"(cfg));
}
