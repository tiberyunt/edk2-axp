/* F mode masks hardware IRQs; TPL uses logical state and polling safe points.
 * SPDX-License-Identifier: BSD-2-Clause-Patent */
#include <Base.h>
#include <Library/BaseLib.h>
UINT64 EFIAPI AlphaReadStatus(VOID);
VOID EFIAPI AlphaWriteStatus(UINT64);
VOID EFIAPI CpuPause(VOID)
{
 volatile UINT64 *Control=(VOID*)0x01007000;
 __asm__ volatile("mb":::"memory");
 if(Control[0] && Control[1] && !Control[2] && !Control[3]) {
  Control[2]=1;
  ((VOID(EFIAPI*)(VOID))(UINTN)Control[1])();
  Control[2]=0;
 }
}
VOID EFIAPI EnableInterrupts(VOID){AlphaWriteStatus(1);CpuPause();}
VOID EFIAPI DisableInterrupts(VOID){AlphaWriteStatus(0);}
BOOLEAN EFIAPI GetInterruptState(VOID){return (BOOLEAN)(AlphaReadStatus()&1);}
VOID EFIAPI MemoryFence(VOID){__asm__ volatile("mb":::"memory");}
VOID EFIAPI SpeculationBarrier(VOID){__asm__ volatile(".long 0x60005000":::"memory");}
VOID EFIAPI CpuBreakpoint(VOID){__asm__ volatile("call_pal 0x80":::"memory");}
