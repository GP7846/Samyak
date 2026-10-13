#include "virtio_mmio.h"
#include "driver.h"

static uint32_t mmio_read32(uint32_t base, uint32_t off)
{
    return *(volatile uint32_t *)(uintptr_t)(base + off);
}

static const char *dev_name(uint32_t id)
{
    switch (id) {
    case VIRTIO_ID_NET:   return "virtio-net";
    case VIRTIO_ID_BLOCK: return "virtio-blk";
    default:              return "virtio-unknown";
    }
}

/* Scan all virtio-mmio slots. Register each device found.
   Returns count of devices found. */
int virtio_mmio_scan(void)
{
    int found = 0;
    for (int i = 0; i < VIRTIO_MMIO_SLOTS; i++) {
        uint32_t base = VIRTIO_MMIO_BASE + (uint32_t)i * VIRTIO_MMIO_STRIDE;
        uint32_t magic = mmio_read32(base, VIRTIO_MAGIC);
        if (magic != VIRTIO_MAGIC_VALUE) continue;
        uint32_t dev_id = mmio_read32(base, VIRTIO_DEVICE_ID);
        if (dev_id == 0) continue;   /* slot empty */
        driver_register(dev_name(dev_id), base, dev_id);
        found++;
    }
    return found;
}
