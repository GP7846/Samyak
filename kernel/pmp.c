#include <stdint.h>
#include "pmp.h"
#include "../hal/hal_uart.h"

#define USER_CODE_BASE 0x80400000UL
#define USER_CODE_ADDR ((USER_CODE_BASE >> 2) | 0x1FFUL)  /* 4KB NAPOT */

#define CFG_CODE_RX 0x1DUL   /* NAPOT, R+X, U-mode */
#define CFG_RW_U    0x1BUL   /* NAPOT, R+W, U-mode */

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

    /* PMP0 = user code, R+X, U. PMP1/2 set on task switch. */
    __asm__ volatile("csrw pmpaddr0, %0" : : "r"(USER_CODE_ADDR));
    __asm__ volatile("csrw pmpcfg0, %0" : : "r"(CFG_CODE_RX));

    hal_uart_puts("[PMP] code region 0x80400000-0x80400FFF (RX, U)\n");
    hal_uart_puts("[PMP] init done\n");
}

void pmp_set_task_regions(uint32_t data_base, uint32_t stack_base)
{
    /* PMP1: data (4KB NAPOT, RW, U). PMP2: stack (4KB NAPOT, RW, U). */
    uint32_t data_addr  = (data_base  >> 2) | 0xFFUL;
    uint32_t stack_addr = (stack_base >> 2) | 0xFFUL;

    uint32_t cfg = CFG_CODE_RX | (CFG_RW_U << 8) | (CFG_RW_U << 16);

    /* Disable PMP1/2 temporarily, then commit */
    __asm__ volatile("csrw pmpcfg0, %0" : : "r"(CFG_CODE_RX));
    __asm__ volatile("csrw pmpaddr1, %0" : : "r"(data_addr));
    __asm__ volatile("csrw pmpaddr2, %0" : : "r"(stack_addr));
    __asm__ volatile("csrw pmpcfg0, %0" : : "r"(cfg));
}
