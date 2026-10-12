#ifndef HAL_UART_H
#define HAL_UART_H

#include <stdint.h>

void hal_uart_init(void);
void hal_uart_putc(char c);
void hal_uart_puts(const char *s);
void hal_uart_puthex(uint32_t v);

#endif
