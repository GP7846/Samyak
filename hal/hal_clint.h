#ifndef HAL_CLINT_H
#define HAL_CLINT_H

#include <stdint.h>

#define CLINT_BASE          0x02000000UL
#define CLINT_MTIMECMP_LOW  ((volatile uint32_t *)(CLINT_BASE + 0x4000UL))
#define CLINT_MTIMECMP_HIGH ((volatile uint32_t *)(CLINT_BASE + 0x4004UL))

/* QEMU virt timer frequency is 10 MHz. 1 system tick = 100 ms = 1,000,000 cycles. */
#define CLINT_TICK_CYCLES   1000000ULL

void     hal_clint_init(void);
uint64_t hal_clint_get_time(void);
void     hal_clint_set_timer_delta(uint64_t delta_cycles);
void     hal_clint_set_timer_ticks(uint32_t ticks);

#endif
