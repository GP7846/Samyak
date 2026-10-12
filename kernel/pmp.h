#ifndef KERNEL_PMP_H
#define KERNEL_PMP_H

#include <stdint.h>

void     pmp_init(void);
void     pmp_set_task_region(uint32_t base);
uint32_t pmp_get_granularity(void);

#endif
