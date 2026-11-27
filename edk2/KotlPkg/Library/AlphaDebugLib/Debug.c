/* SPDX-License-Identifier: BSD-2-Clause-Patent */
#include <Base.h>
#include <Library/DebugLib.h>
#include <Library/PrintLib.h>
static VOID Put(CONST CHAR8 *p){while(*p){volatile UINT8 *u=(VOID*)0x10000000;while(!(u[5]&32)){} if(*p=='\n')u[0]='\r';u[0]=*p++;__asm__ volatile("mb":::"memory");}}
VOID EFIAPI DebugVPrint(UINTN Level,CONST CHAR8 *Format,VA_LIST List){CHAR8 b[1024];if(Level&(0x80000000U|0x00400000U|0x40U|0x1U|0x2U)){AsciiVSPrint(b,sizeof b,Format,List);Put(b);}}
VOID EFIAPI DebugBPrint(UINTN Level,CONST CHAR8 *Format,BASE_LIST List){CHAR8 b[1024];if(Level&(0x80400043U)){AsciiBSPrint(b,sizeof b,Format,List);Put(b);}}
VOID EFIAPI DebugPrint(UINTN Level,CONST CHAR8 *Format,...){VA_LIST List;VA_START(List,Format);DebugVPrint(Level,Format,List);VA_END(List);}
VOID EFIAPI DebugAssert(CONST CHAR8 *File,UINTN Line,CONST CHAR8 *Text){DebugPrint(0x80000000U,"ASSERT %a:%u %a\n",File,Line,Text);*(volatile UINT64*)0x02000100=0x3333;for(;;){__asm__ volatile("mb");}}
VOID *EFIAPI DebugClearMemory(VOID *Buffer,UINTN Bytes){volatile UINT8 *p=Buffer;for(UINTN i=0;i<Bytes;i++)p[i]=0xaf;return Buffer;}
BOOLEAN EFIAPI DebugAssertEnabled(VOID){return TRUE;}
BOOLEAN EFIAPI DebugPrintEnabled(VOID){return TRUE;}
BOOLEAN EFIAPI DebugCodeEnabled(VOID){return TRUE;}
BOOLEAN EFIAPI DebugClearMemoryEnabled(VOID){return FALSE;}
BOOLEAN EFIAPI DebugPrintLevelEnabled(UINTN Level){return (Level&0x80400043U)!=0;}
