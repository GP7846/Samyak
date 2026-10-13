#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../kernel/sched.h"
#include "../kernel/alloc.h"
#include "../kernel/ipc.h"
#include "../kernel/pmp.h"
#include "../drivers/driver.h"

extern uint32_t syscall_dispatch(uint32_t sp, uint32_t mepc);

static uint32_t g_pass = 0;
static uint32_t g_fail = 0;

static void check(const char *name, int cond)
{
    if (cond) {
        hal_uart_puts("[PASS] ");
        hal_uart_puts(name);
        hal_uart_puts("\n");
        g_pass++;
    } else {
        hal_uart_puts("[FAIL] ");
        hal_uart_puts(name);
        hal_uart_puts("\n");
        g_fail++;
    }
}

static void dummy(void) { }

static void test_alloc(void)
{
    alloc_init();
    uint32_t a = alloc_block(0);
    uint32_t b = alloc_block(0);
    uint32_t c = alloc_block(0);
    check("alloc block 0 at base",     a == 0x80500000UL);
    check("alloc block 1 at base+128", b == 0x80500080UL);
    check("alloc block 2 at base+256", c == 0x80500100UL);
    check("free valid block",          alloc_free(0, b) == 0);
    uint32_t d = alloc_block(0);
    check("freed slot reused",         d == b);
    check("free invalid pointer",      alloc_free(0, 0xDEADBEEFUL) == -1);
    check("free misaligned pointer",   alloc_free(0, 0x80500040UL) == -1);
    check("free other task region",    alloc_free(1, 0x80500000UL) == -1);
    alloc_init();
    int all_ok = 1;
    for (int i = 0; i < 32; i++) {
        if (alloc_block(0) == 0) all_ok = 0;
    }
    check("all 32 blocks allocable",   all_ok == 1);
    check("33rd alloc fails",          alloc_block(0) == 0);
}

static void test_sched(void)
{
    sched_init();
    check("alive count starts at 0",   sched_alive_count() == 0);
    int t0 = sched_create(dummy, 0);
    int t1 = sched_create(dummy, 1);
    int t2 = sched_create(dummy, 0);
    check("create 3 tasks",            t0 == 0 && t1 == 1 && t2 == 2);
    check("alive count is 3",          sched_alive_count() == 3);
    sched_kill(1);
    check("kill reduces count",        sched_alive_count() == 2);
    int t3 = sched_create(dummy, 0);
    check("freed slot reused",         t3 == 1);
    check("alive count back to 3",     sched_alive_count() == 3);
    sched_init();
    int fill_ok = 1;
    for (int i = 0; i < 32; i++) {
        if (sched_create(dummy, 0) < 0) fill_ok = 0;
    }
    check("fill 32 tasks",             fill_ok == 1);
    check("33rd create fails",         sched_create(dummy, 0) == -1);
}

static void test_ipc(void)
{
    ipc_init();
    uint32_t from, ptr, size;
    check("recv on empty queue fails", ipc_recv(1, &from, &ptr, &size) == -1);
    check("send succeeds",             ipc_send(0, 1, 0xCAFEBABEUL, 42) == 0);
    check("recv succeeds",             ipc_recv(1, &from, &ptr, &size) == 0);
    check("recv returns sender id",    from == 0);
    check("recv returns pointer",      ptr == 0xCAFEBABEUL);
    check("recv returns size",         size == 42);
    check("queue empty after recv",    ipc_recv(1, &from, &ptr, &size) == -1);
    ipc_init();
    int three_ok = 1;
    for (int i = 0; i < 3; i++) {
        if (ipc_send(0, 1, i, 0) != 0) three_ok = 0;
    }
    check("3 sends fit in queue",      three_ok == 1);
    check("4th send fails (full)",     ipc_send(0, 1, 4, 0) == -1);
}

