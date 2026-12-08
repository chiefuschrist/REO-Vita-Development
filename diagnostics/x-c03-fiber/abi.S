.syntax unified
.arm
.fpu neon
.text
.align 2
.global fiber_abi_call
.type fiber_abi_call,%function
// int call(int (*fn)(void*), void* arg, const Pattern* in, Pattern* out).
// The invocation does not unwind or return an exception through this frame.
fiber_abi_call:
    push {r4-r8,r10,r11,lr}
    vpush {d8-d15}
    sub sp,sp,#8
    str r3,[sp,#4]
    mov ip,r0
    mov r0,r1
    add r3,r2,#32
    vldmia r3,{d8-d15}
    ldmia r2,{r4-r8,r10,r11}
    blx ip
    ldr r3,[sp,#4]
    stmia r3,{r4-r8,r10,r11}
    add r3,r3,#32
    vstmia r3,{d8-d15}
    add sp,sp,#8
    vpop {d8-d15}
    pop {r4-r8,r10,r11,pc}
.size fiber_abi_call,.-fiber_abi_call
.section .note.GNU-stack,"",%progbits
.text
.align 2
.global probe_run
.type probe_run,%function
probe_run:
    add r2,r0,#8
    ldr r1,[r0,#4]
    ldr r0,[r0]
    b sceFiberRun
.size probe_run,.-probe_run
.global probe_return
.type probe_return,%function
probe_return:
    add r1,r0,#8
    ldr r0,[r0,#4]
    b sceFiberReturnToThread
.size probe_return,.-probe_return
