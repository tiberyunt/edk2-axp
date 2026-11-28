#!/usr/bin/env python3
"""Compile existing MIT hardware drivers without the standalone EFI core."""
from pathlib import Path
import subprocess
ROOT=Path(__file__).resolve().parent.parent
OUT=ROOT/'build/edk2-legacy';OUT.mkdir(exist_ok=True)
cc=str(ROOT/'toolchain/bin/alpha-linux-gnu-gcc');ar=str(ROOT/'toolchain/bin/alpha-linux-gnu-ar')
flags=['-DKOTL_EDK2','-O2','-g','-std=gnu11','-ffreestanding','-fno-builtin','-fno-pie','-fno-pic','-fno-stack-protector','-fno-asynchronous-unwind-tables','-mno-fp-regs','-mcpu=ev67','-mlarge-data','-G0','-DKOTL_NATIVE',f'-I{ROOT}/include',f'-I{ROOT}/firmware',f'-I{ROOT}/firmware/kotl']
sources=['firmware/support.c','firmware/variables.c','firmware/block.c','firmware/fat.c','firmware/device-path.c','firmware/boot-options.c','firmware/kotl/platform.c','firmware/kotl/nvme.c','firmware/kotl/display.c','firmware/kotl/boot.c','firmware/kotl/menu.c','firmware/kotl/settings.c','firmware/kotl/font.S','edk2/KotlPkg/Library/LegacyPlatformLib/Adapter.c','edk2/KotlPkg/Library/LegacyPlatformLib/Ksi.S','firmware/kotl/pal-protocol.c','firmware/kotl/pal-fdt.c','firmware/kotl/handoff.S']
palout=OUT/'pal';palout.mkdir(exist_ok=True)
subprocess.run(['make','-C',str(ROOT/'firmware/kotl'),f'OUT={palout}',str(palout/'resident-pal-meta.h'),str(palout/'resident-pal.o')],check=True)
flags.append(f'-I{palout}')
objects=[palout/'resident-pal.o']
for source in sources:
    obj=OUT/(source.replace('/','_')+'.o')
    subprocess.run([cc,*flags,'-c',str(ROOT/source),'-o',str(obj)],cwd=ROOT,check=True);objects.append(obj)
lib=ROOT/'build/edk2-source/KotlPkg/Library/LegacyPlatformLib/LegacyPlatform.lib'
lib.unlink(missing_ok=True)
subprocess.run([ar,'cr',str(lib),*map(str,objects)],check=True)
