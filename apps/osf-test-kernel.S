/* Execute the OSF ABI from real K and U mode. SPDX-License-Identifier: MIT */
.text
.globl pal_test_kernel,pal_test_kernel_end
pal_test_kernel:
 br $8,base
base:
 lda $8,-4($8)
 mov $17,$10 /* Original legacy root, supplied by the loader. */
 lda $16,7($31)
 call_pal 0x35
 lda $16,0x7654($31)
 call_pal 0x37
 lda $16,if_entry-pal_test_kernel($8)
 lda $17,3($31)
 call_pal 0x34
 lda $16,mm_entry-pal_test_kernel($8)
 lda $17,2($31)
 call_pal 0x34
 lda $16,unalign_entry-pal_test_kernel($8)
 lda $17,4($31)
 call_pal 0x34
 lda $16,sys_entry-pal_test_kernel($8)
 lda $17,5($31)
 call_pal 0x34
 lda $16,arith_entry-pal_test_kernel($8)
 lda $17,1($31)
 call_pal 0x34
 lda $16,int_entry-pal_test_kernel($8)
 clr $17
 call_pal 0x34
 lda $29,0x123($31)
 clr $9
 lda $16,0x456($31)
 call_pal 0x80
 cmpeq $9,1,$1
 beq $1,bad
 .long 0x00000040 /* Reserved CALL_PAL encoding. */
 cmpeq $9,2,$1
 beq $1,bad
 ldq_l $0,1($30)
 cmpeq $9,3,$1
 beq $1,bad
 ldq $0,0($31)
 cmpeq $9,4,$1
 beq $1,bad
 /* Floating enable faults retry the original instruction, arithmetic skips it. */
 lda $9,10($31)
 cpys $f0,$f0,$f0
 cmpeq $9,11,$1
 beq $1,bad
 clr $16
 call_pal 0x2b
 lda $1,-1($31)
 srl $1,1,$1
 addq/v $1,1,$2
 cmpeq $9,12,$1
 beq $1,bad
 /* A self IPI stays masked at IPL7, then is delivered through entInt. */
 clr $14
 clr $16
 call_pal 0x0d
 bne $14,bad
 clr $16
 call_pal 0x35
wait_ipi:
 beq $14,wait_ipi
 lda $16,7($31)
 call_pal 0x35
 lda $9,4($31)
 /* Two full PCB switches, including stack/USP/UNIQUE/FEN and RPCC offset. */
 lda $11,0x6000($8)
 lda $1,0x3e00($8)
 stq $1,0($11)
 lda $1,0x55($31)
 stq $1,8($11)
 srl $10,13,$1
 stq $1,16($11)
 lda $1,0x1357($31)
 stq $1,24($11)
 lda $1,0x2468($31)
 stq $1,32($11)
 lda $1,1($31)
 stq $1,40($11)
 mov $30,$12
 mov $11,$16
 call_pal 0x30
 mov $0,$13
 lda $1,0x3e00($8)
 cmpeq $30,$1,$1
 beq $1,bad
 call_pal 0x9e
 lda $1,0x2468($31)
 cmpeq $0,$1,$1
 beq $1,bad
 call_pal 0x3a
 cmpeq $0,0x55,$1
 beq $1,bad
 lda $9,5($31)
 rpcc $1
 srl $1,32,$2
 addl $1,$2,$1
 lda $2,0x1357($31)
 subl $1,$2,$1
 blt $1,bad
 lda $2,1($31)
 sll $2,24,$2
 cmpult $1,$2,$1
 beq $1,bad
 /* Demand mapped KSEG must expose the old, public bootstrap PCB. */
 lda $1,-1($31)
 sll $1,42,$1
 addq $1,$13,$1
 ldq $2,0($1)
 cmpeq $2,$12,$1
 beq $1,bad
 /* A translated KSEG page may still be F-only: deliver ACV, never refill-loop. */
 lda $9,8($31)
 lda $1,-1($31)
 sll $1,42,$1
 ldah $1,0x200($1)
 ldq $0,0($1)
 cmpeq $9,9,$1
 beq $1,bad
 mov $13,$16
 call_pal 0x30
 cmpeq $0,$11,$1
 beq $1,bad
 cmpeq $30,$12,$1
 beq $1,bad
 lda $9,6($31)
 /* SWPPAL must reject VMS's variant without damaging the active context. */
 lda $16,1($31)
 call_pal 0x0a
 cmpeq $0,1,$1
 beq $1,bad
 lda $16,0x6000($8)
 call_pal 0x38
 lda $30,-48($30)
 lda $1,8($31)
 stq $1,0($30)
 lda $1,user_entry-pal_test_kernel($8)
 stq $1,8($30)
 stq $29,16($30)
 stq $31,24($30)
 stq $31,32($30)
 stq $31,40($30)
 call_pal 0x3f /* RTI to U, switching to USP. */
 br $31,bad
