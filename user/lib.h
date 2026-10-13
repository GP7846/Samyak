#ifndef USER_LIB_H
#define USER_LIB_H

#include <stdint.h>

uint32_t task_getpid(void);
void     task_exit(void);
void     task_yield(void);
void     task_sleep(uint32_t ticks);

uint32_t time_now(void);

int      msg_send(uint32_t target, const void *ptr, uint32_t size);
int      msg_recv(uint32_t *from, uint32_t *ptr, uint32_t *size);

void     print(const char *s);
void     print_hex(uint32_t v);
void     print_dec(uint32_t v);

void    *mem_alloc(void);
int      mem_free(void *ptr);

int      task_spawn(uint32_t template_id, uint8_t priority);

uint32_t peek_u32(uint32_t addr);

#endif
