#include <stdint.h>
#include "pmp.h"
#include "../hal/hal_uart.h"

/* RISC-V PMP configuration byte:
 * bit 7 = L (lock)
 * bit 6-5 = reserved
 * bit 4-3 = A (address matching mode)
 * bit 2 = X (execute)
 * bit 1 = W (write)
 * bit 0 = R (read)
 */

static uint32_t g_granularity = 0;

uint32_t pmp_get_granularity(void)
{
    return g_granularity;
}

static uint32_t detect_granularity(void)
{
    uint32_t saved_addr;
    uint32_t test;

    /* Save current pmpaddr0 */
    __asm__ volatile("csrr %0, pmpaddr0" : "=r"(saved_addr));

    /* Write all ones */
    __asm__ volatile("csrw pmpaddr0, %0" : : "r"(0xFFFFFFFFUL));

    /* Read back */
    __asm__ volatile("csrr %0, pmpaddr0" : "=r"(test));

    /* Restore */
    __asm__ volatile("csrw pmpaddr0, %0" : : "r"(saved_addr));

    /* Lowest set bit position = granularity */
    if (test == 0) return 0;
    for (uint32_t i = 0; i < 32; i++) {
        if ((test & (1UL << i)) != 0U) {
            return i;
        }
    }
    return 0;
}

void pmp_init(void)
{
    g_granularity = detect_granularity();

    hal_uart_puts("[PMP] granularity G = ");
    hal_uart_puthex(g_granularity);
    hal_uart_puts("\n");

    /* Region minimum size = 2^(G+2) bytes */
    uint32_t min_size = 1UL << (g_granularity + 2U);
    hal_uart_puts("[PMP] min region size = ");
    hal_uart_puthex(min_size);
    hal_uart_puts(" bytes\n");

    hal_uart_puts("[PMP] init done\n");
}
