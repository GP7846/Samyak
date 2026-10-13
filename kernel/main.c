#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../hal/hal_clint.h"
#include "pmp.h"
#include "sched.h"
#include "syscall.h"
#include "ipc.h"
#include "alloc.h"
#include "../user/lib.h"
#include "../drivers/driver.h"
#include "../drivers/virtio_mmio.h"
#include "../drivers/virtio_blk.h"

extern void trap_entry(void);
extern void selftest_run(void);

__attribute__((section(".user.rodata")))
static const char msg_worker[] = "worker\n";

__attribute__((section(".user.rodata")))
static const char msg_logger[] = "logger\n";

__attribute__((section(".user.text")))
static void task_worker(void)
{
    while (1) { print(msg_worker); task_sleep(10); }
}

__attribute__((section(".user.text")))
static void task_logger(void)
{
    while (1) { print(msg_logger); task_sleep(15); }
}

__attribute__((section(".user.text")))
static void task_idle(void)
{
    while (1) { task_yield(); }
}

static void enable_interrupts(void)
{
    uint32_t mtvec_val = (uint32_t)&trap_entry;
    __asm__ volatile("csrw mtvec, %0" : : "r"(mtvec_val));

    uint32_t mie_val;
    __asm__ volatile("csrr %0, mie" : "=r"(mie_val));
    mie_val |= (1UL << 7);
    __asm__ volatile("csrw mie, %0" : : "r"(mie_val));

    uint32_t mstatus_val;
    __asm__ volatile("csrr %0, mstatus" : "=r"(mstatus_val));
    mstatus_val |= (1UL << 3);
    __asm__ volatile("csrw mstatus, %0" : : "r"(mstatus_val));
}

void kmain(void)
{
    hal_uart_init();
    hal_uart_puts("Samyak RTOS [OK]\n");

    pmp_init();
    selftest_run();

    driver_init();
    int n = virtio_mmio_scan();
    hal_uart_puts("[DRV] found ");
    hal_uart_puthex((uint32_t)n);
    hal_uart_puts(" virtio devices\n");

    /* Init any virtio-blk found, read sector 0 */
    for (int i = 0; i < driver_count(); i++) {
        driver_t *d = driver_get(i);
        hal_uart_puts("[DRV] ");
        hal_uart_puts(d->name);
        hal_uart_puts(" at ");
        hal_uart_puthex(d->base);
        hal_uart_puts("\n");

        if (d->device_id == VIRTIO_ID_BLOCK) {
            if (virtio_blk_init(d->base) == 0) {
                hal_uart_puts("[BLK] init OK, reading sector 0\n");
                static uint8_t buf[512];
                if (virtio_blk_read(0, buf) == 0) {
                    hal_uart_puts("[BLK] sector 0 first 16 bytes: ");
                    for (int k = 0; k < 16; k++) {
                        if (buf[k] >= 32 && buf[k] < 127) hal_uart_putc((char)buf[k]);
                        else hal_uart_putc('.');
                    }
                    hal_uart_puts("\n");
                } else {
                    hal_uart_puts("[BLK] read FAILED\n");
                }
            } else {
                hal_uart_puts("[BLK] init FAILED\n");
            }
        }
    }

    sched_init();
    ipc_init();
    alloc_init();

    sched_create(task_logger, 0);
    sched_create(task_worker, 1);
    sched_create(task_idle,   31);

    hal_clint_init();
    enable_interrupts();

    hal_uart_puts("runtime:\n");
    sched_start();

    while (1) { __asm__ volatile("wfi"); }
}
