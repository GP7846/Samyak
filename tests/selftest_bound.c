#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../kernel/sched.h"
#include "../kernel/alloc.h"
#include "../kernel/ipc.h"

extern uint32_t syscall_dispatch(uint32_t sp, uint32_t mepc);

static uint32_t g_bpass = 0;
static uint32_t g_bfail = 0;

static void bcheck(const char *name, int cond)
{
    if (cond) {
        hal_uart_puts("[PASS] ");
        hal_uart_puts(name);
        hal_uart_puts("\n");
        g_bpass++;
    } else {
        hal_uart_puts("[FAIL] ");
        hal_uart_puts(name);
        hal_uart_puts("\n");
        g_bfail++;
    }
}

static void bdummy(void) { }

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

/* ---- IPC queue depth: exactly 3 fit ---- */
static void btest_queue_depth(void)
{
    sched_init();
    sched_create(bdummy, 0);
    sched_create(bdummy, 1);
    ipc_init();

    bcheck("ipc: send 1 succeeds",   ipc_send(0, 1, 0x80500000, 4) == 0);
    bcheck("ipc: send 2 succeeds",   ipc_send(0, 1, 0x80500000, 4) == 0);
    bcheck("ipc: send 3 succeeds",   ipc_send(0, 1, 0x80500000, 4) == 0);
    bcheck("ipc: send 4 fails (full)", ipc_send(0, 1, 0x80500000, 4) == -1);

    ipc_init();
}

/* ---- Allocator: exactly 32 blocks ---- */
static void btest_alloc_depth(void)
{
    alloc_init();

    int ok = 1;
    for (int i = 0; i < 31; i++) {
        if (alloc_block(0) == 0) ok = 0;
    }
    bcheck("alloc: 31 blocks allocable", ok == 1);

    uint32_t last = alloc_block(0);
    bcheck("alloc: 32nd (last) allocable", last != 0);
    bcheck("alloc: 33rd fails",           alloc_block(0) == 0);

    /* Free last, realloc must return it */
    bcheck("alloc: free 32nd",     alloc_free(0, last) == 0);
    uint32_t reused = alloc_block(0);
    bcheck("alloc: 32nd reused",   reused == last);

    alloc_init();
}

/* ---- Task slots: exactly 32 ---- */
static void btest_task_depth(void)
{
    sched_init();

    int ok = 1;
    for (int i = 0; i < 31; i++) {
        if (sched_create(bdummy, 0) < 0) ok = 0;
    }
    bcheck("tasks: 31 created",       ok == 1);

    int t32 = sched_create(bdummy, 0);
    bcheck("tasks: 32nd created",     t32 >= 0);
    bcheck("tasks: 33rd fails",       sched_create(bdummy, 0) == -1);
    bcheck("tasks: alive count is 32", sched_alive_count() == 32);

    sched_init();
}

/* ---- User region boundary checks ---- */
static void btest_region_boundary(void)
{
    uint32_t frame[32];

    /* Last valid addr in region: 0x807FFFFC (4 bytes fit).
       Pre-write a marker so PEEK return distinguishes accept vs reject. */
    *(volatile uint32_t *)0x807FFFFCUL = 0xC0DEC0DEUL;
    bcheck("region: last valid addr accepted",
           call_sys(frame, 11, 0x807FFFFC, 0, 0) == (int32_t)0xC0DEC0DEUL);

    /* First invalid addr: 0x807FFFFE (crosses boundary) */
    bcheck("region: crossing boundary rejected",
           call_sys(frame, 11, 0x807FFFFE, 0, 0) == 0);

    /* Addr at start of region: valid */
    bcheck("region: first valid addr accepted",
           call_sys(frame, 11, 0x80400000, 0, 0) != 0);

    /* Addr one byte below region: rejected */
    bcheck("region: below region rejected",
           call_sys(frame, 11, 0x803FFFFF, 0, 0) == 0);

    /* Addr exactly at end: rejected */
    bcheck("region: end addr rejected",
           call_sys(frame, 11, 0x80800000, 0, 0) == 0);
}

/* ---- Send size boundaries ---- */
static void btest_send_size(void)
{
    uint32_t frame[32];
    sched_init();
    sched_create(bdummy, 0);
    sched_create(bdummy, 1);
    ipc_init();

    /* Size 0 — rejected (we require size >= 1) */
    bcheck("send: size 0 rejected",
           call_sys(frame, 4, 1, 0x80500000, 0) == -1);

    /* Size 1 — ok */
    bcheck("send: size 1 accepted",
           call_sys(frame, 4, 1, 0x80500000, 1) == 0);

    ipc_init();
    /* Size 4096 — ok (fits in region) */
    bcheck("send: size 4096 accepted",
           call_sys(frame, 4, 1, 0x80500000, 4096) == 0);

    /* Size 4097 — over our max (4096) */
    bcheck("send: size 4097 rejected",
           call_sys(frame, 4, 1, 0x80500000, 4097) == -1);
}

void selftest_boundary_run(void)
{
    hal_uart_puts("=== BOUNDARY TESTS ===\n");
    g_bpass = 0;
    g_bfail = 0;

    btest_queue_depth();
    btest_alloc_depth();
    btest_task_depth();
    btest_region_boundary();
    btest_send_size();

    hal_uart_puts("=== BOUNDARY: ");
    hal_uart_puthex(g_bpass);
    hal_uart_puts(" PASS / ");
    hal_uart_puthex(g_bfail);
    hal_uart_puts(" FAIL ===\n");
}
