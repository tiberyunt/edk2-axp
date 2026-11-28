/* Integer-only Alpha firmware exception boundary. SPDX-License-Identifier: BSD-2-Clause-Patent */
.text
.globl SetJump
.ent SetJump
SetJump:
 stq $9,0($16)
 stq $10,8($16)
 stq $11,16($16)
 stq $12,24($16)
 stq $13,32($16)
 stq $14,40($16)
 stq $15,48($16)
 stq $30,56($16)
 stq $26,64($16)
 stq $29,72($16)
 clr $0
 ret $31,($26),1
.end SetJump
.globl InternalLongJump
.ent InternalLongJump
InternalLongJump:
 ldq $9,0($16)
 ldq $10,8($16)
 ldq $11,16($16)
 ldq $12,24($16)
 ldq $13,32($16)
 ldq $14,40($16)
 ldq $15,48($16)
 ldq $30,56($16)
 ldq $26,64($16)
 ldq $29,72($16)
 mov $17,$0
 ret $31,($26),1
.end InternalLongJump


.globl AlphaReadStatus
.ent AlphaReadStatus
AlphaReadStatus:
 ldah $1,0x100($31)
 ldq $0,0x7000($1)
 ret $31,($26),1
.end AlphaReadStatus
.globl AlphaWriteStatus
.ent AlphaWriteStatus
AlphaWriteStatus:
 ldah $1,0x100($31)
 stq $16,0x7000($1)
 mb
 ret $31,($26),1
.end AlphaWriteStatus
.globl InternalSwitchStack
.ent InternalSwitchStack
InternalSwitchStack:
 mov $16,$27
 mov $19,$30
 bic $30,15,$30
 mov $17,$16
 mov $18,$17
 jsr $26,($27),0
1: br $31,1b
.end InternalSwitchStack
.section .note.GNU-stack,"",@progbits
