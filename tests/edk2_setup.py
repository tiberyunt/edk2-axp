#!/usr/bin/env python3
"""Persist UNIX/VMS using the actual EDK II F10 setup and loader handoff."""
import struct
import kotl_efi as e
from kotl_ui import ui
from kotl_setup import navigate
flash=e.ROOT/'build/edk2-flash/kotl-edk2-flash.bin'
image=e.disk('edk2-pal-setup',(e.ROOT/'build/edk2/ALPHASMOKE.EFI').read_bytes())
settings=e.OUT/'edk2-pal-setup-settings.bin'
settings.unlink(missing_ok=True)
args=['-bios',str(flash),*e.nvme(image)]
required=('PASS: EDK II ALPHA64 application and protocol ABI','EDK II EFI application returned')
def personality():
    return struct.unpack('<Q14I',settings.read_bytes())[9]
ui('edk2-vms-save',args,setup=True,settings_file=settings,complete=False,
   actions=navigate(('ret','f10')),required=(*required,'VMS selected for future use','Firmware settings saved'))
assert personality()==1
pal=e.disk('edk2-vms-default',(e.OUT/'PALVMS.EFI').read_bytes())
e.run('edk2-vms-default',['-M','kotl-ev9,settings-file='+str(settings),'-bios',str(flash),*e.nvme(pal)],
      required=('PASS: unavailable VMS default rejected; explicit UNIX still discoverable',
                'KOTL PAL KERNEL HANDOFF PASS'))
ui('edk2-unix-discard',args,setup=True,settings_file=settings,complete=False,
   actions=navigate(('ret','esc')),required=(*required,'Firmware settings discarded'))
assert personality()==1
ui('edk2-unix-save',args,setup=True,settings_file=settings,complete=False,
   actions=navigate(('ret','f10')),required=(*required,'Firmware settings saved'))
assert personality()==0
print('EDK II UNIX/VMS persistence, unavailable-default rejection and explicit UNIX override passed.',flush=True)
