#ifndef KERNEL_IPC_H
#define KERNEL_IPC_H

#include <stdint.h>
#include "samyak_config.h"

#define IPC_QUEUE_DEPTH CFG_IPC_QUEUE_DEPTH

typedef struct {
    uint32_t from;
    uint32_t ptr;
    uint32_t size;
} ipc_msg_t;

typedef struct {
    uint32_t  head;
    uint32_t  tail;
    ipc_msg_t msgs[IPC_QUEUE_DEPTH];
} ipc_queue_t;

void ipc_init(void);
int  ipc_send(uint32_t from, uint32_t to, uint32_t ptr, uint32_t size);
int  ipc_recv(uint32_t me, uint32_t *from, uint32_t *ptr, uint32_t *size);

#endif
