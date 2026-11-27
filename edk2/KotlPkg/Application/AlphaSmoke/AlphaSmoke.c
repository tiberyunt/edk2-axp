/** @file Exercise the EDK II Alpha binding against real firmware protocols.
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 */
#include <Uefi.h>
#include <Protocol/LoadedImage.h>
#include <Guid/GlobalVariable.h>
STATIC_ASSERT(sizeof(UINTN)==8,"Alpha UINTN");
STATIC_ASSERT(sizeof(CHAR16)==2,"EFI CHAR16");
STATIC_ASSERT(sizeof(EFI_MEMORY_DESCRIPTOR)==40,"memory descriptor ABI");
STATIC_ASSERT(OFFSET_OF(EFI_SYSTEM_TABLE,BootServices)==96,"system table ABI");
EFI_STATUS EFIAPI UefiMain(EFI_HANDLE ImageHandle,EFI_SYSTEM_TABLE *SystemTable)
{
    EFI_GUID Guid=EFI_LOADED_IMAGE_PROTOCOL_GUID;
    EFI_LOADED_IMAGE_PROTOCOL *Loaded;
    EFI_STATUS Status=SystemTable->BootServices->HandleProtocol(ImageHandle,&Guid,(VOID**)&Loaded);
    if(EFI_ERROR(Status) || Loaded->SystemTable!=SystemTable || Loaded->ImageBase==NULL)
        return EFI_LOAD_ERROR;
    EFI_GUID Global=EFI_GLOBAL_VARIABLE;
    UINT16 Current=0;UINTN Bytes=sizeof Current;UINT32 Attributes=0;
    Status=SystemTable->RuntimeServices->GetVariable(L"BootCurrent",&Global,&Attributes,&Bytes,&Current);
    if(!EFI_ERROR(Status)) {
        if(Current!=2 || Attributes!=6 || Loaded->LoadOptionsSize!=3 ||
           ((UINT8*)Loaded->LoadOptions)[0]!=0x41 || ((UINT8*)Loaded->LoadOptions)[2]!=0x50)
            return EFI_LOAD_ERROR;
        SystemTable->ConOut->OutputString(SystemTable->ConOut,L"PASS: EDK II boot option identity and optional data\r\n");
    }
    SystemTable->ConOut->OutputString(SystemTable->ConOut,L"PASS: EDK II ALPHA64 application and protocol ABI\r\n");
    return EFI_SUCCESS;
}

VOID EFIAPI ProcessLibraryConstructorList(EFI_HANDLE,EFI_SYSTEM_TABLE *);
VOID EFIAPI ProcessLibraryDestructorList(EFI_HANDLE,EFI_SYSTEM_TABLE *);
EFI_STATUS EFIAPI ProcessModuleEntryPointList(EFI_HANDLE,EFI_SYSTEM_TABLE *);
/* Enter the actual AutoGen module wrapper, retaining its constructor/cleanup
   boundary. This application currently declares no library dependencies. */
EFI_STATUS EFIAPI AlphaModuleEntry(EFI_HANDLE ImageHandle,EFI_SYSTEM_TABLE *SystemTable)
{
    ProcessLibraryConstructorList(ImageHandle,SystemTable);
    EFI_STATUS Status=ProcessModuleEntryPointList(ImageHandle,SystemTable);
    ProcessLibraryDestructorList(ImageHandle,SystemTable);
    return Status;
}
