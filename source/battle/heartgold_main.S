// Battle frame callback in overlay 129.
.syntax unified
.cpu arm946e-s
.thumb
.section .text
.equ state, 0x021E6100
.equ engine_delta, 0x15260

.thumb_func
.global hg_engine_main
hg_engine_main:
    push {r4, r5, r6, lr}
    movs r4, r0
    ldr r5, =state
    movs r2, #2
    str r2, [r5, #4]
    ldr r2, [r5, #8]
    adds r2, #1
    str r2, [r5, #8]
    ldr r3, =0x02219831 + engine_delta
    ldr r2, [r5, #20]
    cmp r2, #1
    beq call_main
    ldr r3, =0x0203E3AD
call_main:
    blx r3
#ifdef TRACE_RETURN
    // Diagnostic only. The engine returned to the frame callback.
    movs r2, #5
    str r2, [r5, #4]
#endif
    cmp r0, #0
    beq return_main
    movs r2, #3
    str r2, [r5, #4]
    ldr r2, [r4, #24]
    ldr r2, [r2, #20]
    str r2, [r5, #12]
return_main:
    pop {r4, r5, r6, pc}
    .ltorg
