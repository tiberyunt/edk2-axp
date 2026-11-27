/* Leaf relocator copied outside Linux's destination range.
 * SPDX-License-Identifier: GPL-3.0-or-later */
.set noat
.set noreorder
.text
.globl alpha_linux_trampoline,alpha_linux_trampoline_end
alpha_linux_trampoline:
 /* Arguments: descriptors, parameter source, parameter destination, entry.
    No GP, stack, return address or references to the source GRUB image. */
 mov $16,$8
 lda $16,7($31)
 call_pal 0x35 /* OSF swpipl: mask interrupts before replacing firmware. */
1:
 ldq $1,0($8)
 ldq $2,8($8)
 ldq $3,16($8)
 ldq $4,24($8)
 beq $4,6f
2:
 beq $3,3f
 ldbu $5,0($1)
 stb $5,0($2)
 addq $1,1,$1
 addq $2,1,$2
 subq $3,1,$3
 subq $4,1,$4
 br $31,2b
3:
 beq $4,4f
 stb $31,0($2)
 addq $2,1,$2
 subq $4,1,$4
 br $31,3b
4:
 addq $8,32,$8
 br $31,1b
6:
 lda $3,8192($31)
7:
 ldbu $5,0($17)
 stb $5,0($18)
 addq $17,1,$17
 addq $18,1,$18
 subq $3,1,$3
 bne $3,7b
 mb
 call_pal 0x86 /* IMB */
 mov $19,$27
 jmp $31,($27),0
alpha_linux_trampoline_end:
.section .note.GNU-stack,"",@progbits
