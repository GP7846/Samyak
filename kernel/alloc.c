#include <stdint.h>
#include "alloc.h"
#include "sched.h"
#include "samyak_config.h"

static uint32_t g_free_bitmap[CFG_MAX_TASKS];

static const uint8_t debruijn32[32] = {
    0,  1, 28,  2, 29, 14, 24,  3, 30, 22, 20, 15, 25, 17,  4,  8,
    31, 27, 13, 23, 21, 19, 16,  7, 26, 12, 18,  6, 11,  5, 10,  9
};

static inline uint32_t ctz32(uint32_t v)
{
    if (v == 0) return 32;
    uint32_t isolated = v & (~v + 1U);
    uint32_t hash = (isolated * 0x077CB531U) >> 27;
    return debruijn32[hash];
}

void alloc_init(void)
{
    for (uint32_t i = 0; i < CFG_MAX_TASKS; i++) {
        g_free_bitmap[i] = (CFG_HEAP_BLOCKS >= 32) ? 0xFFFFFFFFUL
                          : ((1UL << CFG_HEAP_BLOCKS) - 1UL);
    }
}

uint32_t alloc_block(uint32_t task_id)
{
    if (task_id >= CFG_MAX_TASKS) return 0;
    uint32_t bm = g_free_bitmap[task_id];
    if (bm == 0) return 0;
    uint32_t idx = ctz32(bm);
    g_free_bitmap[task_id] = bm & ~(1UL << idx);
    return CFG_TASK_DATA_BASE(task_id) + idx * CFG_HEAP_BLOCK_SIZE;
}

int alloc_free(uint32_t task_id, uint32_t ptr)
{
    if (task_id >= CFG_MAX_TASKS) return -1;
    uint32_t base = CFG_TASK_DATA_BASE(task_id);
    if (ptr < base) return -1;
    uint32_t offset = ptr - base;
    if (offset >= CFG_HEAP_BLOCKS * CFG_HEAP_BLOCK_SIZE) return -1;
    if ((offset % CFG_HEAP_BLOCK_SIZE) != 0) return -1;
    uint32_t idx = offset / CFG_HEAP_BLOCK_SIZE;
    g_free_bitmap[task_id] |= (1UL << idx);
    return 0;
}
