#include <stdint.h>
#include "power.h"

static uint32_t g_total_ticks = 0;
static uint32_t g_idle_ticks  = 0;
static uint32_t g_state       = 0;

void power_init(void)
{
    g_total_ticks = 0;
    g_idle_ticks  = 0;
    g_state       = 0;
}

void power_on_tick(uint32_t any_task_ready)
{
    g_total_ticks++;
    if (!any_task_ready) {
        g_idle_ticks++;
        g_state = 1;
    } else {
        g_state = 0;
    }
}

uint32_t power_total_ticks(void) { return g_total_ticks; }
uint32_t power_idle_ticks(void)  { return g_idle_ticks; }
uint32_t power_current_state(void) { return g_state; }
