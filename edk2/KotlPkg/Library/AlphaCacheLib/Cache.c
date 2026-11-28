/* QEMU EV9 is data-cache coherent. Instruction synchronization needs IMB.
 * SPDX-License-Identifier: BSD-2-Clause-Patent */
#include <Base.h>
#include <Library/CacheMaintenanceLib.h>
VOID EFIAPI InvalidateInstructionCache(VOID){__asm__ volatile("mb; .long 0x60005400":::"memory");}
VOID *EFIAPI InvalidateInstructionCacheRange(VOID *p,UINTN n){(void)n;InvalidateInstructionCache();return p;}
VOID EFIAPI WriteBackInvalidateDataCache(VOID){__asm__ volatile("mb":::"memory");}
VOID EFIAPI WriteBackDataCache(VOID){WriteBackInvalidateDataCache();}
VOID EFIAPI InvalidateDataCache(VOID){WriteBackInvalidateDataCache();}
VOID *EFIAPI WriteBackInvalidateDataCacheRange(VOID *p,UINTN n){(void)n;WriteBackInvalidateDataCache();return p;}
VOID *EFIAPI WriteBackDataCacheRange(VOID *p,UINTN n){return WriteBackInvalidateDataCacheRange(p,n);}
VOID *EFIAPI InvalidateDataCacheRange(VOID *p,UINTN n){return WriteBackInvalidateDataCacheRange(p,n);}
