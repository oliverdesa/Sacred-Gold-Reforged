// Enable the lower display after the Gen V battle input graphics are loaded.
.syntax unified
.cpu arm946e-s
.thumb
.section .text
.balign 4
.global hg_touch_display
.thumb_func
hg_touch_display:
    push {r4, lr}
    ldr r3, =0x02210905       // original GFL_BGSysSetBGEnabledB(mask, enabled)
    blx r3
    ldr r2, =0x04001000
    ldr r1, [r2]
    movs r0, #1
    lsls r0, r0, #16
    orrs r0, r1
    str r0, [r2]             // GXS_DispOn; preserve mode, layers and windows
    pop {r4, pc}
.ltorg
