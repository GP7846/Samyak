#include "hal_clint.h"

uint64_t hal_clint_get_time(void)
{
    uint32_t hi1, lo, hi2;
    do {
        __asm__ volatile("csrr %0, 0xC81" : "=r"(hi1));
        __asm__ volatile("csrr %0, 0xC01" : "=r"(lo));
        __asm__ volatile("csrr %0, 0xC81" : "=r"(hi2));
    } while (hi1 != hi2);
    return (((uint64_t)hi2) << 32) | (uint64_t)lo;
}

static void write_mtimecmp(uint64_t v)
{
    *CLINT_MTIMECMP_HIGH = 0xFFFFFFFFUL;
    *CLINT_MTIMECMP_LOW  = (uint32_t)(v & 0xFFFFFFFFUL);
    *CLINT_MTIMECMP_HIGH = (uint32_t)(v >> 32);
}

void hal_clint_init(void)
{
    write_mtimecmp(hal_clint_get_time() + CLINT_TICK_CYCLES);
}

void hal_clint_set_timer_delta(uint64_t delta_cycles)
{
    uint64_t next = hal_clint_get_time() + delta_cycles;
    write_mtimecmp(next);
}

void hal_clint_set_timer_ticks(uint32_t ticks)
{
    hal_clint_set_timer_delta((uint64_t)ticks * CLINT_TICK_CYCLES);
}
