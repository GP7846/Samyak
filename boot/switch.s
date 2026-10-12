.section .text
.global __task_resume
.align 4

/* void __task_resume(uint32_t sp, uint32_t entry) */
__task_resume:
    csrw mepc, a1

    /* Set mstatus.MPP = 3 (M-mode on mret): bits 12:11 */
    li   t0, 0x1800
    csrs mstatus, t0

    /* Set mstatus.MPIE = 1 (bit 7): so MIE becomes 1 after mret */
    li   t0, 0x80
    csrs mstatus, t0

    mv   sp, a0

    lw x1,   0(sp)
    lw x3,   4(sp)
    lw x4,   8(sp)
    lw x5,  12(sp)
    lw x6,  16(sp)
    lw x7,  20(sp)
    lw x8,  24(sp)
    lw x9,  28(sp)
    lw x10, 32(sp)
    lw x11, 36(sp)
    lw x12, 40(sp)
    lw x13, 44(sp)
    lw x14, 48(sp)
    lw x15, 52(sp)
    lw x16, 56(sp)
    lw x17, 60(sp)
    lw x18, 64(sp)
    lw x19, 68(sp)
    lw x20, 72(sp)
    lw x21, 76(sp)
    lw x22, 80(sp)
    lw x23, 84(sp)
    lw x24, 88(sp)
    lw x25, 92(sp)
    lw x26, 96(sp)
    lw x27,100(sp)
    lw x28,104(sp)
    lw x29,108(sp)
    lw x30,112(sp)
    lw x31,116(sp)

    addi sp, sp, 128
    mret
