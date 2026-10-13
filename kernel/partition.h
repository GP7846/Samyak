#ifndef KERNEL_PARTITION_H
#define KERNEL_PARTITION_H

#include <stdint.h>

#define MBR_SIGNATURE   0xAA55U
#define PART_MAX        4

#define PART_TYPE_FREE  0x00
#define PART_TYPE_SFS   0x01
#define PART_TYPE_KERN  0x02

/* Exactly 16 bytes — matches MBR spec */
typedef struct {
    uint8_t  bootable;
    uint8_t  chs_start[3];
    uint8_t  type;
    uint8_t  chs_end[3];
    uint32_t start_lba;
    uint32_t size_sectors;
} __attribute__((packed)) part_entry_t;

typedef struct {
    uint8_t      boot_code[446];
    part_entry_t entries[PART_MAX];
    uint16_t     signature;
} __attribute__((packed)) mbr_t;

int  part_write_default(void);
int  part_read(part_entry_t *out, uint32_t *count);
void part_print(void);

#endif
