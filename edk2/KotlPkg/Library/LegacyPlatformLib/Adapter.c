/* Bridge the existing hardware drivers to EDK II's actual services.
 * No standalone allocator, image loader or event engine is linked here.
 * SPDX-License-Identifier: MIT */
#include "device-path.h"
#include "kotl.h"
#include "settings.h"
EFI_SYSTEM_TABLE system_table;
EFI_BOOT_SERVICES boot_services;
int boot_active=1;
EFI_HANDLE running_image;
static KOTL_BOOT_INFO Info;
static EFI_HANDLE Driver;
static EFI_STATUS (*CoreLoad)(uint8_t,EFI_HANDLE,void*,void*,UINTN,EFI_HANDLE*);
static EFI_STATUS (*CoreStart)(EFI_HANDLE,UINTN*,CHAR16**);
static struct {EFI_HANDLE logical,real;EFI_GUID guids[8];void *interfaces[8];unsigned count;} Handles[24];
EFI_STATUS protocol_publish(EFI_HANDLE logical,const EFI_GUID *guid,void *interface)
{
 unsigned slot=0;for(;slot<24;slot++)if(Handles[slot].logical==logical)break;
 if(slot==24){for(slot=0;slot<24;slot++)if(!Handles[slot].logical)break;if(slot==24)return EFI_OUT_OF_RESOURCES;Handles[slot].logical=logical;}
 if(Handles[slot].count==8)return EFI_OUT_OF_RESOURCES;
 EFI_GUID copy=*guid;EFI_STATUS s=boot_services.InstallProtocolInterface(&Handles[slot].real,&copy,0,interface);
 if(!s){unsigned n=Handles[slot].count++;Handles[slot].guids[n]=*guid;Handles[slot].interfaces[n]=interface;if(filesystem_handle==logical)filesystem_handle=Handles[slot].real;}
 return s;
}
void protocol_remove_handle(EFI_HANDLE logical)
{
 for(unsigned i=0;i<24;i++)if(Handles[i].logical==logical){for(unsigned n=0;n<Handles[i].count;n++)boot_services.UninstallProtocolInterface(Handles[i].real,&Handles[i].guids[n],Handles[i].interfaces[n]);memset(&Handles[i],0,sizeof Handles[i]);}
}
/* Runtime images occupy a retained tail arena. Reserve its free pages before
 * loaders run; describe boot-only allocations there as reserved to the OS. */
