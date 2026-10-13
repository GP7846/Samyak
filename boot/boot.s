.section .text.boot
.global _start

_start:
    /* Read hart ID. Non-zero harts park forever. */
    csrr t0, mhartid
    bnez t0, park_hart

    /* Hart 0: set stack, clear BSS, jump to kmain */
    la sp, _stack_top

    la t0, _bss_start
    la t1, _bss_end
1:
    bgeu t0, t1, 2f
    sw zero, 0(t0)
    addi t0, t0, 4
    j 1b
2:
    csrw mie, zero
    call kmain
3:
    j 3b

/* Parked hart: spin in WFI forever */
park_hart:
4:
    wfi
    j 4b
