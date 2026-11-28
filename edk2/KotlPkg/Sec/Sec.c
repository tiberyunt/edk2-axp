/* Native SEC-to-DXE PI HOB handoff. SPDX-License-Identifier: BSD-2-Clause-Patent */
#include <PiPei.h>
#include <KotlPlatform.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/PeCoffLib.h>
extern CONST UINT8 KotlDxeStart[],KotlDxeEnd[],KotlFvStart[],KotlFvEnd[];
static UINT64 *HobStorage;
static UINT8 *Next;
static VOID *Hob(UINT16 Type,UINT16 Size){Size=(Size+7)&~7;ASSERT(Next+Size+8<=(UINT8*)(HobStorage+2048));EFI_HOB_GENERIC_HEADER *h=(VOID*)Next;ZeroMem(h,Size);h->HobType=Type;h->HobLength=Size;Next+=Size;return h;}
static RETURN_STATUS EFIAPI ReadImage(VOID *Handle,UINTN Offset,UINTN *Size,VOID *Buffer)
{
 UINTN Length=KotlDxeEnd-KotlDxeStart;(void)Handle;
 if(Offset>Length || *Size>Length-Offset)return RETURN_LOAD_ERROR;
 CopyMem(Buffer,KotlDxeStart+Offset,*Size);return RETURN_SUCCESS;
}
VOID EFIAPI SecMain(KOTL_PLATFORM_INFO *Info)
{
 ASSERT(Info!=NULL && Info->Magic==0x4b4f544c424f4f54ULL && Info->RamSize>=0x4000000);
 DEBUG((DEBUG_INFO,"EDK II Kotl SEC: physical F-mode EV9, RAM %Lu MiB\n",Info->RamSize>>20));
 PE_COFF_LOADER_IMAGE_CONTEXT Image;ZeroMem(&Image,sizeof Image);
 Image.Handle=(VOID*)KotlDxeStart;Image.ImageRead=ReadImage;
 RETURN_STATUS Status=PeCoffLoaderGetImageInfo(&Image);ASSERT_RETURN_ERROR(Status);
 ASSERT(Image.ImageSize<0x1000000);
 Image.ImageAddress=0x101000000ULL;
 Status=PeCoffLoaderLoadImage(&Image);ASSERT_RETURN_ERROR(Status);
 Status=PeCoffLoaderRelocateImage(&Image);ASSERT_RETURN_ERROR(Status);
 __asm__ volatile("mb;call_pal 0x86":::"memory");
 HobStorage=(VOID*)(UINTN)(Info->RamBase+0x2000000);
 Next=(VOID*)HobStorage;
 EFI_HOB_HANDOFF_INFO_TABLE *Phit=Hob(EFI_HOB_TYPE_HANDOFF,sizeof *Phit);
 Phit->Version=EFI_HOB_HANDOFF_TABLE_VERSION;Phit->BootMode=BOOT_WITH_FULL_CONFIGURATION;
 Phit->EfiMemoryBottom=Info->RamBase;Phit->EfiMemoryTop=Info->RamBase+Info->RamSize;
 Phit->EfiFreeMemoryBottom=Info->RamBase+0x2000000;Phit->EfiFreeMemoryTop=Phit->EfiMemoryTop;
 EFI_HOB_RESOURCE_DESCRIPTOR *Resource=Hob(EFI_HOB_TYPE_RESOURCE_DESCRIPTOR,sizeof *Resource);
 Resource->ResourceType=EFI_RESOURCE_SYSTEM_MEMORY;
 Resource->ResourceAttribute=EFI_RESOURCE_ATTRIBUTE_PRESENT|EFI_RESOURCE_ATTRIBUTE_INITIALIZED|EFI_RESOURCE_ATTRIBUTE_TESTED|EFI_RESOURCE_ATTRIBUTE_UNCACHEABLE|EFI_RESOURCE_ATTRIBUTE_WRITE_COMBINEABLE|EFI_RESOURCE_ATTRIBUTE_WRITE_THROUGH_CACHEABLE|EFI_RESOURCE_ATTRIBUTE_WRITE_BACK_CACHEABLE;
 Resource->PhysicalStart=Info->RamBase;Resource->ResourceLength=Info->RamSize;
 EFI_HOB_MEMORY_ALLOCATION *Reserved=Hob(EFI_HOB_TYPE_MEMORY_ALLOCATION,sizeof *Reserved);
 Reserved->AllocDescriptor.MemoryBaseAddress=Info->RamBase;Reserved->AllocDescriptor.MemoryLength=0x1000000;Reserved->AllocDescriptor.MemoryType=EfiReservedMemoryType;
 EFI_HOB_MEMORY_ALLOCATION_MODULE *Module=Hob(EFI_HOB_TYPE_MEMORY_ALLOCATION,sizeof *Module);
 CopyGuid(&Module->MemoryAllocationHeader.Name,&gEfiHobMemoryAllocModuleGuid);
 Module->MemoryAllocationHeader.MemoryBaseAddress=Image.ImageAddress;
 Module->MemoryAllocationHeader.MemoryLength=ALIGN_VALUE(Image.ImageSize,0x4000);
 Module->MemoryAllocationHeader.MemoryType=EfiBootServicesCode;
 CONST EFI_GUID CoreGuid={0xd6a2cb7f,0x6a18,0x4e2f,{0xb4,0x3b,0x99,0x20,0xa7,0x33,0x70,0x0a}};
 CopyGuid(&Module->ModuleName,&CoreGuid);Module->EntryPoint=Image.EntryPoint;
 EFI_HOB_FIRMWARE_VOLUME *Fv=Hob(EFI_HOB_TYPE_FV,sizeof *Fv);
 Fv->BaseAddress=(UINTN)KotlFvStart;Fv->Length=KotlFvEnd-KotlFvStart;
 EFI_HOB_CPU *Cpu=Hob(EFI_HOB_TYPE_CPU,sizeof *Cpu);Cpu->SizeOfMemorySpace=44;Cpu->SizeOfIoSpace=16;
 EFI_HOB_GUID_TYPE *Platform=Hob(EFI_HOB_TYPE_GUID_EXTENSION,sizeof *Platform+sizeof *Info);
 CopyGuid(&Platform->Name,&gKotlPlatformHobGuid);CopyMem(Platform+1,Info,sizeof *Info);
 Phit->EfiEndOfHobList=(UINTN)Next;Hob(EFI_HOB_TYPE_END_OF_HOB_LIST,sizeof(EFI_HOB_GENERIC_HEADER));
 Phit->EfiFreeMemoryBottom=(UINTN)Next;
 DEBUG((DEBUG_INFO,"EDK II SEC: DXE Core at %Lx, HOBs %p\n",Image.EntryPoint,HobStorage));
 ((VOID(EFIAPI*)(VOID*))(UINTN)Image.EntryPoint)(HobStorage);
 CpuDeadLoop();
}
