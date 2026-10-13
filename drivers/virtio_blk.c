#include <stdint.h>
#include "virtio_blk.h"
#include "../hal/hal_uart.h"

static uint32_t g_base = 0;

#define R(off)     (*(volatile uint32_t *)(uintptr_t)(g_base + (off)))
#define W(off, v)  (*(volatile uint32_t *)(uintptr_t)(g_base + (off)) = (v))

#define VQ_DESC_ADDR    0x81000000UL
#define VQ_AVAIL_ADDR   0x81000100UL
#define VQ_USED_ADDR    0x81000200UL
#define REQ_HDR_ADDR    0x81000400UL
#define REQ_DATA_ADDR   0x81000500UL
#define REQ_STATUS_ADDR 0x81000700UL

#define VQ_SIZE 8

/* Virtio descriptor is 16 bytes: u64 addr + u32 len + u16 flags + u16 next */
typedef struct {
    uint32_t addr_lo;
    uint32_t addr_hi;
    uint32_t len;
    uint16_t flags;
    uint16_t next;
} __attribute__((packed)) vq_desc_t;

typedef struct {
    uint32_t type;
    uint32_t ioprio;
    uint64_t sector;
} __attribute__((packed)) blk_hdr_t;

#define VQ_F_NEXT  1
#define VQ_F_WRITE 2

static vq_desc_t *desc = (vq_desc_t *)VQ_DESC_ADDR;
static volatile uint16_t *avail_flags = (volatile uint16_t *)(VQ_AVAIL_ADDR + 0);
static volatile uint16_t *avail_idx   = (volatile uint16_t *)(VQ_AVAIL_ADDR + 2);
static volatile uint16_t *avail_ring  = (volatile uint16_t *)(VQ_AVAIL_ADDR + 4);
static volatile uint16_t *used_flags  = (volatile uint16_t *)(VQ_USED_ADDR + 0);
static volatile uint16_t *used_idx    = (volatile uint16_t *)(VQ_USED_ADDR + 2);

#define MMIO_MAGIC            0x000
#define MMIO_VERSION          0x004
#define MMIO_DEV_ID           0x008
#define MMIO_DEV_FEAT         0x010
#define MMIO_DEV_FEAT_SEL     0x014
#define MMIO_DRV_FEAT         0x020
#define MMIO_DRV_FEAT_SEL     0x024
#define MMIO_QUEUE_SEL        0x030
#define MMIO_QUEUE_NUM_MAX    0x034
#define MMIO_QUEUE_NUM        0x038
#define MMIO_QUEUE_READY      0x044
#define MMIO_QUEUE_NOTIFY     0x050
#define MMIO_INT_STATUS       0x060
#define MMIO_INT_ACK          0x064
#define MMIO_STATUS           0x070
#define MMIO_Q_DESC_LO        0x080
#define MMIO_Q_DRV_LO         0x090
#define MMIO_Q_DEV_LO         0x0A0

#define ST_ACK        1
#define ST_DRIVER     2
#define ST_FEAT_OK    8
#define ST_DRIVER_OK  4

int virtio_blk_init(uint32_t base)
{
    g_base = base;

    if (R(MMIO_VERSION) != 2) return -1;

    W(MMIO_STATUS, 0);
    W(MMIO_STATUS, ST_ACK);
    W(MMIO_STATUS, ST_ACK | ST_DRIVER);

    W(MMIO_DEV_FEAT_SEL, 1);
    uint32_t hi = R(MMIO_DEV_FEAT);
    if ((hi & 1U) == 0) return -2;
    W(MMIO_DRV_FEAT_SEL, 1);
    W(MMIO_DRV_FEAT, 1U);
    W(MMIO_DRV_FEAT_SEL, 0);
    W(MMIO_DRV_FEAT, 0);

    W(MMIO_STATUS, ST_ACK | ST_DRIVER | ST_FEAT_OK);
    if ((R(MMIO_STATUS) & ST_FEAT_OK) == 0) return -3;

    W(MMIO_QUEUE_SEL, 0);
    uint32_t qmax = R(MMIO_QUEUE_NUM_MAX);
    if (qmax == 0) return -4;
    uint32_t qsize = (qmax > VQ_SIZE) ? VQ_SIZE : qmax;
    W(MMIO_QUEUE_NUM, qsize);

    /* Zero 4KB of queue memory */
    for (volatile uint32_t i = 0; i < 0x1000; i++) {
        *(volatile uint8_t *)(0x81000000UL + i) = 0;
    }

    W(MMIO_Q_DESC_LO, VQ_DESC_ADDR);
    W(MMIO_Q_DESC_LO + 4, 0);
    W(MMIO_Q_DRV_LO,  VQ_AVAIL_ADDR);
    W(MMIO_Q_DRV_LO + 4, 0);
    W(MMIO_Q_DEV_LO,  VQ_USED_ADDR);
    W(MMIO_Q_DEV_LO + 4, 0);

    *avail_flags = 0;
    *avail_idx   = 0;
    *used_flags  = 0;
    *used_idx    = 0;

    W(MMIO_QUEUE_READY, 1);
    W(MMIO_STATUS, ST_ACK | ST_DRIVER | ST_FEAT_OK | ST_DRIVER_OK);

    hal_uart_puts("[BLK] init done\n");
    return 0;
}

