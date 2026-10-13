#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../kernel/sched.h"
#include "../kernel/alloc.h"
#include "../kernel/ipc.h"

static uint32_t g_spass = 0;
static uint32_t g_sfail = 0;

static void scheck(const char *name, int cond)
{
    if (cond) {
        hal_uart_puts("[PASS] ");
        hal_uart_puts(name);
        hal_uart_puts("\n");
        g_spass++;
    } else {
        hal_uart_puts("[FAIL] ");
        hal_uart_puts(name);
        hal_uart_puts("\n");
        g_sfail++;
    }
}

static void sdummy(void) { }

/* ---- Stress: create/destroy 1000 tasks ---- */
static void stest_create_destroy_loop(void)
{
    sched_init();
    int ok = 1;

    for (int round = 0; round < 1000; round++) {
        int t = sched_create(sdummy, (uint8_t)(round % 32));
        if (t < 0) { ok = 0; break; }
        sched_kill((uint32_t)t);
    }
    scheck("stress: 1000 create+kill cycles", ok == 1);
    scheck("stress: alive count back to 0",  sched_alive_count() == 0);
}

/* ---- Stress: alloc/free 10000 cycles ---- */
static void stest_alloc_loop(void)
{
    alloc_init();
    int ok = 1;

    for (int round = 0; round < 10000; round++) {
        uint32_t p = alloc_block(0);
        if (p == 0) { ok = 0; break; }
        if (alloc_free(0, p) != 0) { ok = 0; break; }
    }
    scheck("stress: 10000 alloc/free cycles", ok == 1);

    /* Verify allocator still fully usable */
    int full = 1;
    for (int i = 0; i < 32; i++) {
        if (alloc_block(0) == 0) full = 0;
    }
    scheck("stress: allocator intact", full == 1);

    alloc_init();
}

/* ---- Stress: IPC ping-pong 5000 messages ---- */
static void stest_ipc_loop(void)
{
    sched_init();
    sched_create(sdummy, 0);
    sched_create(sdummy, 1);
    ipc_init();

    int ok = 1;
    for (int i = 0; i < 5000; i++) {
        /* Fill then drain — each cycle fully exercises ring buffer */
        int s1 = ipc_send(0, 1, 0x80500000, 4);
        int s2 = ipc_send(0, 1, 0x80500004, 4);
        int s3 = ipc_send(0, 1, 0x80500008, 4);
        if (s1 != 0 || s2 != 0 || s3 != 0) { ok = 0; break; }

        uint32_t from, ptr, size;
        if (ipc_recv(1, &from, &ptr, &size) != 0) { ok = 0; break; }
        if (ipc_recv(1, &from, &ptr, &size) != 0) { ok = 0; break; }
        if (ipc_recv(1, &from, &ptr, &size) != 0) { ok = 0; break; }
    }
    scheck("stress: 15000 IPC messages", ok == 1);
    scheck("stress: queue empty at end",
           ipc_recv(1, &(uint32_t){0}, &(uint32_t){0}, &(uint32_t){0}) == -1);

    ipc_init();
}

/* ---- Stress: full 32-task pool with priorities ---- */
static void stest_full_pool(void)
{
    sched_init();
    int ok = 1;
    for (int i = 0; i < 32; i++) {
        if (sched_create(sdummy, (uint8_t)i) < 0) ok = 0;
    }
    scheck("stress: fill 32 with varied priorities", ok == 1);
    scheck("stress: alive count = 32", sched_alive_count() == 32);

    /* Kill all */
    for (int i = 0; i < 32; i++) sched_kill((uint32_t)i);
    scheck("stress: killed all 32", sched_alive_count() == 0);

    /* Refill */
    ok = 1;
    for (int i = 0; i < 32; i++) {
        if (sched_create(sdummy, 0) < 0) ok = 0;
    }
    scheck("stress: refill 32 works", ok == 1);
    sched_init();
}

/* ---- Stress: high priority churn ---- */
static void stest_priority_churn(void)
{
    sched_init();
    int ok = 1;
    for (int i = 0; i < 1000; i++) {
        uint8_t pri = (uint8_t)(i % 32);
        int t = sched_create(sdummy, pri);
        if (t < 0) { ok = 0; break; }
        /* Create another at same priority */
        int t2 = sched_create(sdummy, pri);
        if (t2 < 0) { ok = 0; break; }
        sched_kill((uint32_t)t);
        sched_kill((uint32_t)t2);
    }
    scheck("stress: 2000 create with priority churn", ok == 1);
    sched_init();
}

void selftest_stress_run(void)
{
    hal_uart_puts("=== STRESS TESTS ===\n");
    g_spass = 0;
    g_sfail = 0;

    stest_create_destroy_loop();
    stest_alloc_loop();
    stest_ipc_loop();
    stest_full_pool();
    stest_priority_churn();

    hal_uart_puts("=== STRESS: ");
    hal_uart_puthex(g_spass);
    hal_uart_puts(" PASS / ");
    hal_uart_puthex(g_sfail);
    hal_uart_puts(" FAIL ===\n");
}
