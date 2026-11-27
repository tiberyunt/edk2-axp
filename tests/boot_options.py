#!/usr/bin/env python3
"""Boot variables and device paths over real NVMe, persistent variables and PE loading."""
from pathlib import Path
import hashlib
import struct
import tempfile
import zlib
import kotl_efi as e


def records(raw):
    found={}
    for i in range(32):
        off=64+i*1184
        attr,size,units=struct.unpack_from('<III',raw,off+16)
        if attr:
            name=raw[off+32:off+32+(units-1)*2].decode('utf-16le')
            found[name]=(off,bytearray(raw[off+160:off+160+size]))
    return found


def update(raw,name,value):
    off,_=records(raw)[name]
    raw[off+160:off+1184]=bytes(1024)
    if value is None:
        raw[off:off+1184]=bytes(1184)
    else:
        struct.pack_into('<I',raw,off+20,len(value))
        raw[off+160:off+160+len(value)]=value
    struct.pack_into('<I',raw,24,len(records(raw)))
    struct.pack_into('<I',raw,20,0)
    struct.pack_into('<I',raw,20,zlib.crc32(raw))


def run(label,path,image,required,slot=1):
    return e.run('boot-option-'+label,['-M','kotl-ev9,variables-file='+str(path),*e.nvme(image,slot=slot)],required=required)


