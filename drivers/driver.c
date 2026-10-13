#include "driver.h"

static driver_t g_drivers[DRIVER_MAX];
static int      g_driver_count = 0;

void driver_init(void)
{
    g_driver_count = 0;
}

int driver_register(const char *name, uint32_t base, uint32_t dev_id)
{
    if (g_driver_count >= DRIVER_MAX) return -1;
    driver_t *d = &g_drivers[g_driver_count];
    d->name        = name;
    d->base        = base;
    d->device_id   = dev_id;
    d->initialized = 1;
    g_driver_count++;
    return 0;
}

int driver_count(void) { return g_driver_count; }

driver_t *driver_get(int idx)
{
    if (idx < 0 || idx >= g_driver_count) return 0;
    return &g_drivers[idx];
}
