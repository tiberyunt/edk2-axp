#!/usr/bin/env python3
"""Real GNU GRUB menus, filesystem reads and Linux/Alpha PAL handoff in QEMU."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import kotl_efi as e

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--linux',action='store_true')
args=parser.parse_args()


def run(name,mode,config,files=None,required=(),ram='128M'):
    directory=e.ROOT/f'build/grub-{mode}'
    disk=directory/f'test-{name}.img'
    e.esp.build(disk,(directory/'GRUBAXP64.EFI').read_bytes(),{'grub.cfg':config.encode(),**(files or {})})
    digest=hashlib.sha256(disk.read_bytes()).digest()
    cmd=[str(e.QEMU),'-m',ram,'-nographic','-nic','none']
    if mode=='native':cmd+=['-M','kotl-ev9','-bios',str(e.OUT/'kotl-efi-flash.bin'),*e.nvme(disk)]
    else:cmd+=['-M','clipper','-cpu','ev67','-kernel',str(e.ROOT/'build/alpha-efi.elf'),'-append','disk','-drive',f'if=ide,index=0,format=raw,file={disk},snapshot=on']
    proc=subprocess.run(cmd,stdin=subprocess.DEVNULL,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=60)
    text=proc.stdout.decode(errors='replace');(directory/f'test-{name}.log').write_bytes(proc.stdout)
    assert proc.returncode==0,(name,text[-4000:])
    assert 'FAIL:' not in text and 'BOOT FAILED' not in text and 'Kernel panic' not in text,(name,text[-4000:])
    for message in ('GNU GRUB 2.12 - experimental Alpha EFI port',*required):assert message in text,(name,message,text[-4000:])
    assert hashlib.sha256(disk.read_bytes()).digest()==digest
    print(f'{name}: PASS',flush=True)
    return text


for mode in ('native','clipper'):
    run(mode+'-menu',mode,'''alpha_selftest
set timeout=0
menuentry 'Alpha GRUB filesystem test' {
    cat /EFI/BOOT/PROOF.TXT
    if test 1 = 1; then
        echo GRUB_SCRIPT_OK
    fi
    halt
}
''',{'proof.txt':b'fragmented-file\n'*80+b'GRUB_FAT_READ_OK\n'},
        ('PASS: Alpha GRUB runtime (388 arithmetic checks, setjmp, clock)','GRUB_FAT_READ_OK','GRUB_SCRIPT_OK'))
run('native-linux-guard','native', '''if linux /EFI/BOOT/VMLINUX.ELF; then
    echo FAIL: incompatible kernel accepted
else
    echo NATIVE_KERNEL_PORT_REQUIRED
fi
halt
''',required=('NATIVE_KERNEL_PORT_REQUIRED',))
if args.linux:
    kernel=(e.ROOT/'build/linux-clipper/vmlinux.elf').read_bytes()
    initrd=(e.ROOT/'build/linux-clipper/initrd.cpio').read_bytes()
    run('linux-userspace','clipper', '''set timeout=0
menuentry 'Linux Alpha PAL compatibility' {
    linux /EFI/BOOT/VMLINUX.ELF console=tty0 console=ttyS0,115200 rdinit=/init
    initrd /EFI/BOOT/INITRD.CPI
}
''',{'vmlinux.elf':kernel,'initrd.cpi':initrd},
        ('Starting Linux/Alpha via OSF PAL compatibility handoff','Linux version 6.12',
         'PASS: Linux/Alpha userspace reached through EFI and GNU GRUB','reboot: Power down'),ram='256M')
    run('linux-bad-image','clipper', '''if linux /EFI/BOOT/BAD.ELF; then
    echo FAIL: invalid ELF accepted
else
    echo BAD_KERNEL_REJECTED
fi
halt
''',{'bad.elf':b'not an Alpha ELF kernel'},('BAD_KERNEL_REJECTED',))
print('All GRUB and requested OS handoff scenarios passed.',flush=True)