with tempfile.TemporaryDirectory(prefix='boot-options-',dir=e.OUT) as temporary:
    directory=Path(temporary);store=directory/'vars.bin'
    seed=e.disk('boot-option-config',(e.OUT/'BOOTCONFIG.EFI').read_bytes())
    run('seed',store,seed,('PASS: standard boot variables persisted',))
    original=store.read_bytes()
    image=directory/'boot.img'
    e.esp.build(image,(e.OUT/'BOOTAXP64.EFI').read_bytes(),{
        'return.efi':(e.OUT/'HELLOAXP64.EFI').read_bytes(),
        'check.efi':(e.OUT/'BOOTCHECK.EFI').read_bytes(),
        'exit.efi':(e.OUT/'EXITTEST.EFI').read_bytes()})
    digest=hashlib.sha256(image.read_bytes()).digest()
    output=run('next-then-order',store,image,('BootNext consumed','Trying Boot0001','Hello from Alpha EFI!',
         'Trying Boot0002','BOOT OPTION TEST COMPLETE','PASS: malformed device-path node rejected'))
    assert output.index('Trying Boot0001')<output.index('Trying Boot0002')
    assert 'BootNext' not in records(store.read_bytes())
    run('restart-order',store,image,('Trying Boot0002','BOOT OPTION TEST COMPLETE'))
    store.write_bytes(original)
    run('moved-controller',store,image,('BOOT OPTION TEST COMPLETE',),slot=3)
    raw=bytearray(original);update(raw,'BootNext',None)
    option=records(raw)['Boot0002'][1]
    path_off=6+len('Alpha boot test\0')*2
    path_size=struct.unpack_from('<H',option,4)[0]
    del option[path_off:path_off+42]
    struct.pack_into('<H',option,4,path_size-42)
    update(raw,'Boot0002',option);store.write_bytes(raw)
    run('file-only',store,image,('BOOT OPTION TEST COMPLETE',))
    raw=bytearray(original);update(raw,'BootNext',None)
    option=records(raw)['Boot0002'][1]
    struct.pack_into('<QQ',option,path_off+8,999,123)
    update(raw,'Boot0002',option);store.write_bytes(raw)
    run('geometry-changed',store,image,('BOOT OPTION TEST COMPLETE',))
    raw=bytearray(original);update(raw,'BootNext',None)
    option=records(raw)['Boot0002'][1]
    path_size=struct.unpack_from('<H',option,4)[0]
    option=option[:path_off+42]+b'\x7f\xff\x04\x00'+option[path_off+path_size:]
    struct.pack_into('<H',option,4,46)
    update(raw,'Boot0002',option);store.write_bytes(raw)
    run('hd-default-file',store,image,('ALPHA EFI SELFTEST COMPLETE',))
    store.write_bytes(original)
    directory.chmod(0o500)
    try:
        e.run('boot-option-delete-failure',['-M','kotl-ev9,variables-file='+str(store),*e.nvme(image)],
              error='BootNext deletion failed')
    finally:
        directory.chmod(0o700)
    assert store.read_bytes()==original
    cases=[]
    raw=bytearray(original);update(raw,'BootNext',b'\x01');cases.append(('bad-next',raw,True))
    raw=bytearray(original);update(raw,'BootNext',b'\xff\xff');cases.append(('missing-next',raw,True))
    raw=bytearray(original);update(raw,'BootNext',None);update(raw,'BootOrder',b'\x02');cases.append(('bad-order',raw,False))
    raw=bytearray(original);update(raw,'BootNext',None);update(raw,'BootOrder',b'\xff\xff\x02\0');cases.append(('missing-order-entry',raw,True))
    for label,mutate in (
        ('inactive',lambda p:p.__setitem__(0,0)),
        ('unterminated-description',lambda p:p.__setitem__(slice(6,len(p)),bytes([65])*len(p[6:]))),
        ('path-too-long',lambda p:struct.pack_into('<H',p,4,1024)),
        ('zero-node',lambda p:p.__setitem__(slice(6+len('Alpha boot test\0')*2+2,6+len('Alpha boot test\0')*2+4),b'\0\0')),
        ('missing-gpt-guid',lambda p:p.__setitem__(6+len('Alpha boot test\0')*2+24,0x99))):
        raw=bytearray(original);update(raw,'BootNext',None)
        option=records(raw)['Boot0002'][1];mutate(option);update(raw,'Boot0002',option)
        cases.append((label,raw,False))
    for label,raw,valid in cases:
        store.write_bytes(raw)
        run(label,store,image,('BOOT OPTION TEST COMPLETE',) if valid else ('ALPHA EFI SELFTEST COMPLETE',))
    raw=bytearray(original)
    option=records(raw)['Boot0001'][1];option[0]=0;update(raw,'Boot0001',option)
    store.write_bytes(raw)
    run('inactive-explicit-next',store,image,('Trying Boot0001','BOOT OPTION TEST COMPLETE'))
    # A registered loader can live outside EFI/BOOT, with no fallback loader.
    # This also verifies that GRUB derives prefix from LoadedImage.FilePath.
    raw=bytearray(original);update(raw,'BootNext',None)
    option=records(raw)['Boot0002'][1]
    option=option.replace('BOOT\\CHECK.EFI'.encode('utf-16le'),'GRUB\\GRUBX.EFI'.encode('utf-16le'))
    update(raw,'Boot0002',option);store.write_bytes(raw)
    registered=directory/'registered-grub.img'
    e.esp.build(registered,(e.OUT/'BOOTAXP64.EFI').read_bytes(),{
        'grubx.efi':(e.ROOT/'build/grub-native/GRUBAXP64.EFI').read_bytes(),
        'grub.cfg':b'echo BOOTORDER_GRUB_PREFIX_OK\nhalt\n'})
    with registered.open('r+b') as stream:
        directory_lba=e.esp.ESP_START+e.esp.DATA_SECTOR+3-2
        stream.seek(directory_lba*512);data=bytearray(stream.read(512))
        offset=data.index(b'BOOT       ');data[offset:offset+11]=b'GRUB       '
        stream.seek(directory_lba*512);stream.write(data)
    run('registered-grub',store,registered,('Detected 0 bootable EFI partition(s)',
        'Trying Boot0002','BOOTORDER_GRUB_PREFIX_OK'))
    assert hashlib.sha256(image.read_bytes()).digest()==digest
    print('All 19 boot-option scenarios passed; source disk unchanged.',flush=True)
