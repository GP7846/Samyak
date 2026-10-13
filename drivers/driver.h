#ifndef DRIVER_H
#define DRIVER_H

#include <stdint.h>

#define DRIVER_MAX 16

typedef struct {
    const char *name;
    uint32_t    base;
    uint32_t    device_id;
    uint8_t     initialized;
} driver_t;

void      driver_init(void);
int       driver_register(const char *name, uint32_t base, uint32_t dev_id);
int       driver_count(void);
driver_t *driver_get(int idx);

#endif
