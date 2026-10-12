.section .text.boot
.global _start

_start:
    # Set stack pointer to top of RAM
    la sp, _stack_top

    # Clear BSS section
    la t0, _bss_start
    la t1, _bss_end
1:
    bgeu t0, t1, 2f
    sw zero, 0(t0)
    addi t0, t0, 4
    j 1b
2:

    # Disable all interrupts (mie = 0)
    csrw mie, zero

    # Jump to C main
    call kmain

    # If kmain returns, loop forever
3:
    j 3b
