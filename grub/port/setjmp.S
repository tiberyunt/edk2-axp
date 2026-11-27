/* SPDX-License-Identifier: GPL-3.0-or-later */
.text
.globl grub_setjmp
.ent grub_setjmp
grub_setjmp:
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
.end grub_setjmp
.globl grub_longjmp
.ent grub_longjmp
grub_longjmp:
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
 lda $1,1($31)
 cmoveq $0,$1,$0
 ret $31,($26),1
.end grub_longjmp
.section .note.GNU-stack,"",@progbits
