#ifndef HAL_CLINT_H
#define HAL_CLINT_H

#include <stdint.h>

#define CLINT_BASE          0x02000000UL
#define CLINT_MTIMECMP_LOW  ((volatile uint32_t *)(CLINT_BASE + 0x4000UL))
#define CLINT_MTIMECMP_HIGH ((volatile uint32_t *)(CLINT_BASE + 0x4004UL))
#define CLINT_MTIME_LOW     ((volatile uint32_t *)(CLINT_BASE + 0xBFF8UL))
#define CLINT_MTIME_HIGH    ((volatile uint32_t *)(CLINT_BASE + 0xBFFCUL))

#define CLINT_TIMER_FREQ    10000000ULL

void     hal_clint_init(void);
uint64_t hal_clint_get_time(void);
void     hal_clint_set_timer_delta(uint64_t delta_ticks);

#endif