int virtio_blk_read(uint64_t sector, void *buf)
{
    blk_hdr_t *hdr  = (blk_hdr_t *)REQ_HDR_ADDR;
    uint8_t   *st   = (uint8_t *)REQ_STATUS_ADDR;
    uint8_t   *data = (uint8_t *)REQ_DATA_ADDR;

    hdr->type   = 0;
    hdr->ioprio = 0;
    hdr->sector = sector;
    *st = 0xFF;

    desc[0].addr_lo = REQ_HDR_ADDR;  desc[0].addr_hi = 0;
    desc[0].len = 16;  desc[0].flags = VQ_F_NEXT;  desc[0].next = 1;

    desc[1].addr_lo = REQ_DATA_ADDR; desc[1].addr_hi = 0;
    desc[1].len = 512; desc[1].flags = VQ_F_NEXT | VQ_F_WRITE; desc[1].next = 2;

    desc[2].addr_lo = REQ_STATUS_ADDR; desc[2].addr_hi = 0;
    desc[2].len = 1; desc[2].flags = VQ_F_WRITE; desc[2].next = 0;

    uint16_t av = *avail_idx;
    avail_ring[av % VQ_SIZE] = 0;
    __asm__ volatile("fence rw, rw" ::: "memory");
    *avail_idx = av + 1;

    __asm__ volatile("fence rw, rw" ::: "memory");
    W(MMIO_QUEUE_NOTIFY, 0);

    uint16_t old = *used_idx;
    uint32_t spins = 0;
    while (*used_idx == old) {
        spins++;
        if (spins > 200000000U) {
            hal_uart_puts("[BLK] TIMEOUT\n");
            return -1;
        }
    }

    W(MMIO_INT_ACK, R(MMIO_INT_STATUS));

    for (int i = 0; i < 512; i++) ((uint8_t *)buf)[i] = data[i];
    return (*st == 0) ? 0 : -1;
}

int virtio_blk_write(uint64_t sector, const void *buf)
{
    blk_hdr_t *hdr  = (blk_hdr_t *)REQ_HDR_ADDR;
    uint8_t   *st   = (uint8_t *)REQ_STATUS_ADDR;
    uint8_t   *data = (uint8_t *)REQ_DATA_ADDR;

    for (int i = 0; i < 512; i++) data[i] = ((const uint8_t *)buf)[i];

    hdr->type   = 1;
    hdr->ioprio = 0;
    hdr->sector = sector;
    *st = 0xFF;

    desc[0].addr_lo = REQ_HDR_ADDR;   desc[0].addr_hi = 0;
    desc[0].len = 16;  desc[0].flags = VQ_F_NEXT; desc[0].next = 1;

    desc[1].addr_lo = REQ_DATA_ADDR;  desc[1].addr_hi = 0;
    desc[1].len = 512; desc[1].flags = VQ_F_NEXT; desc[1].next = 2;

    desc[2].addr_lo = REQ_STATUS_ADDR; desc[2].addr_hi = 0;
    desc[2].len = 1; desc[2].flags = VQ_F_WRITE; desc[2].next = 0;

    uint16_t av = *avail_idx;
    avail_ring[av % VQ_SIZE] = 0;
    __asm__ volatile("fence rw, rw" ::: "memory");
    *avail_idx = av + 1;
    __asm__ volatile("fence rw, rw" ::: "memory");
    W(MMIO_QUEUE_NOTIFY, 0);

    uint16_t old = *used_idx;
    uint32_t spins = 0;
    while (*used_idx == old) {
        spins++;
        if (spins > 200000000U) return -1;
    }
    W(MMIO_INT_ACK, R(MMIO_INT_STATUS));
    return (*st == 0) ? 0 : -1;
}
