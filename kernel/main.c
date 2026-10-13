#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../hal/hal_clint.h"
#include "pmp.h"
#include "sched.h"
#include "syscall.h"
#include "ipc.h"
#include "alloc.h"
#include "fs.h"
#include "partition.h"
#include "power.h"
#include "../user/lib.h"
#include "../drivers/driver.h"
#include "../drivers/virtio_mmio.h"
#include "../drivers/virtio_blk.h"

extern void trap_entry(void);
extern void selftest_run(void);
extern void selftest_integration_run(void);
extern void selftest_fault_run(void);
extern void selftest_boundary_run(void);
extern void selftest_stress_run(void);
extern void selftest_long_run(void);
extern void selftest_concur_run(void);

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
static void task_power_report(void)
{
    char *line = (char *)0x80500000UL;
    while (1) {
        register uint32_t a0 __asm__("a0") = 0;
        register uint32_t a7 __asm__("a7") = 16;
        __asm__ volatile("ecall" : "+r"(a0) : "r"(a7) : "memory");
        uint32_t total = a0;

        a0 = 1;
        __asm__ volatile("ecall" : "+r"(a0) : "r"(a7) : "memory");
        uint32_t idle = a0;

        uint32_t pct = (total > 0) ? (idle * 100 / total) : 0;
        line[0]='P'; line[1]='o'; line[2]='w'; line[3]='e'; line[4]='r';
        line[5]=' ';
        line[6]=(char)('0' + ((pct / 10) % 10));
        line[7]=(char)('0' + (pct % 10));
        line[8]='%'; line[9]='\n'; line[10]=0;
        print(line);
        task_sleep(50);
    }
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
    {
        uint32_t hid;
        __asm__ volatile("csrr %0, mhartid" : "=r"(hid));
        hal_uart_puts("[CPU] boot hart=");
        hal_uart_puthex(hid);
        hal_uart_puts("\n");
    }

    pmp_init();

#ifdef TEST_BUILD
    selftest_run();
#endif

    driver_init();
    virtio_mmio_scan();

    uint32_t blk_base = 0;
    for (int i = 0; i < driver_count(); i++) {
        driver_t *d = driver_get(i);
        if (d->device_id == VIRTIO_ID_BLOCK) { blk_base = d->base; break; }
    }

    if (blk_base != 0 && virtio_blk_init(blk_base) == 0) {
        hal_uart_puts("[PART] writing default MBR\n");
        part_write_default();
        part_print();

        /* SFS lives inside partition 1 now; keep using sector 1 as superblock
           (fine for demo — a real impl would use part.start_lba). */
        fs_format();
        fs_mount();
        const char *msg = "Hello from Samyak FS!";
        uint32_t len = 0;
        while (msg[len] != 0) len++;
        fs_create("hello.txt", (const uint8_t *)msg, len);

#ifdef TEST_BUILD
        selftest_integration_run();
        selftest_fault_run();
        selftest_boundary_run();
        selftest_stress_run();
        selftest_long_run();
        selftest_concur_run();
#endif
    }

    power_init();
    sched_init();
    ipc_init();
    alloc_init();

    sched_create(task_power_report, 0);
    sched_create(task_logger,       1);
    sched_create(task_worker,       2);
    sched_create(task_idle,         31);

    hal_clint_init();
    enable_interrupts();

    hal_uart_puts("runtime:\n");
    sched_start();

    while (1) { __asm__ volatile("wfi"); }
}