if_entry:
 lda $1,0x7654($31)
 cmpeq $29,$1,$1
 beq $1,bad
 ldq $1,0($30)
 and $1,8,$1
 bne $1,user_break
 cmpeq $9,0,$1
 beq $1,illegal
 bne $16,bad
 ldq $1,16($30)
 lda $2,0x123($31)
 cmpeq $1,$2,$1
 beq $1,bad
 ldq $1,24($30)
 lda $2,0x456($31)
 cmpeq $1,$2,$1
 beq $1,bad
 br $31,if_done
illegal:
 cmpeq $16,3,$1
 bne $1,fen
 cmpeq $16,4,$1
 beq $1,bad
if_done:
 addq $9,1,$9
 call_pal 0x3f
 br $31,bad
unalign_entry:
 cmpeq $9,2,$1
 beq $1,bad
 cmpeq $17,0x2b,$1 /* LDQ_L requires alignment on EV9. */
 beq $1,bad
 bne $18,bad
 lda $9,3($31)
 call_pal 0x3f
 br $31,bad
mm_entry:
 cmpeq $9,8,$1
 bne $1,mm_access
 cmpeq $9,3,$1
 beq $1,bad
 bne $16,bad
 bne $17,bad /* TNV */
 bne $18,bad /* Read */
 br $31,mm_skip
mm_access:
 cmpeq $17,1,$1
 beq $1,bad
 bne $18,bad
mm_skip:
 ldq $1,8($30)
 lda $1,4($1)
 stq $1,8($30)
 addq $9,1,$9
 call_pal 0x3f
 br $31,bad
fen:
 lda $16,1($31)
 call_pal 0x2b
 ldq $1,8($30)
 lda $1,-4($1)
 stq $1,8($30)
 lda $9,11($31)
 call_pal 0x3f
 br $31,bad
arith_entry:
 beq $16,bad
 lda $9,12($31)
 call_pal 0x3f
 br $31,bad
int_entry:
 bne $16,bad
 lda $14,1($31)
 call_pal 0x3f
 br $31,bad
sys_entry:
 lda $9,7($31)
 ldq $1,0($30)
 cmpeq $1,8,$1
 beq $1,bad
 lda $1,0x1111($31)
 cmpeq $16,$1,$1
 beq $1,bad
 lda $0,42($31)
 call_pal 0x3d
 br $31,bad
user_break:
 cmpeq $0,42,$1
 beq $1,bad
 stq $31,0($30) /* Return to the kernel continuation, using the K stack. */
 lda $1,finished-pal_test_kernel($8)
 stq $1,8($30)
 call_pal 0x3f
 br $31,bad
finished:
 br $9,print
 .asciz "KOTL OSF PCB EXCEPTIONS USER SYSCALL PASS\r\n"
.balign 4
bad:
 lda $17,48($9)
 lda $16,0x100($31)
 call_pal 0x09
 br $9,print
 .asciz "KOTL OSF ABI FAIL\r\n"
.balign 4
print:
 ldbu $17,0($9)
 beq $17,done
 lda $16,0x100($31)
 call_pal 0x09
 lda $9,1($9)
 br $31,print
done:
 call_pal 0
 br $31,.
.org 0x4000
user_entry:
 lda $16,0x1111($31)
 call_pal 0x83
 call_pal 0x80
 br $31,.
pal_test_kernel_end:
.section .note.GNU-stack,"",@progbits
