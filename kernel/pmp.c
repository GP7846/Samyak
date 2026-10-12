#include <stdint.h>
#include "pmp.h"
#include "../hal/hal_uart.h"

#define KERNEL_ADDR 0x2007FFFFUL   /* NAPOT 4MB @ 0x80000000 */
#define UCODE_ADDR  0x201001FFUL   /* NAPOT 4KB @ 0x80400000 */

#define CFG_KERNEL   0x9FUL  /* L=1, NAPOT, R+W+X, M-only */
#define CFG_UCODE    0x1DUL  /* L=0, NAPOT, R+X, U */
#define CFG_TASK_RW  0x1BUL  /* L=0, NAPOT, R+W, U */

static uint32_t g_granularity = 0;

uint32_t pmp_get_granularity(void) { return g_granularity; }

void pmp_init(void)
{
    /* Detect granularity */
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

    /* Set addresses */
    __asm__ volatile("csrw pmpaddr0, %0" : : "r"(KERNEL_ADDR));
    __asm__ volatile("csrw pmpaddr1, %0" : : "r"(UCODE_ADDR));
    __asm__ volatile("csrw pmpaddr2, %0" : : "r"(0UL));
    __asm__ volatile("csrw pmpaddr3, %0" : : "r"(0UL));

    /* Write cfg0: byte0=kernel locked, byte1=ucode, byte2/3=task RW */
    /* Note: writing byte0 with L=1 locks it immediately. */
    uint32_t cfg = CFG_KERNEL | (CFG_UCODE << 8) | (CFG_TASK_RW << 16) | (CFG_TASK_RW << 24);
    __asm__ volatile("csrw pmpcfg0, %0" : : "r"(cfg));

    hal_uart_puts("[PMP] kernel 0x80000000-0x803FFFFF LOCKED (L=1, M-only)\n");
    hal_uart_puts("[PMP] user code 0x80400000-0x80400FFF (RX, U)\n");

    /* --- Demo: try to unlock kernel entry --- */
    uint32_t before, attempted, after;
    __asm__ volatile("csrr %0, pmpcfg0" : "=r"(before));
    attempted = (before & 0xFFFFFF00UL) | 0xDFUL;   /* add U bit to byte0 */
    __asm__ volatile("csrw pmpcfg0, %0" : : "r"(attempted));
    __asm__ volatile("fence" ::: "memory");
    __asm__ volatile("csrr %0, pmpcfg0" : "=r"(after));

    hal_uart_puts("[LOCK] before=");
    hal_uart_puthex(before);
    hal_uart_puts(" attempt=");
    hal_uart_puthex(attempted);
    hal_uart_puts(" after=");
    hal_uart_puthex(after);
    hal_uart_puts("\n");

    if ((after & 0xFFUL) == CFG_KERNEL) {
        hal_uart_puts("[LOCK] held - kernel entry immutable\n");
    } else {
        hal_uart_puts("[LOCK] FAILED - entry changed!\n");
    }
}

void pmp_set_task_regions(uint32_t data_base, uint32_t stack_base)
{
    uint32_t data_addr  = (data_base  >> 2) | 0x1FFUL;  /* 4KB NAPOT */
    uint32_t stack_addr = (stack_base >> 2) | 0x1FFUL;
    __asm__ volatile("csrw pmpaddr2, %0" : : "r"(data_addr));
    __asm__ volatile("csrw pmpaddr3, %0" : : "r"(stack_addr));
}
