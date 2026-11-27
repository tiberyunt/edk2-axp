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
}
void KotlLegacyConsoleChar(char c){putchar_serial(c);}
uint32_t KotlLegacyKey(void){return platform_key();}
void KotlLegacyExit(void){EFI_STATUS s=platform_exit_boot();if(s)halt();boot_active=0;}
void KotlLegacyReset(uint32_t type){platform_reset(type);}
void KotlLegacyVirtualize(EFI_STATUS (*convert)(UINTN,void**))
{convert(0,(void**)&Info.syscon);convert(0,(void**)&native_boot_info);}
void KotlLegacyBoot(void)
{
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
