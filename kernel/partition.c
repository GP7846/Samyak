#include <stdint.h>
#include "partition.h"
#include "../drivers/virtio_blk.h"
#include "../hal/hal_uart.h"

int part_write_default(void)
{
    uint8_t sector[512];
    for (int i = 0; i < 512; i++) sector[i] = 0;

    mbr_t *m = (mbr_t *)sector;

    /* Partition 1: SFS filesystem, sectors 1-12 (12 sectors) */
    m->entries[0].bootable     = 0x80;
    m->entries[0].type         = PART_TYPE_SFS;
    m->entries[0].start_lba    = 1;
    m->entries[0].size_sectors = 12;

    /* Partition 2: kernel, sectors 13-15 */
    m->entries[1].bootable     = 0;
    m->entries[1].type         = PART_TYPE_KERN;
    m->entries[1].start_lba    = 13;
    m->entries[1].size_sectors = 3;

    /* Partitions 3-4 free */
    for (int i = 2; i < PART_MAX; i++) {
        m->entries[i].type = PART_TYPE_FREE;
    }

    m->signature = MBR_SIGNATURE;

    return virtio_blk_write(0, sector);
}

int part_read(part_entry_t *out, uint32_t *count)
{
    uint8_t sector[512];
    if (virtio_blk_read(0, sector) != 0) return -1;

    mbr_t *m = (mbr_t *)sector;
    if (m->signature != MBR_SIGNATURE) return -1;

    uint32_t n = 0;
    for (int i = 0; i < PART_MAX; i++) {
        out[i] = m->entries[i];
        if (m->entries[i].type != PART_TYPE_FREE) n++;
    }
    *count = n;
    return 0;
}

void part_print(void)
{
    part_entry_t e[PART_MAX];
    uint32_t n = 0;
    if (part_read(e, &n) != 0) {
        hal_uart_puts("[PART] read failed\n");
        return;
    }
    hal_uart_puts("[PART] MBR with ");
    hal_uart_puthex(n);
    hal_uart_puts(" partitions\n");
    for (int i = 0; i < PART_MAX; i++) {
        if (e[i].type == PART_TYPE_FREE) continue;
        hal_uart_puts("[PART] lba=");
        hal_uart_puthex(e[i].start_lba);
        hal_uart_puts(" size=");
        hal_uart_puthex(e[i].size_sectors);
        hal_uart_puts(" type=");
        hal_uart_puthex(e[i].type);
        hal_uart_puts("\n");
    }
}
