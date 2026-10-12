#ifndef KERNEL_PMP_H
#define KERNEL_PMP_H

#include <stdint.h>

void     pmp_init(void);
void     pmp_set_task_regions(uint32_t data_base, uint32_t stack_base);
uint32_t pmp_get_granularity(void);

#endif
