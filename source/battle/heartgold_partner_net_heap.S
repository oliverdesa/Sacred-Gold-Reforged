// Offline two-opponent and NPC tag battles allocate no network work; retain a valid empty heap.
.syntax unified
.cpu arm946e-s
.thumb
.section .text
.global hg_partner_net_heap
.thumb_func
hg_partner_net_heap:
    ldr r3, =0x021E5F00
    ldr r3, [r3]
    cmp r3, #0x13
    beq offline
    cmp r3, #0x4B
    bne other_mode
offline:
    movs r2, #1
    lsls r2, r2, #8
    ldr r3, =0x02230235
    bx r3
other_mode:
    ldr r3, =0x021E5A89
    bx r3
    .ltorg
