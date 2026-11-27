/* SPDX-License-Identifier: BSD-2-Clause-Patent */
.text
.globl _ModuleEntryPoint
.ent _ModuleEntryPoint
_ModuleEntryPoint:
 br $27,1f
1:
 ldgp $29,0($27)
 lda $30,SecStackEnd
 lda $1,__bss_start
 lda $2,__bss_end
2:
 cmpult $1,$2,$3
 beq $3,3f
 stq $31,0($1)
 addq $1,8,$1
 br $31,2b
3:
 lda $27,SecMain
 jsr $26,($27),SecMain
4: br $31,4b
.end _ModuleEntryPoint
.bss
.balign 16
SecStack:
.skip 65536
SecStackEnd:
.section .note.GNU-stack,"",@progbits
