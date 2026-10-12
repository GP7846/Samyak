#include "hal_clint.h"

uint64_t hal_clint_get_time(void)
{
    uint32_t hi1, lo, hi2;
    do {
        hi1 = *CLINT_MTIME_HIGH;
        lo  = *CLINT_MTIME_LOW;
        hi2 = *CLINT_MTIME_HIGH;
    } while (hi1 != hi2);
    return (((uint64_t)hi2) << 32) | (uint64_t)lo;
}

void hal_clint_set_timer_delta(uint64_t delta_ticks)
{
    uint64_t next = hal_clint_get_time() + delta_ticks;
    *CLINT_MTIMECMP_HIGH = 0xFFFFFFFFUL;
    *CLINT_MTIMECMP_LOW  = (uint32_t)(next & 0xFFFFFFFFUL);
    *CLINT_MTIMECMP_HIGH = (uint32_t)(next >> 32);
}

void hal_clint_init(void)
{
    hal_clint_set_timer_delta(CLINT_TIMER_FREQ);
}
