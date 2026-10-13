#include <stdint.h>
#include "ipc.h"
#include "sched.h"

static ipc_queue_t g_queues[MAX_TASKS];

void ipc_init(void)
{
    for (uint32_t i = 0; i < MAX_TASKS; i++) {
        g_queues[i].head = 0;
        g_queues[i].tail = 0;
    }
}

int ipc_send(uint32_t from, uint32_t to, uint32_t ptr, uint32_t size)
{
    if (to >= MAX_TASKS) return -1;
    if (!sched_is_alive(to)) return -1;
    ipc_queue_t *q = &g_queues[to];
    uint32_t next = (q->head + 1) % IPC_QUEUE_DEPTH;
    if (next == q->tail) return -1;   /* queue full */

    q->msgs[q->head].from = from;
    q->msgs[q->head].ptr  = ptr;
    q->msgs[q->head].size = size;
    q->head = next;

    /* Wake receiver if it was blocked waiting */
    sched_wake_task(to);
    return 0;
}

int ipc_recv(uint32_t me, uint32_t *from, uint32_t *ptr, uint32_t *size)
{
    if (me >= MAX_TASKS) return -1;
    ipc_queue_t *q = &g_queues[me];
    if (q->head == q->tail) return -1;   /* empty */
    *from = q->msgs[q->tail].from;
    *ptr  = q->msgs[q->tail].ptr;
    *size = q->msgs[q->tail].size;
    q->tail = (q->tail + 1) % IPC_QUEUE_DEPTH;
    return 0;
}
