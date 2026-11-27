/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef GRUB_SETJMP_CPU_HEADER
#define GRUB_SETJMP_CPU_HEADER 1
/* s0..s6, sp, return address, gp; no FP registers in this build. */
typedef unsigned long grub_jmp_buf[10];
int grub_setjmp(grub_jmp_buf) RETURNS_TWICE;
void grub_longjmp(grub_jmp_buf,int) __attribute__((noreturn));
#endif
