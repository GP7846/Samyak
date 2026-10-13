#ifndef KERNEL_POWER_H
#define KERNEL_POWER_H

#include <stdint.h>

void     power_init(void);
void     power_on_tick(uint32_t any_task_ready);

uint32_t power_total_ticks(void);
uint32_t power_idle_ticks(void);
uint32_t power_current_state(void);

#endif
