// Called inside the bounds-checked capacity query, replacing GetBase's BL.
.syntax unified
.cpu arm946e-s
.thumb
.section .text
.global hg_sound_capacity_base
.thumb_func
hg_sound_capacity_base:
    push {r3, lr}
    ldr r3, =0x02210E01
    blx r3
    cmp r0, #0
    bne valid_heap
    pop {r2, r3}
    // Skip MOV r1,#4 and the heap-object query; return zero to its epilogue.
    adds r3, #6
    bx r3
valid_heap:
    pop {r3, pc}
    .ltorg
