#include <stdint.h>
#include "alloc.h"
#include "sched.h"

static uint32_t g_free_bitmap[MAX_TASKS];

/* Each task's data region — 4KB each, matches sched.c */
static const uint32_t g_heap_base[MAX_TASKS] = {
    0x80500000, 0x80504000, 0x80508000, 0x8050C000,
    0x80510000, 0x80514000, 0x80518000, 0x8051C000,
    0x80520000, 0x80524000, 0x80528000, 0x8052C000,
    0x80530000, 0x80534000, 0x80538000, 0x8053C000,
    0x80540000, 0x80544000, 0x80548000, 0x8054C000,
    0x80550000, 0x80554000, 0x80558000, 0x8055C000,
    0x80560000, 0x80564000, 0x80568000, 0x8056C000,
    0x80570000, 0x80574000, 0x80578000, 0x8057C000,
};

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
    for (uint32_t i = 0; i < MAX_TASKS; i++) {
        g_free_bitmap[i] = 0xFFFFFFFFUL;   /* all 32 blocks free */
    }
}

/* O(1): ctz of free bitmap */
uint32_t alloc_block(uint32_t task_id)
{
    if (task_id >= MAX_TASKS) return 0;
    uint32_t bm = g_free_bitmap[task_id];
    if (bm == 0) return 0;

    uint32_t idx = ctz32(bm);
    g_free_bitmap[task_id] = bm & ~(1UL << idx);
    return g_heap_base[task_id] + idx * HEAP_BLOCK_SIZE;
}

/* O(1): validate pointer, clear bit */
int alloc_free(uint32_t task_id, uint32_t ptr)
{
    if (task_id >= MAX_TASKS) return -1;
    uint32_t base = g_heap_base[task_id];
    if (ptr < base) return -1;
    uint32_t offset = ptr - base;
    if (offset >= HEAP_BLOCKS * HEAP_BLOCK_SIZE) return -1;
    if ((offset % HEAP_BLOCK_SIZE) != 0) return -1;

    uint32_t idx = offset / HEAP_BLOCK_SIZE;
    g_free_bitmap[task_id] |= (1UL << idx);
    return 0;
}
