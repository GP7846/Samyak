#include <stdint.h>
#include "syscall.h"
#include "../hal/hal_uart.h"
#include "sched.h"
#include "ipc.h"
#include "alloc.h"
#include "power.h"
#include "power.h"

#define OFF_A0  32
#define OFF_A1  36
#define OFF_A2  40
#define OFF_A7  60

#define USER_REGION_START 0x80400000UL
#define USER_REGION_END   0x80800000UL

static int in_user_region(uint32_t addr, uint32_t size)
{
    if (addr < USER_REGION_START) return 0;
    if (size == 0) return (addr < USER_REGION_END) ? 1 : 0;
    if (addr + size < addr) return 0;   /* overflow */
    if (addr + size > USER_REGION_END) return 0;
    return 1;
}

uint32_t syscall_dispatch(uint32_t sp, uint32_t mepc)
{
    uint32_t *frame = (uint32_t *)sp;
    uint32_t n  = frame[OFF_A7 / 4];
    uint32_t a0 = frame[OFF_A0 / 4];
    uint32_t a1 = frame[OFF_A1 / 4];
    uint32_t a2 = frame[OFF_A2 / 4];

    uint32_t ret = 0;
    uint32_t do_switch = 0;
    uint32_t advance_mepc = 1;

    switch (n) {

    case SYS_PUTS: {
        if (!in_user_region(a0, 1)) { ret = (uint32_t)-1; break; }
        uint32_t p = a0;
        while (p < USER_REGION_END) {
            char c = *(const char *)p;
            if (c == 0) break;
            hal_uart_putc(c);
            p++;
        }
        break;
    }

    case SYS_YIELD: do_switch = 1; break;

    case SYS_EXIT:
        sched_kill_current();
        do_switch = 1;
        break;

    case SYS_SEND:
        /* Validate receiver + pointer range */
        if (a0 >= MAX_TASKS) { ret = (uint32_t)-1; break; }
        if (!in_user_region(a1, a2)) { ret = (uint32_t)-1; break; }
        if (a2 == 0 || a2 > 4096U) { ret = (uint32_t)-1; break; }
        ret = (uint32_t)ipc_send(sched_current_id(), a0, a1, a2);
        break;

    case SYS_RECV: {
        uint32_t from, ptr, size;
        int r = ipc_recv(sched_current_id(), &from, &ptr, &size);
        if (r < 0) {
            sched_block_current();
            do_switch = 1;
            advance_mepc = 0;
        } else {
            ret = from;
            frame[OFF_A1 / 4] = ptr;
            frame[OFF_A2 / 4] = size;
        }
        break;
    }

    case SYS_SLEEP:
        if (a0 > 100000U) { ret = (uint32_t)-1; break; }
        sched_sleep_current(a0);
        do_switch = 1;
        break;

    case SYS_TIME:  ret = sched_get_tick(); break;
    case SYS_GETPID: ret = sched_current_id(); break;
    case SYS_ALLOC: ret = alloc_block(sched_current_id()); break;
    case SYS_FREE:  ret = (uint32_t)alloc_free(sched_current_id(), a0); break;

    case SYS_PEEK_U32:
        if (!in_user_region(a0, 4)) { ret = 0; break; }
        ret = *(volatile uint32_t *)a0;
        break;

    case SYS_SPAWN:
        if (a1 >= 32U && a1 != 0xFFU) { ret = (uint32_t)-1; break; }
        ret = (uint32_t)sched_spawn(a0, (uint8_t)a1);
        break;

    case SYS_POWER_STATS:
        switch (a0) {
        case 0: ret = power_total_ticks(); break;
        case 1: ret = power_idle_ticks();  break;
        case 2: ret = power_current_state(); break;
        default: ret = 0; break;
        }
        break;

    default:
        ret = (uint32_t)-1;
        break;
    }

    frame[OFF_A0 / 4] = ret;

    if (advance_mepc != 0U) {
        uint32_t new_mepc = mepc + 4;
        __asm__ volatile("csrw mepc, %0" : : "r"(new_mepc));
    }

    if (do_switch != 0U) return sched_tick(sp);
    return sp;
}
