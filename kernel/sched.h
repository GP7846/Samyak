#ifndef KERNEL_SCHED_H
#define KERNEL_SCHED_H

#include <stdint.h>
#include "samyak_config.h"

#define TASK_DEAD     0
#define TASK_READY    1
#define TASK_SLEEPING 2
#define TASK_BLOCKED  3

#define MAX_TASKS       CFG_MAX_TASKS
#define TASK_STACK_SIZE CFG_TASK_STACK_SIZE

typedef struct {
    uint32_t sp;
    uint32_t mepc;
    uint32_t wake_tick;
    uint32_t id;
    uint8_t  priority;
    uint8_t  state;
    uint8_t  pad[2];
} tcb_t;

typedef struct {
    void    (*entry)(void);
    uint8_t   default_priority;
} task_template_t;

#define MAX_TEMPLATES 8

void     sched_init(void);
int      sched_create(void (*entry)(void), uint8_t priority);
int      sched_register_template(void (*entry)(void), uint8_t priority);
int      sched_spawn(uint32_t template_id, uint8_t priority);
void     sched_start(void);
uint32_t sched_tick(uint32_t current_sp);
void     sched_kill(uint32_t id);
void     sched_kill_current(void);
void     sched_sleep_current(uint32_t ticks);
void     sched_block_current(void);
void     sched_wake_task(uint32_t id);
uint32_t sched_current_id(void);
uint32_t sched_alive_count(void);
uint32_t sched_get_tick(void);
void     sched_on_tick(void);
int      sched_is_alive(uint32_t id);

#endif
