#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../kernel/sched.h"
#include "../kernel/alloc.h"
#include "../kernel/ipc.h"

extern uint32_t syscall_dispatch(uint32_t sp, uint32_t mepc);

static uint32_t g_fpass = 0;
static uint32_t g_ffail = 0;

static void fcheck(const char *name, int cond)
{
    if (cond) {
        hal_uart_puts("[PASS] ");
        hal_uart_puts(name);
        hal_uart_puts("\n");
        g_fpass++;
    } else {
        hal_uart_puts("[FAIL] ");
        hal_uart_puts(name);
        hal_uart_puts("\n");
        g_ffail++;
    }
}

static void fdummy(void) { }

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

/* ---- Fault: syscalls with null / bad pointers ---- */
static void ftest_null_pointers(void)
{
    uint32_t frame[32];

    fcheck("null: SYS_PUTS(0)",      call_sys(frame, 1, 0, 0, 0) == -1);
    fcheck("null: SYS_PEEK(0)",      call_sys(frame, 11, 0, 0, 0) == 0);
    fcheck("null: SYS_SEND(0,0,0)",  call_sys(frame, 4, 0, 0, 0) == -1);
}

/* ---- Fault: overflow in size arguments ---- */
static void ftest_overflow(void)
{
    uint32_t frame[32];

    fcheck("ovf: send size=0xFFFFFFFF",
           call_sys(frame, 4, 1, 0x80500000, 0xFFFFFFFFU) == -1);

    fcheck("ovf: send near-end wrap",
           call_sys(frame, 4, 1, 0x807FFFF0, 0x00000020) == -1);

    fcheck("ovf: send addr max",
           call_sys(frame, 4, 1, 0xFFFFFFFFU, 4) == -1);
}

/* ---- Fault: extreme task IDs ---- */
static void ftest_bad_ids(void)
{
    uint32_t frame[32];

    fcheck("id: send to task 99",   call_sys(frame, 4, 99, 0x80500000, 4) == -1);
    fcheck("id: send to task 32",   call_sys(frame, 4, 32, 0x80500000, 4) == -1);
    fcheck("id: spawn bad template", call_sys(frame, 12, 999, 0, 0) == -1);
    fcheck("id: spawn bad priority", call_sys(frame, 12, 0, 99, 0) == -1);
    fcheck("id: sleep overflow",     call_sys(frame, 6, 0xFFFFFFFFU, 0, 0) == -1);
}

/* ---- Fault: queue stress ---- */
static void ftest_queue_stress(void)
{
    sched_init();
    sched_create(fdummy, 0);
    sched_create(fdummy, 1);
    ipc_init();

    /* Fill queue with 3 items */
    for (int i = 0; i < 3; i++) {
        ipc_send(0, 1, 0x80500000 + i * 4, 4);
    }

    /* 4th must fail */
    fcheck("queue: 4th send fails", ipc_send(0, 1, 0x80500000, 4) == -1);

    /* Drain all */
    uint32_t from, ptr, size;
    int drained = 0;
    while (ipc_recv(1, &from, &ptr, &size) == 0) drained++;
    fcheck("queue: drained all 3", drained == 3);

    /* Empty after drain */
    fcheck("queue: empty after drain",
           ipc_recv(1, &from, &ptr, &size) == -1);

    ipc_init();
}

/* ---- Fault: task slot exhaustion ---- */
static void ftest_slot_exhaustion(void)
{
    sched_init();

    int ok = 1;
    for (int i = 0; i < 32; i++) {
        if (sched_create(fdummy, 0) < 0) ok = 0;
    }
    fcheck("slots: filled 32",     ok == 1);
    fcheck("slots: 33rd fails",    sched_create(fdummy, 0) == -1);

    sched_init();
}

/* ---- Fault: kill blocked task, wake others ---- */
static void ftest_kill_blocked(void)
{
    sched_init();
    ipc_init();

    int t0 = sched_create(fdummy, 0);
    int t1 = sched_create(fdummy, 1);
    fcheck("kill: created 2 tasks", t0 == 0 && t1 == 1);
    fcheck("kill: alive is 2",      sched_alive_count() == 2);

    /* Kill task 1 */
    sched_kill(1);
    fcheck("kill: after kill alive", sched_alive_count() == 1);

    /* Send to dead task should fail */
    fcheck("kill: send to dead task fails",
           ipc_send(0, 1, 0x80500000, 4) == -1);

    sched_init();
}

/* ---- Fault: allocator boundaries ---- */
static void ftest_alloc_boundary(void)
{
    alloc_init();

    /* Allocate all 32 */
    uint32_t last = 0;
    for (int i = 0; i < 32; i++) {
        last = alloc_block(0);
        if (last == 0) break;
    }
    fcheck("alloc: 32nd succeeds",  last != 0);
    fcheck("alloc: 33rd fails",     alloc_block(0) == 0);

    /* Free with junk pointer */
    fcheck("alloc: free junk",      alloc_free(0, 0x12345678) == -1);
    fcheck("alloc: free task 99",   alloc_free(99, 0x80500000) == -1);

    alloc_init();
}

void selftest_fault_run(void)
{
    hal_uart_puts("=== FAULT INJECTION ===\n");
    g_fpass = 0;
    g_ffail = 0;

    ftest_null_pointers();
    ftest_overflow();
    ftest_bad_ids();
    ftest_queue_stress();
    ftest_slot_exhaustion();
    ftest_kill_blocked();
    ftest_alloc_boundary();

    hal_uart_puts("=== FAULT: ");
    hal_uart_puthex(g_fpass);
    hal_uart_puts(" PASS / ");
    hal_uart_puthex(g_ffail);
    hal_uart_puts(" FAIL ===\n");
}
