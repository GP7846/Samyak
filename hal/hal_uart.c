#include "hal_uart.h"

#define UART_BASE 0x10000000UL
#define UART_THR  (UART_BASE + 0x00)
#define UART_LSR  (UART_BASE + 0x05)
#define UART_LSR_THRE 0x20

static inline void mmio_write8(uintptr_t addr, uint8_t val)
{
    *(volatile uint8_t *)addr = val;
}

static inline uint8_t mmio_read8(uintptr_t addr)
{
    return *(volatile uint8_t *)addr;
}

void hal_uart_init(void) { }

void hal_uart_putc(char c)
{
    while ((mmio_read8(UART_LSR) & UART_LSR_THRE) == 0) { }
    mmio_write8(UART_THR, (uint8_t)c);
}

void hal_uart_puts(const char *s)
{
    while (*s != '\0') {
        if (*s == '\n') hal_uart_putc('\r');
        hal_uart_putc(*s);
        s++;
    }
}

void hal_uart_puthex(uint32_t v)
{
    static const char hex[] = "0123456789ABCDEF";
    hal_uart_puts("0x");
    for (int i = 28; i >= 0; i -= 4) {
        hal_uart_putc(hex[(v >> i) & 0xF]);
    }
}
