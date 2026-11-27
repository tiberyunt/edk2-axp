/** Real DXE and runtime handoff integration test. SPDX-License-Identifier: BSD-2-Clause-Patent */
#include <Uefi.h>
#define ALIAS 0x200000000ULL
static EFI_GUID Vendor={0xac880dbe,0xc943,0x47e4,{0x82,0x22,0x1b,0x93,0x43,0x8e,0x11,0x29}};
static VOID Log(CONST CHAR8 *s)
{
 while(*s){while(!(*(volatile UINT8*)0x10000005&32)){}*(volatile UINT8*)0x10000000=*s++;}
 __asm__ volatile("mb":::"memory");
}
static VOID Check(BOOLEAN ok,CONST CHAR8 *message)
{
 if(ok){Log("PASS: ");Log(message);Log("\r\n");return;}
 Log("FAIL: ");Log(message);Log("\r\n");*(volatile UINT64*)0x02000100=0x3333;for(;;){}
}
VOID EFIAPI VirtualStack(EFI_RUNTIME_SERVICES *Runtime)
{
 /* Remove the physical syscon mapping: runtime MMIO must use converted
    pointers rather than succeeding through the retained identity map. */
 register UINT64 Root __asm__("$1");__asm__ volatile(".long 0x64200005":"=r"(Root));
 UINT64 *L2=(UINT64*)(UINTN)(*(UINT64*)(UINTN)Root&0x0000ffffffffc000ULL);
 UINT64 *L1=(UINT64*)(UINTN)(L2[0]&0x0000ffffffffc000ULL);
 UINT64 Saved=L1[1];L1[1]=0;__asm__ volatile("mb\n.long 0x74010005"::"r"(Root):"memory");
 EFI_TIME Time;UINT32 Value=0;UINTN Size=sizeof Value;
 Check(!EFI_ERROR(Runtime->GetTime(&Time,NULL)),"EDK II virtual runtime RTC");
 Check(!EFI_ERROR(Runtime->GetVariable(L"EdkRuntime",&Vendor,NULL,&Size,&Value))&&Value==0x12345678,"EDK II virtual runtime variable");
 Value=0x87654321;
 Check(!EFI_ERROR(Runtime->SetVariable(L"EdkRuntime",&Vendor,7,sizeof Value,&Value)),"EDK II virtual runtime variable write");
 L1[1]=Saved;__asm__ volatile(".long 0x64200005":"=r"(Root));
 __asm__ volatile("mb\n.long 0x74010005"::"r"(Root):"memory");
 Log("PASS: EDK II virtual stack runtime shutdown\r\n");
 Runtime->ResetSystem(EfiResetShutdown,EFI_SUCCESS,0,NULL);for(;;){}
}
extern VOID RuntimeStack(EFI_RUNTIME_SERVICES *,UINTN);
EFI_STATUS EFIAPI UefiMain(EFI_HANDLE Image,EFI_SYSTEM_TABLE *System)
{
 EFI_BOOT_SERVICES *Boot=System->BootServices;EFI_RUNTIME_SERVICES *Runtime=System->RuntimeServices;
 EFI_EVENT Timer;UINTN Index=~0ULL;
 EFI_STATUS s=Boot->CreateEvent(EVT_TIMER,0,NULL,NULL,&Timer);
 Check(!EFI_ERROR(s),"EDK II timer event allocation");
 Check(!EFI_ERROR(Boot->SetTimer(Timer,TimerRelative,500000)),"EDK II timer event arming");
 register UINT64 Status __asm__("$1");__asm__ volatile(".long 0x64200000":"=r"(Status));Check((Status&1)!=0,"EDK II interrupts enabled");
 Check(*(volatile UINT32*)0x03001008>0,"EDK II timer interrupt priority");
 Check(!EFI_ERROR(Boot->WaitForEvent(1,&Timer,&Index))&&Index==0,"EDK II hardware IRQ WaitForEvent");
 Boot->CloseEvent(Timer);
 EFI_TIME Time,Invalid;Check(!EFI_ERROR(Runtime->GetTime(&Time,NULL)),"EDK II RTC read");Invalid=Time;Invalid.Month=13;
 Check(Runtime->SetTime(&Invalid)==EFI_INVALID_PARAMETER,"EDK II RTC validation");
 Check(!EFI_ERROR(Runtime->SetTime(&Time)),"EDK II RTC set");
 UINT32 Value=0x12345678;Check(!EFI_ERROR(Runtime->SetVariable(L"EdkRuntime",&Vendor,7,sizeof Value,&Value)),"EDK II persistent variable");
 /* Install aliases in the existing 32 MiB leaf table. Keep the physical
    mapping while runtime image relocations and firmware pointers change. */
 register UINT64 Root __asm__("$1");__asm__ volatile(".long 0x64200005":"=r"(Root));
 UINT64 *L2=(UINT64*)(UINTN)(*(UINT64*)(UINTN)Root&0x0000ffffffffc000ULL);
 UINT64 *L1=(UINT64*)(UINTN)(L2[0]&0x0000ffffffffc000ULL);
 for(UINTN i=0;i<256;i++)L1[i+256]=L1[i];
 __asm__ volatile("mb\n.long 0x74010005"::"r"(Root):"memory");
 UINTN Size=0,Key,Stride;UINT32 Version;VOID *Map;
 Check(Boot->GetMemoryMap(&Size,NULL,&Key,&Stride,&Version)==EFI_BUFFER_TOO_SMALL,"EDK II memory map sizing");
 Size+=32*Stride;UINTN Capacity=Size;
 Check(!EFI_ERROR(Boot->AllocatePool(EfiLoaderData,Size,&Map)),"EDK II memory map buffer");
 /* Exercise the stale-key rejection, then take a fresh map for handoff. */
 Size=Capacity;Check(!EFI_ERROR(Boot->GetMemoryMap(&Size,Map,&Key,&Stride,&Version)),"EDK II memory map");
 EFI_PHYSICAL_ADDRESS Extra=0;Check(!EFI_ERROR(Boot->AllocatePages(AllocateAnyPages,EfiLoaderData,1,&Extra)),"EDK II stale-key fixture");
 Check(Boot->ExitBootServices(Image,Key)==EFI_INVALID_PARAMETER,"EDK II stale map key rejection");
 Boot->FreePages(Extra,1);Size=Capacity;
 Check(!EFI_ERROR(Boot->GetMemoryMap(&Size,Map,&Key,&Stride,&Version)),"EDK II final memory map");
 s=Boot->ExitBootServices(Image,Key);Check(!EFI_ERROR(s),"EDK II ExitBootServices");
 Check(!EFI_ERROR(Runtime->GetTime(&Time,NULL)),"EDK II physical runtime RTC");
 for(UINTN off=0;off<Size;off+=Stride){EFI_MEMORY_DESCRIPTOR *d=(VOID*)((UINT8*)Map+off);d->VirtualStart=(d->Attribute&EFI_MEMORY_RUNTIME)?d->PhysicalStart+ALIAS:0;}
 Check(!EFI_ERROR(Runtime->SetVirtualAddressMap(Size,Stride,Version,Map)),"EDK II SetVirtualAddressMap");
 UINT64 Stack;__asm__ volatile("mov $30,%0":"=r"(Stack));
 RuntimeStack(Runtime,Stack+ALIAS-256);for(;;){}
}
VOID EFIAPI ProcessLibraryConstructorList(EFI_HANDLE,EFI_SYSTEM_TABLE *);
VOID EFIAPI ProcessLibraryDestructorList(EFI_HANDLE,EFI_SYSTEM_TABLE *);
EFI_STATUS EFIAPI ProcessModuleEntryPointList(EFI_HANDLE,EFI_SYSTEM_TABLE *);
EFI_STATUS EFIAPI AlphaModuleEntry(EFI_HANDLE Image,EFI_SYSTEM_TABLE *System)
{ProcessLibraryConstructorList(Image,System);EFI_STATUS s=ProcessModuleEntryPointList(Image,System);ProcessLibraryDestructorList(Image,System);return s;}
