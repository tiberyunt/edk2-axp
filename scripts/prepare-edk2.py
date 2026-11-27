#!/usr/bin/env python3
"""Prepare a pinned EDK II source tree with the experimental ALPHA64 binding."""
from pathlib import Path
import shutil
import tarfile
import subprocess
import hashlib
import json
ROOT=Path(__file__).resolve().parent.parent
SOURCE=ROOT/'third_party/edk2-edk2-stable202608'
OUT=ROOT/'build/edk2-source'
subprocess.run(['shasum','-a','256','-c','edk2/sources.sha256'],cwd=ROOT,check=True)
for name,expected in json.loads((ROOT/'edk2/upstream-files.json').read_text()).items():
    if hashlib.sha256((SOURCE/name).read_bytes()).hexdigest()!=expected:
        raise SystemExit('EDK II upstream file changed: '+name)
if not OUT.exists():shutil.copytree(SOURCE,OUT)
def extract_submodule(archive_file,submodule,required):
    if (submodule/required).exists():return
    with tarfile.open(ROOT/archive_file) as archive:
        prefix=archive.getmembers()[0].name.split('/')[0]+'/'
        for member in archive.getmembers():
            if not member.name.startswith(prefix):continue
            member.name=member.name[len(prefix):]
            if not member.name:continue
            destination=(submodule/member.name).resolve()
            if submodule.resolve() not in destination.parents:
                raise SystemExit('Unsafe submodule archive path: '+member.name)
            if member.isdir():destination.mkdir(parents=True,exist_ok=True)
            elif member.isfile():
                destination.parent.mkdir(parents=True,exist_ok=True)
                with archive.extractfile(member) as source,destination.open('wb') as target:
                    shutil.copyfileobj(source,target)
                destination.chmod(member.mode & 0o777)
            else:raise SystemExit('Unsupported submodule archive member: '+member.name)

extract_submodule('downloads/mipisyst-370b594.tar.gz',OUT/'MdePkg/Library/MipiSysTLib/mipisyst','library/include/mipi_syst.h.in')
extract_submodule('downloads/brotli-e230f47.tar.gz',OUT/'MdeModulePkg/Library/BrotliCustomDecompressLib/brotli','c/include/brotli/decode.h')
extract_submodule('downloads/brotli-e230f47.tar.gz',OUT/'BaseTools/Source/C/BrotliCompress/brotli','c/include/brotli/decode.h')
def write_changed(path,text):
    if not path.exists() or path.read_text()!=text:path.write_text(text)
