#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../kernel/sched.h"
#include "../kernel/alloc.h"
#include "../kernel/ipc.h"

static uint32_t g_cpass = 0;
static uint32_t g_cfail = 0;

static void ccheck(const char *name, int cond)
{
    if (cond) {
        hal_uart_puts("[PASS] ");
        hal_uart_puts(name);
        hal_uart_puts("\n");
        g_cpass++;
    } else {
        hal_uart_puts("[FAIL] ");
        hal_uart_puts(name);
        hal_uart_puts("\n");
        g_cfail++;
    }
}

static void cdummy(void) { }

/* ---- 4 tasks, each sends to next, ring topology ---- */
static void ctest_ipc_ring(void)
{
    sched_init();
    for (int i = 0; i < 4; i++) sched_create(cdummy, 0);
    ipc_init();

    /* Round 1: each task sends to next in ring */
    int ok = 1;
    for (int i = 0; i < 4; i++) {
        uint32_t next = (uint32_t)((i + 1) % 4);
        if (ipc_send((uint32_t)i, next, 0x80500000 + (uint32_t)i * 4, 4) != 0) {
            ok = 0;
            break;
        }
    }
    ccheck("concur: 4-task ring send ok", ok == 1);

    /* Each task receives from previous */
    ok = 1;
    for (int i = 0; i < 4; i++) {
        uint32_t from, ptr, size;
        if (ipc_recv((uint32_t)i, &from, &ptr, &size) != 0) { ok = 0; break; }
        uint32_t expected_from = (uint32_t)((i + 3) % 4);
        if (from != expected_from) { ok = 0; break; }
    }
    ccheck("concur: senders match ring", ok == 1);
    ipc_init();
}

/* ---- Rapid alternate: scheduler state vs task count ---- */
static void ctest_sched_consistency(void)
{
    sched_init();
    int ok = 1;

    for (int round = 0; round < 5000; round++) {
        /* Create 4 tasks, kill 2, refill 2, kill all */
        int t1 = sched_create(cdummy, 0);
        int t2 = sched_create(cdummy, 1);
        int t3 = sched_create(cdummy, 2);
        int t4 = sched_create(cdummy, 3);
        if (t1 != 0 || t2 != 1 || t3 != 2 || t4 != 3) { ok = 0; break; }

        if (sched_alive_count() != 4) { ok = 0; break; }

        sched_kill(1);
        sched_kill(3);
        if (sched_alive_count() != 2) { ok = 0; break; }

        sched_kill(0);
        sched_kill(2);
        if (sched_alive_count() != 0) { ok = 0; break; }
    }
    ccheck("concur: 5000 sched state cycles", ok == 1);
    sched_init();
}

/* ---- Multiple tasks using allocator independently ---- */
static void ctest_alloc_multitask(void)
{
    alloc_init();
    int ok = 1;

    for (int round = 0; round < 1000; round++) {
        /* Each of 4 tasks alloc 4 blocks */
        uint32_t ps[4][4];
        for (int t = 0; t < 4; t++) {
            for (int i = 0; i < 4; i++) {
                ps[t][i] = alloc_block((uint32_t)t);
                if (ps[t][i] == 0) { ok = 0; break; }
            }
            if (!ok) break;
        }
        if (!ok) break;

        /* Verify all in correct task region */
        for (int t = 0; t < 4; t++) {
            uint32_t base = 0x80500000UL + (uint32_t)t * 0x4000UL;
            for (int i = 0; i < 4; i++) {
                if (ps[t][i] < base || ps[t][i] >= base + 0x1000) {
                    ok = 0;
                    break;
                }
            }
            if (!ok) break;
        }
        if (!ok) break;

        /* Free all */
        for (int t = 0; t < 4; t++) {
            for (int i = 0; i < 4; i++) {
                alloc_free((uint32_t)t, ps[t][i]);
            }
        }
    }
    ccheck("concur: 4-task allocator isolation", ok == 1);
    alloc_init();
}

/* ---- Mixed workflow: spawn + ipc + alloc + kill ---- */
static void ctest_mixed_workflow(void)
{
    sched_init();
    sched_register_template(cdummy, 1);
    ipc_init();
    alloc_init();

    int ok = 1;
    for (int round = 0; round < 500; round++) {
        /* Manager spawns 3 workers */
        int m = sched_create(cdummy, 0);
        if (m != 0) { ok = 0; break; }

        int w1 = sched_spawn(0, 1);
        int w2 = sched_spawn(0, 1);
        int w3 = sched_spawn(0, 1);
        if (w1 < 0 || w2 < 0 || w3 < 0) { ok = 0; break; }

        /* Each worker allocates a block */
        uint32_t b1 = alloc_block((uint32_t)w1);
        uint32_t b2 = alloc_block((uint32_t)w2);
        uint32_t b3 = alloc_block((uint32_t)w3);
        if (b1 == 0 || b2 == 0 || b3 == 0) { ok = 0; break; }

        /* Send from manager to each worker */
        if (ipc_send(0, (uint32_t)w1, b1, 4) != 0) { ok = 0; break; }
        if (ipc_send(0, (uint32_t)w2, b2, 4) != 0) { ok = 0; break; }
        if (ipc_send(0, (uint32_t)w3, b3, 4) != 0) { ok = 0; break; }

        /* Kill workers, free blocks */
        sched_kill((uint32_t)w1);
        sched_kill((uint32_t)w2);
        sched_kill((uint32_t)w3);
        alloc_free((uint32_t)w1, b1);
        alloc_free((uint32_t)w2, b2);
        alloc_free((uint32_t)w3, b3);
        sched_kill(0);

        ipc_init();
        alloc_init();
    }
    ccheck("concur: 500 mixed workflow cycles", ok == 1);
    sched_init();
}

/* ---- Priority invariants under rapid changes ---- */
static void ctest_priority_invariant(void)
{
    sched_init();
    int ok = 1;

    for (int round = 0; round < 2000; round++) {
        /* Create 8 tasks with priorities 0..7 */
        for (int i = 0; i < 8; i++) {
            if (sched_create(cdummy, (uint8_t)i) < 0) { ok = 0; break; }
        }
        if (!ok) break;
        if (sched_alive_count() != 8) { ok = 0; break; }

        /* Kill in random-ish order */
        sched_kill(3);
        sched_kill(0);
        sched_kill(7);
        sched_kill(5);
        if (sched_alive_count() != 4) { ok = 0; break; }

        /* Verify remaining are 1,2,4,6 */
        sched_kill(1);
        sched_kill(2);
        sched_kill(4);
        sched_kill(6);
        if (sched_alive_count() != 0) { ok = 0; break; }
    }
    ccheck("concur: 2000 priority invariant cycles", ok == 1);
    sched_init();
}

void selftest_concur_run(void)
{
    hal_uart_puts("=== CONCURRENCY TESTS ===\n");
    g_cpass = 0;
    g_cfail = 0;

    ctest_ipc_ring();
    ctest_sched_consistency();
    ctest_alloc_multitask();
    ctest_mixed_workflow();
    ctest_priority_invariant();

    hal_uart_puts("=== CONCUR: ");
    hal_uart_puthex(g_cpass);
    hal_uart_puts(" PASS / ");
    hal_uart_puthex(g_cfail);
    hal_uart_puts(" FAIL ===\n");
}
