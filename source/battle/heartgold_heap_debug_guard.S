// Some imported allocation callers omit the optional debug filename.
.syntax unified
.cpu arm946e-s
.thumb
.section .text
.global hg_heap_debug_byte
.thumb_func
hg_heap_debug_byte:
    cmp r5, #0
    beq empty_name
    ldrsb r1, [r5, r2]
    b store_byte
empty_name:
    movs r1, #0
store_byte:
    strb r1, [r0, r2]
    bx lr
