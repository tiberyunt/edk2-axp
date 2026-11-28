#!/usr/bin/env python3
"""Boot real DXE firmware, GRUB, and a virtual runtime handoff in QEMU."""
from pathlib import Path
import subprocess
import kotl_efi as e
OUT=e.ROOT/'build/edk2'
FLASH=e.ROOT/'build/edk2-flash/kotl-edk2-flash.bin'

def run(name,app,required,files=None,ram='128M',store=None):
    image=OUT/(name+'.img');e.esp.build(image,app.read_bytes(),files or {})
    variables=store or OUT/(name+'-variables.bin')
    if store is None:variables.unlink(missing_ok=True)
    command=[str(e.QEMU),'-M','kotl-ev9,variables-file='+str(variables),'-m',ram,
             '-nographic','-nic','none','-bios',str(FLASH),*e.nvme(image)]
    log=OUT/(name+'.log')
    with log.open('wb') as stream:
        result=subprocess.run(command,cwd=e.ROOT,stdin=subprocess.DEVNULL,stdout=stream,
                              stderr=subprocess.STDOUT,timeout=40)
    text=log.read_text(errors='replace')
    assert result.returncode==0,(name,result.returncode,log)
    assert 'FAIL:' not in text and 'ASSERT [' not in text,(name,log)
    for marker in ('PASS: upstream EDK II DXE allocator, protocols, events and Alpha context',
                   'PASS: EDK II DXE architectural protocols available; entering BDS',*required):
        assert marker in text,(name,marker,log)
    print(name+': PASS',flush=True)

if __name__=='__main__':
    run('firmware-app',OUT/'ALPHASMOKE.EFI',('PASS: EDK II ALPHA64 application and protocol ABI','EDK II EFI application returned'))
    run('firmware-grub',e.ROOT/'build/grub-native/GRUBAXP64.EFI',('388 arithmetic checks','PASS_EDK_GRUB'),
        {'grub.cfg':b'alpha_selftest\nset timeout=0\nmenuentry "EDK GRUB" {\n echo PASS_EDK_GRUB\n halt\n}\n'})
    run('firmware-runtime',OUT/'RUNTIMESMOKE.EFI',(
        'EDK II cooperative timer WaitForEvent','EDK II RTC validation','EDK II RTC set',
        'EDK II stale map key rejection','EDK II ExitBootServices','NVMe quiesced; IOMMU returned to default deny',
        'EDK II physical runtime RTC','EDK II nonidentity runtime map rejected','EDK II identity SetVirtualAddressMap','EDK II identity runtime RTC',
        'EDK II identity runtime variable','EDK II identity runtime variable write','EDK II physical stack runtime shutdown'))

    store=OUT/'firmware-boot-variables.bin';store.unlink(missing_ok=True)
    run('firmware-boot-seed',e.OUT/'BOOTCONFIG.EFI',('standard boot variables persisted',),store=store)
    run('firmware-boot-order',OUT/'ALPHASMOKE.EFI',(
        'BootNext consumed','Trying Boot0001','Hello from Alpha EFI!','Trying Boot0002',
        'EDK II boot option identity and optional data'),
        {'return.efi':(e.OUT/'HELLOAXP64.EFI').read_bytes(),
         'check.efi':(OUT/'ALPHASMOKE.EFI').read_bytes()},store=store)
