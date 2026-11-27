#!/usr/bin/env python3
"""Assemble a PI firmware volume with EDK II's native GenSec/GenFfs/GenFv tools."""
from pathlib import Path
import subprocess
ROOT=Path(__file__).resolve().parent.parent
WORK=ROOT/'build/edk2-source'
TOOLS=WORK/'BaseTools/Source/C/bin'
OUT=ROOT/'build/edk2-fv';OUT.mkdir(exist_ok=True)
def run(tool,*args):subprocess.run([str(TOOLS/tool),*map(str,args)],check=True)
files=[]
for name,guid in [('RuntimeDxe','b601f8c4-43b7-4784-95b1-f4226cb40cee'),('KotlPlatformDxe','6e1c9cd0-7703-4fa4-835b-e6f1d305dd59'),('Metronome','c8339973-a563-4561-b858-d8476f9defc4'),('WatchdogTimer','f099d67f-71ae-4c36-b2a3-dceb0eb2b7d8'),('MonotonicCounterRuntimeDxe','ad608272-d07f-4964-801e-7bd3b7888652')]:
    image=WORK/f'Build/KotlFirmware/DEBUG_ALPHAGCC/ALPHA64/{name}.efi'
    pe=OUT/(name+'.pe32');depex=OUT/(name+'.depex');ffs=OUT/(name+'.ffs')
    run('GenSec','-s','EFI_SECTION_PE32','-o',pe,image)
    # Use the module's generated dependency expression, not an unconditional stub.
    candidates=list((WORK/'Build/KotlFirmware/DEBUG_ALPHAGCC/ALPHA64').glob('**/OUTPUT/'+name+'.depex'))
    if not candidates:raise SystemExit('Missing module DEPEX: '+name)
    run('GenSec','-s','EFI_SECTION_DXE_DEPEX','-o',depex,candidates[0])
    run('GenFfs','-t','EFI_FV_FILETYPE_DRIVER','-g',guid,'-s','-i',depex,'-i',pe,'-o',ffs)
    files.append(ffs)
args=['-b','0x1000','-n','0x120','-F','FALSE','-o',OUT/'Kotl.fv']
for file in files:args+=['-f',file]
run('GenFv',*args)
