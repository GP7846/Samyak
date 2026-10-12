#ifndef KERNEL_SCHED_H
#define KERNEL_SCHED_H

#include <stdint.h>

#define MAX_TASKS       4
#define TASK_STACK_SIZE 2048

typedef struct {
    uint32_t sp;
    uint32_t mepc;
    uint32_t entry;
    uint32_t id;
    uint8_t  state;
    uint8_t  pad[3];
    uint8_t  stack[TASK_STACK_SIZE] __attribute__((aligned(16)));
} tcb_t;

void     sched_init(void);
int      sched_create(void (*entry)(void));
void     sched_start(void);
uint32_t sched_tick(uint32_t current_sp);
uint32_t sched_current_id(void);

#endif