p=Path('BaseTools/Source/Python/Common/DataType.py')
s=(SOURCE/p).read_text()
s=s.replace("TAB_ARCH_LOONGARCH64 = 'LOONGARCH64'", "TAB_ARCH_LOONGARCH64 = 'LOONGARCH64'\nTAB_ARCH_ALPHA64 = 'ALPHA64'")
s=s.replace('TAB_ARCH_LOONGARCH64, TAB_ARCH_COMMON}', 'TAB_ARCH_LOONGARCH64, TAB_ARCH_ALPHA64, TAB_ARCH_COMMON}')
assert 'TAB_ARCH_ALPHA64' in s
write_changed(OUT/p,s)
p=Path('MdePkg/MdePkg.dec');s=(SOURCE/p).read_text();s=s.replace('[Includes.LOONGARCH64]', '[Includes.ALPHA64]\n  Include/Alpha64\n\n[Includes.LOONGARCH64]');write_changed(OUT/p,s)
p=Path('MdePkg/Include/Uefi/UefiBaseType.h');s=(SOURCE/p).read_text()
s=s.replace('#define EFI_IMAGE_MACHINE_LOONGARCH32', '#define EFI_IMAGE_MACHINE_ALPHA64 0x0284\n#define EFI_IMAGE_MACHINE_LOONGARCH32',1)
s=s.replace('    #elif defined (MDE_CPU_EBC)', '    #elif defined (MDE_CPU_ALPHA64)\n#define EFI_IMAGE_MACHINE_TYPE_SUPPORTED(Machine) ((Machine) == EFI_IMAGE_MACHINE_ALPHA64)\n#define EFI_IMAGE_MACHINE_CROSS_TYPE_SUPPORTED(Machine) (FALSE)\n\n    #elif defined (MDE_CPU_EBC)')
write_changed(OUT/p,s)
p=Path('MdePkg/Include/Uefi/UefiSpec.h');s=(SOURCE/p).read_text()
s=s.replace('  #elif defined (MDE_CPU_EBC)', '  #elif defined (MDE_CPU_ALPHA64)\n#define EFI_REMOVABLE_MEDIA_FILE_NAME L"\\\\EFI\\\\BOOT\\\\BOOTAXP64.EFI"\n  #elif defined (MDE_CPU_EBC)')
write_changed(OUT/p,s)
p=Path('MdePkg/Include/Library/BaseLib.h');s=(SOURCE/p).read_text()
s=s.replace('#if   defined (MDE_CPU_IA32)', '#if defined (MDE_CPU_ALPHA64)\ntypedef struct { UINT64 S[7]; UINT64 Sp, Ra, Gp; } BASE_LIBRARY_JUMP_BUFFER;\n#define BASE_LIBRARY_JUMP_BUFFER_ALIGNMENT 8\n#endif\n\n#if defined (MDE_CPU_IA32)',1)
write_changed(OUT/p,s)
p=Path('MdePkg/Include/IndustryStandard/PeImage.h');s=(SOURCE/p).read_text()
s=s.replace('#define IMAGE_FILE_MACHINE_I386', '#define IMAGE_FILE_MACHINE_ALPHA64 0x0284\n#define IMAGE_FILE_MACHINE_I386',1)
write_changed(OUT/p,s)
p=Path('MdePkg/Library/BaseLib/BaseLib.inf');s=(SOURCE/p).read_text()
s+='\n[Sources.ALPHA64]\n  Math64.c\n  Alpha64/CpuOps.c\n  Alpha64/Alpha.S\n  Alpha64/Division.S\n  IntelTdxNull.c\n  AmdSevNull.c\n'
write_changed(OUT/p,s)
shutil.copytree(ROOT/'edk2/KotlPkg/Library/AlphaBaseLib',OUT/'MdePkg/Library/BaseLib/Alpha64',dirs_exist_ok=True)
p=Path('MdePkg/Library/BasePeCoffLib/PeCoffLoaderEx.c');s=(SOURCE/p).read_text()
s=s.replace('(Machine == IMAGE_FILE_MACHINE_ARM64)', '(Machine == IMAGE_FILE_MACHINE_ARM64) || (Machine == IMAGE_FILE_MACHINE_ALPHA64)',1)
write_changed(OUT/p,s)
p=Path('MdePkg/Library/BasePeCoffLib/BasePeCoffLib.inf');s=(SOURCE/p).read_text()
s=s.replace('Sources.AARCH64]', 'Sources.AARCH64, Sources.ALPHA64]',1)
write_changed(OUT/p,s)
p=Path('MdePkg/Include/Protocol/DebugSupport.h');s=(SOURCE/p).read_text()
s=s.replace('typedef union {', 'typedef struct { UINT64 R[32]; UINT64 Pc; UINT64 Status; } EFI_SYSTEM_CONTEXT_ALPHA64;\n\ntypedef union {',1)
s=s.replace('  EFI_SYSTEM_CONTEXT_EBC ', '  EFI_SYSTEM_CONTEXT_ALPHA64 *SystemContextAlpha64;\n  EFI_SYSTEM_CONTEXT_EBC ',1)
write_changed(OUT/p,s)
shutil.copytree(ROOT/'edk2/KotlPkg',OUT/'KotlPkg',dirs_exist_ok=True)
shutil.copytree(ROOT/'edk2/KotlPkg/Include/Alpha64',OUT/'MdePkg/Include/Alpha64',dirs_exist_ok=True)
print(OUT)
