/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef KERNEL_CPU_TIME_HEADER
#define KERNEL_CPU_TIME_HEADER 1
static inline void grub_cpu_idle(void){__asm__ volatile("" ::: "memory");}
#endif
