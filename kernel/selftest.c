#include <stdint.h>
#include "../hal/hal_uart.h"
#include "sched.h"
#include "alloc.h"
#include "ipc.h"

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

/* ---------- allocator tests ---------- */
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

/* ---------- scheduler tests ---------- */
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

    /* fill all 32 */
    sched_init();
    int fill_ok = 1;
    for (int i = 0; i < 32; i++) {
        if (sched_create(dummy, 0) < 0) fill_ok = 0;
    }
    check("fill 32 tasks",             fill_ok == 1);
    check("33rd create fails",         sched_create(dummy, 0) == -1);
}

/* ---------- IPC tests ---------- */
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
    /* Queue depth 4 → 3 messages max (ring buffer wastes one slot) */
    int three_ok = 1;
    for (int i = 0; i < 3; i++) {
        if (ipc_send(0, 1, i, 0) != 0) three_ok = 0;
    }
    check("3 sends fit in queue",      three_ok == 1);
    check("4th send fails (full)",     ipc_send(0, 1, 4, 0) == -1);
}

/* ---------- run all ---------- */
void selftest_run(void)
{
    hal_uart_puts("=== SELFTEST ===\n");
    g_pass = 0;
    g_fail = 0;

    test_alloc();
    test_sched();
    test_ipc();

    hal_uart_puts("=== ");
    hal_uart_puthex(g_pass);
    hal_uart_puts(" PASS / ");
    hal_uart_puthex(g_fail);
    hal_uart_puts(" FAIL ===\n");
}
