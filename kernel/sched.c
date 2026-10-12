#include <stdint.h>
#include "sched.h"
#include "pmp.h"
#include "../hal/hal_uart.h"

extern void __task_resume(uint32_t sp, uint32_t entry);

static tcb_t    g_tasks[MAX_TASKS];
static uint32_t g_current = 0;
static uint32_t g_count   = 0;

static const uint32_t g_user_data[MAX_TASKS] = {
    0x80500000, 0x80504000, 0x80508000, 0x8050C000,
};
static const uint32_t g_user_stack[MAX_TASKS] = {
    0x80502000, 0x80506000, 0x8050A000, 0x8050E000,
};
static const uint32_t g_user_stack_top[MAX_TASKS] = {
    0x80503000, 0x80507000, 0x8050B000, 0x8050F000,
};

void sched_init(void)
{
    for (uint32_t i = 0; i < MAX_TASKS; i++) {
        g_tasks[i].state    = 0;
        g_tasks[i].id       = i;
        g_tasks[i].sp       = 0;
        g_tasks[i].mepc     = 0;
        g_tasks[i].entry    = 0;
        g_tasks[i].priority = 255;
    }
    g_current = 0;
    g_count   = 0;
}

int sched_create(void (*entry)(void), uint8_t priority)
{
    if (g_count >= MAX_TASKS) return -1;
    uint32_t idx = g_count;
    tcb_t *t = &g_tasks[idx];
    uintptr_t top   = g_user_stack_top[idx];
    uintptr_t frame = top - 128;
    uint32_t *fp = (uint32_t *)frame;
    for (int i = 0; i < 32; i++) fp[i] = 0;
    t->sp       = (uint32_t)frame;
    t->mepc     = (uint32_t)entry;
    t->entry    = (uint32_t)entry;
    t->priority = priority;
    t->state    = 1;
    g_count++;
    return (int)idx;
}

void sched_start(void)
{
    if (g_count == 0) return;
    g_current = 0;
    pmp_set_task_regions(g_user_data[0], g_user_stack[0]);
    __task_resume(g_tasks[0].sp, g_tasks[0].entry);
    while (1) { __asm__ volatile("wfi"); }
}

void sched_kill_current(void)
{
    g_tasks[g_current].state = 0;
}

uint32_t sched_current_id(void) { return g_current; }

uint32_t sched_alive_count(void)
{
    uint32_t n = 0;
    for (uint32_t i = 0; i < g_count; i++) {
        if (g_tasks[i].state != 0) n++;
    }
    return n;
}

static void enter_idle(void)
{
    hal_uart_puts("[IDLE] no tasks ready - CPU halting (tickless)\n");
    /* Disable timer interrupt - nothing scheduled */
    __asm__ volatile("csrw mie, zero");
    /* Enable global interrupts so external events can wake us */
    uint32_t mstatus_val;
    __asm__ volatile("csrr %0, mstatus" : "=r"(mstatus_val));
    mstatus_val |= (1UL << 3);
    __asm__ volatile("csrw mstatus, %0" : : "r"(mstatus_val));

    while (1) {
        __asm__ volatile("wfi");
    }
}

uint32_t sched_tick(uint32_t current_sp)
{
    if (g_count == 0) return current_sp;

    uint32_t cur_mepc;
    __asm__ volatile("csrr %0, mepc" : "=r"(cur_mepc));

    if (g_tasks[g_current].state != 0) {
        g_tasks[g_current].sp   = current_sp;
        g_tasks[g_current].mepc = cur_mepc;
    }

    if (sched_alive_count() == 0) {
        enter_idle();
    }

    /* Find best (lowest number = highest priority) alive task */
    uint8_t best_pri = 255;
    for (uint32_t i = 0; i < g_count; i++) {
        if (g_tasks[i].state != 0 && g_tasks[i].priority < best_pri) {
            best_pri = g_tasks[i].priority;
        }
    }

    uint32_t chosen = g_current;
    if (g_tasks[g_current].state != 0 &&
        g_tasks[g_current].priority == best_pri) {
        for (uint32_t k = 1; k < g_count; k++) {
            uint32_t idx = (g_current + k) % g_count;
            if (g_tasks[idx].state != 0 &&
                g_tasks[idx].priority == best_pri) {
                chosen = idx;
                break;
            }
        }
    } else {
        for (uint32_t i = 0; i < g_count; i++) {
            if (g_tasks[i].state != 0 &&
                g_tasks[i].priority == best_pri) {
                chosen = i;
                break;
            }
        }
    }

    g_current = chosen;

    pmp_set_task_regions(g_user_data[g_current], g_user_stack[g_current]);

    __asm__ volatile("csrw mepc, %0" : : "r"(g_tasks[g_current].mepc));
    return g_tasks[g_current].sp;
}
