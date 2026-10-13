#ifndef VIRTIO_BLK_H
#define VIRTIO_BLK_H

#include <stdint.h>

int virtio_blk_init(uint32_t base);
int virtio_blk_read(uint64_t sector, void *buf);
int virtio_blk_write(uint64_t sector, const void *buf);

#endif
