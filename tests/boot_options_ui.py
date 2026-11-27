#!/usr/bin/env python3
"""F10 standard boot-variable persistence and F12 one-time override via QMP."""
import os
from pathlib import Path
import select
import struct
import tempfile
import time
import kotl_efi as e
from kotl_ui import ui,multi_esp


def records(raw):
    result={}
    for i in range(32):
        off=64+i*1184;attr,size,units=struct.unpack_from('<III',raw,off+16)
        if attr:result[raw[off+32:off+32+(units-1)*2].decode('utf-16le')]=raw[off+160:off+160+size]
    return result


def choose_second(key,read_until,command,data,proc):
    for name in ('right','ret','f10'):
        before=data.count(b'firmware-setup> ');key(name)
        if name=='f10':continue
        end=time.monotonic()+5
        while data.count(b'firmware-setup> ')<=before:
            if time.monotonic()>end:raise TimeoutError(name)
            if select.select([proc.stdout],[],[],.1)[0]:data.extend(os.read(proc.stdout.fileno(),65536))


with tempfile.TemporaryDirectory(prefix='boot-ui-',dir=e.OUT) as temporary:
    directory=Path(temporary);store=directory/'vars.bin'
    seed=e.disk('boot-ui-seed',(e.OUT/'BOOTCONFIG.EFI').read_bytes())
    e.run('boot-ui-seed',['-M','kotl-ev9,variables-file='+str(store),*e.nvme(seed)],
          required=('standard boot variables persisted',))
    image=e.disk('boot-ui-f12',(e.OUT/'BOOTAXP64.EFI').read_bytes())
    output=ui('boot-vars-f12',['-M','kotl-ev9,variables-file='+str(store),*e.nvme(image)])
    assert 'Trying Boot0001' not in output and 'BootNext' in records(store.read_bytes())
    store.unlink()
    two=multi_esp('boot-vars-f10',(e.OUT/'HELLOAXP64.EFI').read_bytes(),(e.OUT/'BOOTAXP64.EFI').read_bytes())
    ui('boot-vars-f10',['-M','kotl-ev9,variables-file='+str(store),*e.nvme(two)],setup=True,
       settings_file=directory/'settings.bin',actions=choose_second,required=('Firmware settings saved','Trying Boot0000'))
    values=records(store.read_bytes())
    assert values['BootOrder']==b'\0\0' and 'Boot0000' in values
    # Ignore private settings on restart: standard BootOrder must still select ESP 2.
    output=e.run('boot-vars-f10-restart',['-M','kotl-ev9,variables-file='+str(store),*e.nvme(two)],
                 required=('Trying Boot0000','ALPHA EFI SELFTEST COMPLETE'))
    assert 'Hello from Alpha EFI!' not in output
print('F10 BootOrder persistence and F12 override passed.',flush=True)
