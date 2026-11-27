/* SPDX-License-Identifier: BSD-2-Clause-Patent */
.text
.globl AlphaExceptionEntry
.ent AlphaExceptionEntry
AlphaExceptionEntry:
 br $27,1f
1:
 ldgp $29,0($27)
 lda $30,AlphaExceptionStackEnd
 lda $27,AlphaFatalException
 jsr $26,($27),AlphaFatalException
2: br $31,2b
.end AlphaExceptionEntry
.bss
.balign 16
AlphaExceptionStack:
.skip 32768
AlphaExceptionStackEnd:
.section .note.GNU-stack,"",@progbits
