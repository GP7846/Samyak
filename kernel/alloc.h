#ifndef KERNEL_ALLOC_H
#define KERNEL_ALLOC_H

#include <stdint.h>
#include "samyak_config.h"

#define HEAP_BLOCK_SIZE CFG_HEAP_BLOCK_SIZE
#define HEAP_BLOCKS     CFG_HEAP_BLOCKS

void     alloc_init(void);
uint32_t alloc_block(uint32_t task_id);
int      alloc_free(uint32_t task_id, uint32_t ptr);

#endif