static EFI_STATUS (*CoreMap)(UINTN*,EFI_MEMORY_DESCRIPTOR*,UINTN*,UINTN*,uint32_t*);
static uint64_t RetainedBase;
static EFI_MEMORY_DESCRIPTOR RuntimeMap[256];
uint64_t KotlEdkRetainedBase(void){return RetainedBase;}
static EFI_STATUS runtime_map(UINTN *bytes,EFI_MEMORY_DESCRIPTOR *map,UINTN *key,UINTN *stride,uint32_t *version)
{
 UINTN capacity=bytes?*bytes:0;
 EFI_STATUS status=CoreMap(bytes,map,key,stride,version);
 if(status==EFI_BUFFER_TOO_SMALL) {
  /* Either retained-arena boundary may split an existing descriptor. */
  if(bytes && stride)*bytes+=2*(*stride);
  return status;
 }
 if(status)return status;
 uint64_t arena_end=Info.ram_base+Info.ram_size;
 UINTN extra=0,original=*bytes;
 for(UINTN at=0;at<original;at+=*stride) {
  EFI_MEMORY_DESCRIPTOR *d=(void*)((uint8_t*)map+at);
  uint64_t end=d->PhysicalStart+d->NumberOfPages*4096;
  if(d->PhysicalStart<RetainedBase && end>RetainedBase)extra+=*stride;
  if(d->PhysicalStart<arena_end && end>arena_end)extra+=*stride;
 }
 if(extra>capacity-original){*bytes=original+extra;return EFI_BUFFER_TOO_SMALL;}
 UINTN out=original+extra;
 /* Expand backwards without allocating or changing the map key. Preserve
  * descriptor extensions and attributes; split even when CoreMap has merged
  * boot allocations below the arena with its held BootServicesData pages. */
 for(UINTN at=original;at;at-=*stride) {
  uint8_t *source=(uint8_t*)map+at-*stride;
  EFI_MEMORY_DESCRIPTOR saved=*(EFI_MEMORY_DESCRIPTOR*)source;
  uint64_t cuts[4]={saved.PhysicalStart,0,0,0};unsigned n=1;
  uint64_t end=saved.PhysicalStart+saved.NumberOfPages*4096;
  if(saved.PhysicalStart<RetainedBase && end>RetainedBase)cuts[n++]=RetainedBase;
  if(saved.PhysicalStart<arena_end && end>arena_end)cuts[n++]=arena_end;
  cuts[n]=end;
  while(n) {
   --n;out-=*stride;
   uint8_t *destination=(uint8_t*)map+out;
   if(destination!=source)memcpy(destination,source,*stride);
   EFI_MEMORY_DESCRIPTOR *d=(void*)destination;
   d->PhysicalStart=cuts[n];d->NumberOfPages=(cuts[n+1]-cuts[n])/4096;
   if(saved.VirtualStart)d->VirtualStart=saved.VirtualStart+cuts[n]-saved.PhysicalStart;
   if(cuts[n]>=RetainedBase && cuts[n]<arena_end && !(saved.Attribute&(1ULL<<63)))
    d->Type=EfiReservedMemoryType;
  }
 }
 *bytes=original+extra;
 return EFI_SUCCESS;
}
EFI_STATUS KotlEdkValidateRuntime(void)
{
 UINTN bytes=sizeof(RuntimeMap),key,stride;uint32_t version;
 EFI_STATUS s=CoreMap(&bytes,RuntimeMap,&key,&stride,&version);if(s)return s;
 for(UINTN at=0;at<bytes;at+=stride) {
  EFI_MEMORY_DESCRIPTOR *d=(void*)((uint8_t*)RuntimeMap+at);
  if((d->Type==EfiRuntimeServicesCode || d->Type==EfiRuntimeServicesData) &&
     (d->PhysicalStart<RetainedBase || d->PhysicalStart>Info.ram_base+Info.ram_size ||
      d->NumberOfPages>(Info.ram_base+Info.ram_size-d->PhysicalStart)/4096))
      return EFI_UNSUPPORTED;
 }
 return EFI_SUCCESS;
}
static void fence_runtime(void)
{
 RetainedBase=Info.ram_base+Info.ram_size-0x1000000;
 CoreMap=boot_services.GetMemoryMap;
 UINTN bytes=sizeof(RuntimeMap),key,stride;uint32_t version;
 EFI_STATUS s=CoreMap(&bytes,RuntimeMap,&key,&stride,&version);if(s)halt();
 for(UINTN at=0;at<bytes;at+=stride) {
  EFI_MEMORY_DESCRIPTOR *d=(void*)((uint8_t*)RuntimeMap+at);
  uint64_t end=d->PhysicalStart+d->NumberOfPages*4096;
  if(d->Type==EfiConventionalMemory && end>RetainedBase && d->PhysicalStart<Info.ram_base+Info.ram_size) {
   EFI_PHYSICAL_ADDRESS start=d->PhysicalStart>RetainedBase?d->PhysicalStart:RetainedBase;
   s=boot_services.AllocatePages(AllocateAddress,EfiBootServicesData,(end-start)/4096,&start);
   if(s){puts_serial("FAIL: EDK II runtime fence allocation ");hex_serial(start);puts_serial(" status ");hex_serial(s);puts_serial("\n");halt();}
  }
 }
 if(KotlEdkValidateRuntime()) {puts_serial("FAIL: EDK II runtime images exceed retained arena\n");halt();}
 system_table.BootServices->GetMemoryMap=runtime_map;
 boot_services.GetMemoryMap=runtime_map;
 system_table.BootServices->Hdr.CRC32=0;
 boot_services.CalculateCrc32(system_table.BootServices,system_table.BootServices->Hdr.HeaderSize,
                            &system_table.BootServices->Hdr.CRC32);
 puts_serial("EDK II retained runtime arena reserved\n");
}
static void notify(EFI_EVENT event,void *context){(void)event;(void)context;}
void events_signal_group(const EFI_GUID *guid){EFI_EVENT event; if(!boot_services.CreateEventEx(EVT_NOTIFY_SIGNAL,TPL_CALLBACK,notify,0,guid,&event)){boot_services.SignalEvent(event);boot_services.CloseEvent(event);}}
static EFI_STATUS load(uint8_t policy,EFI_HANDLE parent,void *path,void *source,UINTN bytes,EFI_HANDLE *image)
{
 void *buffer=0;EFI_HANDLE device=0;EFI_STATUS s=EFI_SUCCESS;
 void *canonical=0;
 if(path) {
   if(!source){s=device_path_read(path,&buffer,&bytes,&device);source=buffer;}
   else{const void *tail;s=device_path_resolve(path,&device,&tail);}
   UINTN size=0,off=0;
   if(!s)s=device_path_validate(path,EFI_DP_MAX,&size,&off);
   if(!s){UINTN tail_size=size-off;s=boot_services.AllocatePool(EfiBootServicesData,42+tail_size,&canonical);if(!s){memcpy(canonical,partition_path.bytes,42);memcpy((uint8_t*)canonical+42,(uint8_t*)path+off,tail_size);}}
 }
 if(!s)s=CoreLoad(policy,parent?parent:Driver,canonical,source,bytes,image);
 if(buffer)boot_services.FreePool(buffer);if(canonical)boot_services.FreePool(canonical);return s;
}
static EFI_STATUS start(EFI_HANDLE image,UINTN *size,CHAR16 **data){EFI_HANDLE old=running_image;running_image=image;EFI_STATUS s=CoreStart(image,size,data);running_image=old;return s;}
void KotlLegacyInitialize(EFI_HANDLE image,EFI_SYSTEM_TABLE *table,KOTL_BOOT_INFO *info)
{
 Driver=image;Info=*info;native_boot_info=&Info;system_table=*table;boot_services=*table->BootServices;
 CoreLoad=boot_services.LoadImage;CoreStart=boot_services.StartImage;boot_services.LoadImage=load;boot_services.StartImage=start;
 serial_init();variables_init(table->RuntimeServices);settings_load();display_init();
 kotl_pal_init();
}
void KotlLegacyConsoleChar(char c){putchar_serial(c);}
uint32_t KotlLegacyKey(void){return platform_key();}
void KotlLegacyExit(void){EFI_STATUS s=platform_exit_boot();if(s)halt();boot_active=0;}
void KotlLegacyReset(uint32_t type){platform_reset(type);}
void KotlLegacyVirtualize(EFI_STATUS (*convert)(UINTN,void**))
{convert(0,(void**)&Info.syscon);convert(0,(void**)&native_boot_info);}
void KotlLegacyBoot(void)
{
 fence_runtime();
 boot_manager();display_console(firmware_settings.graphics);
 if(boot_use_variables()){EFI_STATUS s=boot_options_run();if(s!=EFI_NOT_FOUND){if(boot_active)halt();return;}}
 void *buffer=0,*path=0;UINTN bytes=0;EFI_HANDLE device=0,image=0;
 EFI_STATUS s=boot_selected(&buffer,&bytes,&device);
 if(!s)s=device_path_file(u"\\EFI\\BOOT\\BOOTAXP64.EFI",&path);
 if(!s)s=load(1,Driver,path,buffer,bytes,&image);
 if(buffer)boot_services.FreePool(buffer);if(path)boot_services.FreePool(path);
 if(!s){static const EFI_GUID Ready={0x7ce88fb3,0x4bd7,0x4679,{0x87,0xa8,0xa8,0xd8,0xde,0xe5,0x0d,0x2b}};events_signal_group(&Ready);s=start(image,0,0);}
 puts_serial(s?"EDK II boot failed\n":"EDK II EFI application returned\n");
 if(image&&boot_active)boot_services.UnloadImage(image);
 halt();
}

void KotlLegacyConsoleAttribute(UINTN a){display_attribute(a);}
void KotlLegacyConsolePosition(UINTN x,UINTN y){display_cursor(x,y);}
