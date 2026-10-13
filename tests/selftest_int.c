#include <stdint.h>
#include "../hal/hal_uart.h"
#include "../kernel/sched.h"
#include "../kernel/alloc.h"
#include "../kernel/ipc.h"
#include "../kernel/fs.h"

static uint32_t g_ipass = 0;
static uint32_t g_ifail = 0;

static void icheck(const char *name, int cond)
{
    if (cond) {
        hal_uart_puts("[PASS] ");
        hal_uart_puts(name);
        hal_uart_puts("\n");
        g_ipass++;
    } else {
        hal_uart_puts("[FAIL] ");
        hal_uart_puts(name);
        hal_uart_puts("\n");
        g_ifail++;
    }
}

static void idummy(void) { }

/* ---- Integration: file system roundtrip ---- */
static void itest_fs_roundtrip(void)
{
    const char *name = "it.txt";
    const uint8_t *data = (const uint8_t *)"integration-test-12345";
    uint32_t len = 22;

    int r = fs_create(name, data, len);
    icheck("int: fs_create returns 0", r == 0);

    int fd = fs_open(name);
    icheck("int: fs_open succeeds", fd >= 0);

    uint8_t buf[64];
    int got = fs_read(fd, buf, sizeof(buf));
    icheck("int: fs_read length matches", got == (int)len);

    int match = 1;
    for (int i = 0; i < got; i++) {
        if (buf[i] != data[i]) match = 0;
    }
    icheck("int: fs_read content matches", match == 1);

    int c = fs_close(fd);
    icheck("int: fs_close succeeds", c == 0);
}

/* ---- Integration: IPC pipeline through multiple hops ---- */
static void itest_ipc_pipeline(void)
{
    ipc_init();

    uint32_t payload_a = 0xAAAAAAAA;
    uint32_t payload_b = 0xBBBBBBBB;

    int s1 = ipc_send(0, 1, (uint32_t)&payload_a, 4);
    int s2 = ipc_send(1, 2, (uint32_t)&payload_b, 4);
    icheck("int: send A->1 OK", s1 == 0);
    icheck("int: send 1->2 OK", s2 == 0);

    uint32_t from, ptr, size;
    int r1 = ipc_recv(1, &from, &ptr, &size);
    icheck("int: recv at task 1", r1 == 0);
    icheck("int: sender id is 0", from == 0);
    icheck("int: ptr preserved", ptr == (uint32_t)&payload_a);

    int r2 = ipc_recv(2, &from, &ptr, &size);
    icheck("int: recv at task 2", r2 == 0);
    icheck("int: sender id is 1", from == 1);

    ipc_init();
}

/* ---- Integration: allocator isolation across tasks ---- */
static void itest_alloc_isolation(void)
{
    alloc_init();

    uint32_t a = alloc_block(0);
    uint32_t b = alloc_block(1);

    icheck("int: A allocated in A region", a == 0x80500000UL);
    icheck("int: B allocated in B region", b == 0x80504000UL);
    icheck("int: regions are distinct",    a != b);

    int fr = alloc_free(0, a);
    icheck("int: A free succeeds", fr == 0);

    uint32_t b2 = alloc_block(1);
    icheck("int: B still allocates after A free", b2 != 0);

    alloc_init();
}

/* ---- Integration: spawn creates real tasks ---- */
static void itest_spawn_pipeline(void)
{
    sched_init();
    sched_register_template(idummy, 1);

    int m = sched_create(idummy, 0);
    icheck("int: manager created", m == 0);

    int w1 = sched_spawn(0, 1);
    int w2 = sched_spawn(0, 1);
    icheck("int: spawn #1", w1 >= 0);
    icheck("int: spawn #2", w2 >= 0);
    icheck("int: 3 tasks alive", sched_alive_count() == 3);

    sched_kill(1);
    icheck("int: kill reduces alive", sched_alive_count() == 2);

    sched_init();
}

void selftest_integration_run(void)
{
    hal_uart_puts("=== INTEGRATION TESTS ===\n");
    g_ipass = 0;
    g_ifail = 0;

    itest_fs_roundtrip();
    itest_ipc_pipeline();
    itest_alloc_isolation();
    itest_spawn_pipeline();

    hal_uart_puts("=== INTEGRATION: ");
    hal_uart_puthex(g_ipass);
    hal_uart_puts(" PASS / ");
    hal_uart_puthex(g_ifail);
    hal_uart_puts(" FAIL ===\n");
}
