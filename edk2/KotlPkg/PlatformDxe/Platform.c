/* SPDX-License-Identifier: BSD-2-Clause-Patent */
#include <Uefi.h>
#include <KotlPlatform.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/HobLib.h>
#include <Library/UefiBootServicesTableLib.h>
static EFI_GUID TestGuid={0xe8e7a139,0xce2a,0x4e32,{0xa9,0x10,0x2e,0x74,0x0c,0x77,0x83,0x19}};
EFI_STATUS EFIAPI PlatformEntry(EFI_HANDLE Image,EFI_SYSTEM_TABLE *Table)
{
 ASSERT(Table==gST && Table->BootServices==gBS);
 ASSERT(GetFirstGuidHob(&gKotlPlatformHobGuid)!=NULL);
 VOID *Pool=NULL;EFI_STATUS Status=gBS->AllocatePool(EfiBootServicesData,4096,&Pool);ASSERT_EFI_ERROR(Status);
 SetMem(Pool,4096,0x5a);ASSERT(((UINT8*)Pool)[4095]==0x5a);Status=gBS->FreePool(Pool);ASSERT_EFI_ERROR(Status);
 EFI_HANDLE Handle=NULL;UINT64 Token=0x4b4f544c45444b32ULL;VOID *Found=NULL;
 Status=gBS->InstallProtocolInterface(&Handle,&TestGuid,EFI_NATIVE_INTERFACE,&Token);ASSERT_EFI_ERROR(Status);
 Status=gBS->HandleProtocol(Handle,&TestGuid,&Found);ASSERT_EFI_ERROR(Status);ASSERT(Found==&Token);
 Status=gBS->UninstallProtocolInterface(Handle,&TestGuid,&Token);ASSERT_EFI_ERROR(Status);
 EFI_EVENT Event;Status=gBS->CreateEvent(0,TPL_APPLICATION,NULL,NULL,&Event);ASSERT_EFI_ERROR(Status);
 Status=gBS->SignalEvent(Event);ASSERT_EFI_ERROR(Status);Status=gBS->CheckEvent(Event);ASSERT_EFI_ERROR(Status);Status=gBS->CloseEvent(Event);ASSERT_EFI_ERROR(Status);
 BASE_LIBRARY_JUMP_BUFFER Jump;volatile UINTN Resumed=0;
 UINTN Value=SetJump(&Jump);if(Value==0){Resumed=1;LongJump(&Jump,71);}ASSERT(Value==71 && Resumed==1);
 DEBUG((DEBUG_INFO,"PASS: upstream EDK II DXE allocator, protocols, events and Alpha context\n"));
 extern VOID KotlInstallServices(EFI_HANDLE,EFI_SYSTEM_TABLE *);
 KotlInstallServices(Image,Table);
 return EFI_SUCCESS;
}
