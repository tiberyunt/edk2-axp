#!/usr/bin/env python3
"""Alpha-only GenFw adapter using the validated ELF-to-PE converter.

The upstream GenFw ELF backend lacks Alpha relocations. This adapter converts
Alpha SEC, DXE and application modules; native EDK tools build the PI volume.
SPDX-License-Identifier: BSD-2-Clause-Patent
"""
import argparse
import importlib.util
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('-e',required=True,choices=['UEFI_APPLICATION','DXE_CORE','DXE_DRIVER','DXE_RUNTIME_DRIVER','SEC'])
p.add_argument('-o',required=True,type=Path)
p.add_argument('input',type=Path)
a=p.parse_args()
spec=importlib.util.spec_from_file_location('converter',ROOT/'scripts/elf-to-pe.py')
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
import struct
image=bytearray(module.convert(a.input.read_bytes(),0x1001ff000 if a.e=="SEC" else 0x101000000,True))
if a.e!='UEFI_APPLICATION':
    pe=struct.unpack_from('<I',image,60)[0]
    struct.pack_into('<H',image,pe+24+68,12 if a.e=='DXE_RUNTIME_DRIVER' else 11)
a.o.write_bytes(image)
