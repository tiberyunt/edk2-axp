/* SPDX-License-Identifier: BSD-2-Clause-Patent */
#include <PiDxe.h>
#include <Library/CpuExceptionHandlerLib.h>
#include <Library/DebugLib.h>
extern VOID AlphaExceptionEntry(VOID);
VOID AlphaFatalException(VOID){register UINT64 cause __asm__("$1");__asm__ volatile(".long 0x64200102":"=r"(cause));DebugAssert("Alpha native trap",(UINTN)cause,"unhandled F-level exception");for(;;){}}
EFI_STATUS EFIAPI InitializeCpuExceptionHandlers(EFI_VECTOR_HANDOFF_INFO *Info)
{
    if(Info!=NULL)return EFI_UNSUPPORTED;
    /* Retained stage-one FVEC handles IMB and precise F failures. */
    return EFI_SUCCESS;
}
EFI_STATUS EFIAPI InitializeSeparateExceptionStacks(VOID *Buffer,UINTN *Bytes)
{
    if(Buffer!=NULL || Bytes!=NULL)return EFI_UNSUPPORTED;
    return EFI_SUCCESS; /* Entry always uses its private, static BSP stack. */
}
EFI_STATUS EFIAPI RegisterCpuInterruptHandler(EFI_EXCEPTION_TYPE Type,EFI_CPU_INTERRUPT_HANDLER Handler)
{(void)Type;(void)Handler;return EFI_UNSUPPORTED;}
VOID EFIAPI DumpCpuContext(EFI_EXCEPTION_TYPE Type,EFI_SYSTEM_CONTEXT Context)
{(void)Context;DebugPrint(DEBUG_ERROR,"Alpha exception %lu\n",(UINTN)Type);}
