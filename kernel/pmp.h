#ifndef KERNEL_PMP_H
#define KERNEL_PMP_H

#include <stdint.h>

void pmp_init(void);
uint32_t pmp_get_granularity(void);

#endif
