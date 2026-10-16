#include <stdint.h>
#include "pmp.h"
#include "samyak_config.h"
#include "../hal/hal_uart.h"

#define CFG_RX   0x1DUL
#define CFG_RW   0x1BUL

static uint32_t g_granularity = 0;

uint32_t pmp_get_granularity(void) { return g_granularity; }

static uint32_t napot(uint32_t base, uint32_t size)
{
    return (base >> 2) | CFG_NAPOT_BITS(size);
}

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

    hal_uart_puts("[PMP] profile=");
    hal_uart_puts(CFG_PROFILE_NAME);
    hal_uart_puts(" G=");
    hal_uart_puthex(g_granularity);
    hal_uart_puts("\n");

    /* User code: always 4 KB NAPOT at 0x80400000 */
    uint32_t ucode = (CFG_USER_CODE_BASE >> 2) | 0x1FFUL;
    __asm__ volatile("csrw pmpaddr0, %0" : : "r"(ucode));
    __asm__ volatile("csrw pmpcfg0, %0" : : "r"(CFG_RX));

    hal_uart_puts("[PMP] code 0x80400000-0x80400FFF RX+U\n");
    hal_uart_puts("[PMP] kernel outside PMP (U denied)\n");
    hal_uart_puts("[PMP] init done\n");
}

void pmp_set_task_regions(uint32_t data_base, uint32_t stack_base)
{
    uint32_t data_addr  = napot(data_base,  CFG_TASK_DATA_SIZE);
    uint32_t stack_addr = napot(stack_base, CFG_TASK_STACK_SIZE);
    uint32_t cfg = CFG_RX | (CFG_RW << 8) | (CFG_RW << 16);

    __asm__ volatile("csrw pmpcfg0, %0" : : "r"(CFG_RX));
    __asm__ volatile("csrw pmpaddr1, %0" : : "r"(data_addr));
    __asm__ volatile("csrw pmpaddr2, %0" : : "r"(stack_addr));
    __asm__ volatile("csrw pmpcfg0, %0" : : "r"(cfg));
}
