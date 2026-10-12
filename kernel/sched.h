#ifndef KERNEL_SCHED_H
#define KERNEL_SCHED_H

#include <stdint.h>

#define MAX_TASKS 32

typedef struct {
    uint32_t sp;
    uint32_t mepc;
    uint32_t id;
    uint8_t  priority;   /* 0 = highest, 31 = lowest */
    uint8_t  state;      /* 0 = dead, 1 = ready */
    uint8_t  pad[2];
} tcb_t;

void     sched_init(void);
int      sched_create(void (*entry)(void), uint8_t priority);
void     sched_start(void);
uint32_t sched_tick(uint32_t current_sp);
void     sched_kill_current(void);
uint32_t sched_current_id(void);
uint32_t sched_alive_count(void);

#endif
