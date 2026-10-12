#include <stdint.h>
#include "sched.h"
#include "../hal/hal_uart.h"

extern void __task_resume(uint32_t sp, uint32_t entry);

static tcb_t    g_tasks[MAX_TASKS];
static uint32_t g_current = 0;
static uint32_t g_count   = 0;

void sched_init(void)
{
    for (uint32_t i = 0; i < MAX_TASKS; i++) {
        g_tasks[i].state = 0;
        g_tasks[i].id    = i;
        g_tasks[i].sp    = 0;
        g_tasks[i].mepc  = 0;
        g_tasks[i].entry = 0;
    }
    g_current = 0;
    g_count   = 0;
}

int sched_create(void (*entry)(void))
{
    if (g_count >= MAX_TASKS) return -1;

    uint32_t idx = g_count;
    tcb_t *t = &g_tasks[idx];

    uintptr_t top = (uintptr_t)(t->stack + TASK_STACK_SIZE);
    top &= ~0xFUL;

    uintptr_t frame = top - 128;

    uint32_t *fp = (uint32_t *)frame;
    for (int i = 0; i < 32; i++) {
        fp[i] = 0;
    }

    t->sp    = (uint32_t)frame;
    t->mepc  = (uint32_t)entry;
    t->entry = (uint32_t)entry;
    t->state = 1;
    g_count++;
    return (int)idx;
}

void sched_start(void)
{
    if (g_count == 0) return;
    g_current = 0;

    uint32_t sp    = g_tasks[0].sp;
    uint32_t entry = g_tasks[0].entry;

    __task_resume(sp, entry);

    while (1) { __asm__ volatile("wfi"); }
}

uint32_t sched_tick(uint32_t current_sp)
{
    if (g_count < 2) return current_sp;

    /* Save current task's mepc */
    uint32_t cur_mepc;
    __asm__ volatile("csrr %0, mepc" : "=r"(cur_mepc));

    g_tasks[g_current].sp   = current_sp;
    g_tasks[g_current].mepc = cur_mepc;

    g_current = (g_current + 1) % g_count;

    /* Load next task's mepc into CSR */
    uint32_t next_mepc = g_tasks[g_current].mepc;
    __asm__ volatile("csrw mepc, %0" : : "r"(next_mepc));

    return g_tasks[g_current].sp;
}

uint32_t sched_current_id(void)
{
    return g_current;
}
