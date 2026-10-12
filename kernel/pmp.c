#include <stdint.h>
#include "pmp.h"
#include "../hal/hal_uart.h"

static uint32_t g_granularity = 0;

uint32_t pmp_get_granularity(void) { return g_granularity; }

static uint32_t detect_granularity(void)
{
    uint32_t saved;
    __asm__ volatile("csrr %0, pmpaddr0" : "=r"(saved));
    __asm__ volatile("csrw pmpaddr0, %0" : : "r"(0xFFFFFFFFUL));
    uint32_t test;
    __asm__ volatile("csrr %0, pmpaddr0" : "=r"(test));
    __asm__ volatile("csrw pmpaddr0, %0" : : "r"(saved));
    if (test == 0) return 0;
    for (uint32_t i = 0; i < 32; i++) {
        if ((test & (1UL << i)) != 0U) return i;
    }
    return 0;
}

void pmp_init(void)
{
    g_granularity = detect_granularity();

    hal_uart_puts("[PMP] granularity G = ");
    hal_uart_puthex(g_granularity);
    hal_uart_puts("\n");

    /* Entry 0: user region [0x80400000, 0x80800000), 4 MB, NAPOT, RWX, U-mode */
    /* pmpaddr = (base >> 2) | ((size >> 3) - 1). For 4 MB: 0x7FFFF. */
    uint32_t pmpaddr = (0x80400000UL >> 2) | 0x7FFFFUL;

    /* Config byte: L=0, A=NAPOT(11), X=1, W=1, R=1 = 0x1F */
    uint32_t cfg = 0x0000001FUL;

    __asm__ volatile("csrw pmpaddr0, %0" : : "r"(pmpaddr));
    __asm__ volatile("csrw pmpcfg0, %0" : : "r"(cfg));

    uint32_t verify_addr, verify_cfg;
    __asm__ volatile("csrr %0, pmpaddr0" : "=r"(verify_addr));
    __asm__ volatile("csrr %0, pmpcfg0" : "=r"(verify_cfg));

    hal_uart_puts("[PMP] pmpaddr0=");
    hal_uart_puthex(verify_addr);
    hal_uart_puts(" cfg0=");
    hal_uart_puthex(verify_cfg);
    hal_uart_puts("\n");
    hal_uart_puts("[PMP] user region 0x80400000-0x80800000 U-mode RWX\n");
    hal_uart_puts("[PMP] init done\n");
}
