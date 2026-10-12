#include <stdint.h>
#include "syscall.h"
#include "../hal/hal_uart.h"
#include "sched.h"

#define OFF_A0  32
#define OFF_A1  36
#define OFF_A2  40
#define OFF_A7  60

#define USER_REGION_START 0x80400000UL
#define USER_REGION_END   0x80800000UL

uint32_t syscall_dispatch(uint32_t sp, uint32_t mepc)
{
    uint32_t *frame = (uint32_t *)sp;
    uint32_t n  = frame[OFF_A7 / 4];
    uint32_t a0 = frame[OFF_A0 / 4];
    (void)frame[OFF_A1 / 4];
    (void)frame[OFF_A2 / 4];

    uint32_t ret = 0;
    uint32_t do_switch = 0;

    switch (n) {

    case SYS_PUTS: {
        if (a0 < USER_REGION_START || a0 >= USER_REGION_END) {
            ret = (uint32_t)-1;
            break;
        }
        uint32_t p = a0;
        while (p < USER_REGION_END) {
            char c = *(const char *)p;
            if (c == 0) break;
            hal_uart_putc(c);
            p++;
        }
        hal_uart_putc('\n');
        ret = 0;
        break;
    }

    case SYS_YIELD:
        do_switch = 1;
        break;

    case SYS_EXIT:
        sched_kill_current();
        do_switch = 1;
        break;

    default:
        ret = (uint32_t)-1;
        break;
    }

    frame[OFF_A0 / 4] = ret;

    uint32_t new_mepc = mepc + 4;
    __asm__ volatile("csrw mepc, %0" : : "r"(new_mepc));

    if (do_switch != 0U) {
        return sched_tick(sp);
    }
    return sp;
}
