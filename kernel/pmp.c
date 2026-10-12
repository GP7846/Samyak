#include <stdint.h>
#include "pmp.h"
#include "../hal/hal_uart.h"

#define UCODE_ADDR  0x201001FFUL   /* NAPOT 4KB @ 0x80400000 */

#define CFG_RX   0x1DUL   /* L=0, NAPOT, R+X, U */
#define CFG_RW   0x1BUL   /* L=0, NAPOT, R+W, U */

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

    /* PMP0: user code region, R+X, U-mode. No kernel entry — U-mode cannot
       reach kernel memory because no PMP entry grants access to it. */
    __asm__ volatile("csrw pmpaddr0, %0" : : "r"(UCODE_ADDR));
    __asm__ volatile("csrw pmpcfg0, %0" : : "r"(CFG_RX));

    hal_uart_puts("[PMP] user code 0x80400000-0x80400FFF (RX, U)\n");
    hal_uart_puts("[PMP] kernel memory outside all PMP regions - U-mode denied\n");
    hal_uart_puts("[PMP] init done\n");
}

void pmp_set_task_regions(uint32_t data_base, uint32_t stack_base)
{
    uint32_t data_addr  = (data_base  >> 2) | 0x1FFUL;
    uint32_t stack_addr = (stack_base >> 2) | 0x1FFUL;

    uint32_t cfg = CFG_RX | (CFG_RW << 8) | (CFG_RW << 16);

    /* Disable entries 1-2 before update, then re-enable */
    __asm__ volatile("csrw pmpcfg0, %0" : : "r"(CFG_RX));
    __asm__ volatile("csrw pmpaddr1, %0" : : "r"(data_addr));
    __asm__ volatile("csrw pmpaddr2, %0" : : "r"(stack_addr));
    __asm__ volatile("csrw pmpcfg0, %0" : : "r"(cfg));
}
