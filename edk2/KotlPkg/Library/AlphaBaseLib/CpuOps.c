/* SPDX-License-Identifier: BSD-2-Clause-Patent */
#include <Base.h>
#include <Library/BaseLib.h>
UINT64 EFIAPI AlphaReadStatus(VOID);
VOID EFIAPI AlphaWriteStatus(UINT64);
VOID EFIAPI EnableInterrupts(VOID){AlphaWriteStatus(AlphaReadStatus()|1);}
VOID EFIAPI DisableInterrupts(VOID){AlphaWriteStatus(AlphaReadStatus()&~1ULL);}
BOOLEAN EFIAPI GetInterruptState(VOID){return (BOOLEAN)(AlphaReadStatus()&1);}
VOID EFIAPI CpuPause(VOID){__asm__ volatile("mb":::"memory");}
VOID EFIAPI MemoryFence(VOID){__asm__ volatile("mb":::"memory");}
VOID EFIAPI SpeculationBarrier(VOID){__asm__ volatile("mb":::"memory");}
VOID EFIAPI CpuBreakpoint(VOID){__asm__ volatile("call_pal 0x80":::"memory");}
