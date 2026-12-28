@ SPDX-License-Identifier: MIT
@ Adapted from xzn/BootNTR source/misc.s (ntr_bins, c38e48fe) for Dualink.
@ Only the backdoor handler and kernel data-cache flush are used by the loader.

.global backdoorHandler
.type backdoorHandler, %function
backdoorHandler:
    ldr r3, [sp]
    push {lr}
    str sp, [r3, #-0x4]!
    mov sp, r3
    bl kernelCallback
    ldr r3, [sp], #4
    mov sp, r3
    pop {pc}

_flushEntireDataCache:
    MOV R0, #0
    MCR p15, 0, R0, c7, c14, 0
    MCR p15, 0, R0, c7, c10, 4
    BX LR
.global kFlushDataCache
.type kFlushDataCache, %function
kFlushDataCache:
    CMP R1, #0x4000
    BCS _flushEntireDataCache
    BIC R2, R0, #0x1F
    ADD R0, R0, R1
    ADD R0, R0, #0x1F
    BIC R0, R0, #0x1F
    CMP R2, R0
    BCS _flushDataCache_end
1:
    MCR p15, 0, R2, c7, c14, 1
    ADD R2, R2, #0x20
    CMP R2, R0
    BCC 1b
_flushDataCache_end:
    MOV R0, #0
    MCR p15, 0, R0, c7, c10, 4
    BX LR
