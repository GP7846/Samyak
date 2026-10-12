#ifndef KERNEL_ALLOC_H
#define KERNEL_ALLOC_H

#include <stdint.h>

#define HEAP_BLOCK_SIZE 128
#define HEAP_BLOCKS     32

void     alloc_init(void);
uint32_t alloc_block(uint32_t task_id);
int      alloc_free(uint32_t task_id, uint32_t ptr);

#endif