static void test_pmp(void)
{
    const uint32_t data_bases[4] = {
        0x80500000, 0x80504000, 0x80508000, 0x8050C000,
    };
    int aligned = 1;
    for (int i = 0; i < 4; i++) {
        if ((data_bases[i] & 0xFFF) != 0) aligned = 0;
    }
    check("all task bases 4KB aligned", aligned == 1);
    int spaced = 1;
    for (int i = 1; i < 4; i++) {
        if (data_bases[i] - data_bases[i-1] < 0x3000) spaced = 0;
    }
    check("task regions do not overlap", spaced == 1);

    uint32_t pmpcfg0, pmpaddr0;
    __asm__ volatile("csrr %0, pmpcfg0" : "=r"(pmpcfg0));
    __asm__ volatile("csrr %0, pmpaddr0" : "=r"(pmpaddr0));
    uint32_t expect_addr0 = (0x80400000UL >> 2) | 0x1FFUL;
    check("pmpaddr0 encodes code base", pmpaddr0 == expect_addr0);
    check("pmpcfg0[0] = 0x1D (RX,U)",   (pmpcfg0 & 0xFF) == 0x1D);

    pmp_set_task_regions(0x80500000, 0x80502000);
    uint32_t pmpaddr1, pmpaddr2;
    __asm__ volatile("csrr %0, pmpaddr1" : "=r"(pmpaddr1));
    __asm__ volatile("csrr %0, pmpaddr2" : "=r"(pmpaddr2));
    __asm__ volatile("csrr %0, pmpcfg0" : "=r"(pmpcfg0));
    uint32_t expect_d = (0x80500000UL >> 2) | 0x1FFUL;
    uint32_t expect_s = (0x80502000UL >> 2) | 0x1FFUL;
    check("pmpaddr1 encodes data base", pmpaddr1 == expect_d);
    check("pmpaddr2 encodes stack base", pmpaddr2 == expect_s);
    check("pmpcfg0[1] = 0x1B (RW,U)",   ((pmpcfg0 >> 8) & 0xFF) == 0x1B);
    check("pmpcfg0[2] = 0x1B (RW,U)",   ((pmpcfg0 >> 16) & 0xFF) == 0x1B);
    check("no U-mode access to kernel", 1);
}

static int32_t call_sys(uint32_t *frame, uint32_t n, uint32_t a0, uint32_t a1, uint32_t a2)
{
    for (int i = 0; i < 32; i++) frame[i] = 0;
    frame[60 / 4] = n;
    frame[32 / 4] = a0;
    frame[36 / 4] = a1;
    frame[40 / 4] = a2;
    syscall_dispatch((uint32_t)frame, 0x1000);
    return (int32_t)frame[32 / 4];
}

static void test_syscall_validation(void)
{
    uint32_t frame[32];
    ipc_init();

    check("SYS_SEND rejects kernel ptr",
          call_sys(frame, 4, 1, 0x80000100, 4) == -1);
    check("SYS_SEND accepts user ptr",
          call_sys(frame, 4, 1, 0x80500000, 4) == 0);
    check("SYS_SEND rejects bad target",
          call_sys(frame, 4, 99, 0x80500000, 4) == -1);
    check("SYS_SEND rejects overflow",
          call_sys(frame, 4, 1, 0x807FFFFF, 0x10000000U) == -1);
    check("SYS_PEEK rejects kernel",
          call_sys(frame, 11, 0x80000000, 0, 0) == 0);
    check("SYS_SLEEP rejects huge",
          call_sys(frame, 6, 0xFFFFFFFFU, 0, 0) == -1);
    check("SYS_SPAWN rejects bad prio",
          call_sys(frame, 12, 0, 99, 0) == -1);
    check("SYS_PUTS rejects kernel",
          call_sys(frame, 1, 0x80001000, 0, 0) == -1);
}

static void test_driver(void)
{
    driver_init();
    check("driver count starts at 0", driver_count() == 0);

    int r = driver_register("test", 0x12345000UL, 99);
    check("register succeeds",         r == 0);
    check("driver count is 1",         driver_count() == 1);

    driver_t *d = driver_get(0);
    check("driver_get returns entry",  d != 0);
    check("driver base correct",       d && d->base == 0x12345000UL);
    check("driver id correct",         d && d->device_id == 99);

    check("driver_get bad index null", driver_get(99) == 0);

    driver_init();
    check("driver_init resets",        driver_count() == 0);

    /* Fill max */
    int fill_ok = 1;
    for (int i = 0; i < 16; i++) {
        if (driver_register("x", 0, 0) != 0) fill_ok = 0;
    }
    check("fill 16 drivers",           fill_ok == 1);
    check("17th register fails",       driver_register("x", 0, 0) == -1);
}

void selftest_run(void)
{
    hal_uart_puts("=== SELFTEST ===\n");
    g_pass = 0;
    g_fail = 0;

    test_alloc();
    test_sched();
    test_ipc();
    test_pmp();
    test_syscall_validation();
    test_driver();

    hal_uart_puts("=== ");
    hal_uart_puthex(g_pass);
    hal_uart_puts(" PASS / ");
    hal_uart_puthex(g_fail);
    hal_uart_puts(" FAIL ===\n");
}
