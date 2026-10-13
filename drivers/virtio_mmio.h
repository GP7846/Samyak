#ifndef VIRTIO_MMIO_H
#define VIRTIO_MMIO_H

#include <stdint.h>

/* QEMU virt machine: 8 virtio-mmio slots at 0x10001000..0x10008000 */
#define VIRTIO_MMIO_BASE    0x10001000UL
#define VIRTIO_MMIO_STRIDE  0x1000UL
#define VIRTIO_MMIO_SLOTS   8

/* VirtIO-MMIO register offsets */
#define VIRTIO_MAGIC        0x000UL
#define VIRTIO_VERSION      0x004UL
#define VIRTIO_DEVICE_ID    0x008UL
#define VIRTIO_VENDOR_ID    0x00CUL

#define VIRTIO_MAGIC_VALUE  0x74726976UL

/* Device ID values */
#define VIRTIO_ID_NET       1
#define VIRTIO_ID_BLOCK     2

int virtio_mmio_scan(void);

#endif
