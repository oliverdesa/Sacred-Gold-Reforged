.syntax unified
.cpu arm946e-s
.thumb
.section .text

.global hg_create_logic_heap
.thumb_func
hg_create_logic_heap:
    // Separate opponent clients can overlap AI scripts; captures need graphics.
    ldr r3, =0x021E5F00
    ldr r3, [r3]
#ifdef HG_ALLOW_PARTNERS
    cmp r3, #0x4B
    bne two_opponents
    movs r2, #1
    lsls r2, r2, #17
    b allocate
two_opponents:
#endif
    cmp r3, #0x13
    bne allocate
    movs r2, #7
    lsls r2, r2, #14
allocate:
    ldr r3, =0x02230235
    bx r3
    .ltorg
