#include <stdint.h>
#include "sched.h"
#include "pmp.h"
#include "../hal/hal_uart.h"
#include "../hal/hal_clint.h"

extern void __task_resume(uint32_t sp, uint32_t entry);

static tcb_t    g_tasks[MAX_TASKS];
static uint32_t g_ready_bitmap = 0;
static uint32_t g_prio_bitmap  = 0;
static uint32_t g_ready_by_prio[32] = {0};
static uint32_t g_alive_count  = 0;
static uint32_t g_current      = 0;
static uint32_t g_count        = 0;
static uint32_t g_tick         = 0;

static const uint32_t g_user_data[MAX_TASKS] = {
    0x80500000, 0x80504000, 0x80508000, 0x8050C000,
    0x80510000, 0x80514000, 0x80518000, 0x8051C000,
};
static const uint32_t g_user_stack[MAX_TASKS] = {
    0x80502000, 0x80506000, 0x8050A000, 0x8050E000,
    0x80512000, 0x80516000, 0x8051A000, 0x8051E000,
};
static const uint32_t g_user_stack_top[MAX_TASKS] = {
    0x80503000, 0x80507000, 0x8050B000, 0x8050F000,
    0x80513000, 0x80517000, 0x8051B000, 0x8051F000,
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

void sched_init(void)
{
    for (uint32_t i = 0; i < MAX_TASKS; i++) {
        g_tasks[i].state     = TASK_DEAD;
        g_tasks[i].id        = i;
        g_tasks[i].sp        = 0;
        g_tasks[i].mepc      = 0;
        g_tasks[i].wake_tick = 0;
        g_tasks[i].priority  = 255;
    }
    for (uint32_t p = 0; p < 32; p++) g_ready_by_prio[p] = 0;
    g_ready_bitmap = 0;
    g_prio_bitmap  = 0;
    g_alive_count  = 0;
    g_current      = 0;
    g_count        = 0;
    g_tick         = 0;
}

int sched_create(void (*entry)(void), uint8_t priority)
{
    if (g_count >= MAX_TASKS) return -1;
    if (priority >= 32) return -1;

    uint32_t idx = g_count;
    tcb_t *t = &g_tasks[idx];

    uintptr_t top   = g_user_stack_top[idx];
    uintptr_t frame = top - 128;
    uint32_t *fp = (uint32_t *)frame;
    for (int i = 0; i < 32; i++) fp[i] = 0;

    t->sp        = (uint32_t)frame;
    t->mepc      = (uint32_t)entry;
    t->priority  = priority;
    t->state     = TASK_READY;
    t->wake_tick = 0;

    g_ready_bitmap            |= (1UL << idx);
    g_ready_by_prio[priority] |= (1UL << idx);
    g_prio_bitmap             |= (1UL << priority);
    g_alive_count++;

    g_count++;
    return (int)idx;
}

void sched_start(void)
{
    if (g_count == 0) return;
    uint32_t idx = ctz32(g_ready_bitmap);
    g_current = idx;
    pmp_set_task_regions(g_user_data[idx], g_user_stack[idx]);
    __task_resume(g_tasks[idx].sp, g_tasks[idx].mepc);
    while (1) { __asm__ volatile("wfi"); }
}

void sched_kill_current(void)
{
    uint32_t i = g_current;
    if (g_tasks[i].state == TASK_DEAD) return;

    uint8_t p = g_tasks[i].priority;

    g_tasks[i].state = TASK_DEAD;
    g_ready_bitmap     &= ~(1UL << i);
    g_ready_by_prio[p] &= ~(1UL << i);
    g_alive_count--;

    if (g_ready_by_prio[p] == 0) {
        g_prio_bitmap &= ~(1UL << p);
    }
}

static void remove_from_ready(uint32_t i, uint8_t p)
{
    g_ready_bitmap     &= ~(1UL << i);
    g_ready_by_prio[p] &= ~(1UL << i);
    if (g_ready_by_prio[p] == 0) {
        g_prio_bitmap &= ~(1UL << p);
    }
}

static void add_to_ready(uint32_t i, uint8_t p)
{
    g_tasks[i].state = TASK_READY;
    g_ready_bitmap     |= (1UL << i);
    g_ready_by_prio[p] |= (1UL << i);
    g_prio_bitmap      |= (1UL << p);
}

void sched_sleep_current(uint32_t ticks)
{
    uint32_t i = g_current;
    if (g_tasks[i].state != TASK_READY) return;
    uint8_t p = g_tasks[i].priority;
    g_tasks[i].wake_tick = g_tick + ticks;
    g_tasks[i].state     = TASK_SLEEPING;
    remove_from_ready(i, p);
}

void sched_block_current(void)
{
    uint32_t i = g_current;
    if (g_tasks[i].state != TASK_READY) return;
    uint8_t p = g_tasks[i].priority;
    g_tasks[i].state = TASK_BLOCKED;
    remove_from_ready(i, p);
}

void sched_wake_task(uint32_t id)
{
    if (id >= g_count) return;
    if (g_tasks[id].state != TASK_BLOCKED) return;
    uint8_t p = g_tasks[id].priority;
    add_to_ready(id, p);
}

uint32_t sched_current_id(void) { return g_current; }
uint32_t sched_alive_count(void) { return g_alive_count; }
uint32_t sched_get_tick(void) { return g_tick; }

static void enter_idle(void)
{
    hal_uart_puts("[IDLE] all tasks dead - CPU halting\n");
    __asm__ volatile("csrw mie, zero");
    uint32_t mstatus_val;
    __asm__ volatile("csrr %0, mstatus" : "=r"(mstatus_val));
    mstatus_val |= (1UL << 3);
    __asm__ volatile("csrw mstatus, %0" : : "r"(mstatus_val));
    while (1) { __asm__ volatile("wfi"); }
}

static void wake_sleeping_tasks(void)
{
    for (uint32_t i = 0; i < g_count; i++) {
        if (g_tasks[i].state == TASK_SLEEPING &&
            g_tasks[i].wake_tick <= g_tick) {
            add_to_ready(i, g_tasks[i].priority);
        }
    }
}

void sched_on_tick(void)
{
    g_tick++;
    wake_sleeping_tasks();
}

uint32_t sched_tick(uint32_t current_sp)
{
    if (g_count == 0) return current_sp;

    /* Save context for any alive task (READY, SLEEPING, BLOCKED) */
    if (g_tasks[g_current].state != TASK_DEAD) {
        uint32_t cur_mepc;
        __asm__ volatile("csrr %0, mepc" : "=r"(cur_mepc));
        g_tasks[g_current].sp   = current_sp;
        g_tasks[g_current].mepc = cur_mepc;
    }

    if (g_alive_count == 0) enter_idle();
    if (g_prio_bitmap == 0) return current_sp;

    uint32_t p = ctz32(g_prio_bitmap);
    if (p >= 32) return current_sp;

    uint32_t group_ready = g_ready_by_prio[p];

    uint32_t next;
    if (g_tasks[g_current].state == TASK_READY &&
        g_tasks[g_current].priority == p) {
        uint32_t after = group_ready & ~((1UL << (g_current + 1)) - 1UL);
        next = (after != 0) ? ctz32(after) : ctz32(group_ready);
    } else {
        next = ctz32(group_ready);
    }

    g_current = next;
    pmp_set_task_regions(g_user_data[g_current], g_user_stack[g_current]);
    __asm__ volatile("csrw mepc, %0" : : "r"(g_tasks[g_current].mepc));
    return g_tasks[g_current].sp;
}
