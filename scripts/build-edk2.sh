#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"
export EDK_BUILD_MODE=${1:-app}
./scripts/fetch-edk2.sh
python3 scripts/prepare-edk2.py
export WORKSPACE="$ROOT/build/edk2-source"
export EDK_TOOLS_PATH="$WORKSPACE/BaseTools"
export PYTHON_COMMAND=python3
export SOURCE_DATE_EPOCH=1731801600
export PYTHONPATH="$EDK_TOOLS_PATH/Source/Python"
export PATH="$EDK_TOOLS_PATH/BinWrappers/PosixLike:$ROOT/edk2/tools:$PATH"
python3 - "$ROOT" <<'PY'
import sys
from pathlib import Path
import os
mode=os.environ["EDK_BUILD_MODE"]
root=Path(sys.argv[1]);work=root/'build/edk2-source';conf=work/'Conf';conf.mkdir(exist_ok=True)
(conf/'target.txt').write_text('ACTIVE_PLATFORM = KotlPkg/Kotl.dsc\nTARGET = DEBUG\nTARGET_ARCH = ALPHA64\nTOOL_CHAIN_CONF = Conf/tools_def.txt\nTOOL_CHAIN_TAG = ALPHAGCC\nBUILD_RULE_CONF = Conf/build_rule.txt\n')
(conf/'build_rule.txt').write_bytes((work/'BaseTools/Conf/build_rule.template').read_bytes())
platform='KotlPkg/Firmware.dsc' if mode=='firmware' else 'KotlPkg/Kotl.dsc'
flags='-O2 -g -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -fno-pie -fno-asynchronous-unwind-tables -mno-fp-regs -mcpu=ev67 -mlarge-data -G0 -fshort-wchar -ffunction-sections -fdata-sections -DKOTL_NATIVE -include AutoGen.h'
tools={'CC':'gcc','DLINK':'gcc','SLINK':'ar','ASM':'gcc','PP':'gcc','OBJCOPY':'objcopy'}
text='*_ALPHAGCC_*_*_FAMILY = GCC\n*_ALPHAGCC_*_MAKE_PATH = make\n'
for name,tool in tools.items():text+=f'*_ALPHAGCC_ALPHA64_{name}_PATH = {root}/toolchain/bin/alpha-linux-gnu-{tool}\n'
link=root/'edk2/KotlPkg/Library/$(MODULE_TYPE).ld' if mode=='firmware' else root/'firmware/kotl/apps.ld'
entry='_ModuleEntryPoint' if mode=='firmware' else 'efi_entry'
settings={'CC_FLAGS':flags,'DLINK_FLAGS':f'-nostdlib -static -no-pie -Wl,--emit-relocs,--gc-sections,-T,{link},-u,{entry}',
          'SLINK_FLAGS':'','DLINK2_FLAGS':'','ASM_FLAGS':'-c -x assembler -mno-fp-regs -mcpu=ev67 -G0',
          'PP_FLAGS':'-E -x assembler-with-cpp','OBJCOPY_FLAGS':'--strip-debug',
          'OBJCOPY_STRIPFLAG':'--strip-debug','OBJCOPY_ADDDEBUGFLAG':'--strip-debug',
          'GENFW_PATH':f'{root}/edk2/tools/GenFwAlpha','GENFW_FLAGS':'','DEPS_FLAGS':'-MMD -MF $@.deps'}
for name,value in settings.items():text+=f'*_ALPHAGCC_ALPHA64_{name} = {value}\n'
(conf/'tools_def.txt').write_text(text)
PY
cd "$WORKSPACE"
PLATFORM=KotlPkg/Kotl.dsc
if [ "$EDK_BUILD_MODE" = firmware ]; then PLATFORM=KotlPkg/Firmware.dsc; fi
if [ "$EDK_BUILD_MODE" = firmware ]; then
 python3 "$ROOT/scripts/build-edk2-legacy.py"
 python3 "$EDK_TOOLS_PATH/Source/Python/build/build.py" -p "$PLATFORM" -m MdeModulePkg/Core/Dxe/DxeMain.inf -a ALPHA64 -b DEBUG -t ALPHAGCC -n 4
 python3 "$EDK_TOOLS_PATH/Source/Python/build/build.py" -p "$PLATFORM" -m KotlPkg/PlatformDxe/PlatformDxe.inf -a ALPHA64 -b DEBUG -t ALPHAGCC -n 4
 for module in MdeModulePkg/Core/RuntimeDxe/RuntimeDxe.inf MdeModulePkg/Universal/Metronome/Metronome.inf MdeModulePkg/Universal/WatchdogTimerDxe/WatchdogTimer.inf MdeModulePkg/Universal/MonotonicCounterRuntimeDxe/MonotonicCounterRuntimeDxe.inf; do
  python3 "$EDK_TOOLS_PATH/Source/Python/build/build.py" -p "$PLATFORM" -m "$module" -a ALPHA64 -b DEBUG -t ALPHAGCC -n 4
 done
 if [ ! -x "$EDK_TOOLS_PATH/Source/C/bin/GenFv" ]; then make -C "$EDK_TOOLS_PATH/Source/C" -j4; fi
 python3 "$ROOT/scripts/make-edk2-fv.py"
 python3 - "$WORKSPACE" <<'PYCODE'
from pathlib import Path
import sys
root=Path(sys.argv[1]);core=root/'Build/KotlFirmware/DEBUG_ALPHAGCC/ALPHA64/DxeCore.efi'
(root/'KotlPkg/Sec/DxeBlob.S').write_text('.section .rodata\n.balign 8\n.global KotlDxeStart,KotlDxeEnd\nKotlDxeStart:\n.incbin "'+str(core)+'"\nKotlDxeEnd:\n.balign 16\n.global KotlFvStart,KotlFvEnd\nKotlFvStart:\n.incbin \"'+str(root.parent/'edk2-fv/Kotl.fv')+'\"\nKotlFvEnd:\n.section .note.GNU-stack,"",@progbits\n')
PYCODE
 python3 "$EDK_TOOLS_PATH/Source/Python/build/build.py" -p "$PLATFORM" -m KotlPkg/Sec/Sec.inf -a ALPHA64 -b DEBUG -t ALPHAGCC -n 4
else
 python3 "$EDK_TOOLS_PATH/Source/Python/build/build.py" -p "$PLATFORM" -a ALPHA64 -b DEBUG -t ALPHAGCC -n 2
fi
mkdir -p "$ROOT/build/edk2"
if [ "$EDK_BUILD_MODE" = firmware ]; then
 "$ROOT/toolchain/bin/alpha-linux-gnu-objcopy" -O binary -j .image -j .got Build/KotlFirmware/DEBUG_ALPHAGCC/ALPHA64/KotlPkg/Sec/Sec/DEBUG/KotlSec.dll "$ROOT/build/edk2/sec.bin"
 cp Build/KotlFirmware/DEBUG_ALPHAGCC/ALPHA64/DxeCore.efi "$ROOT/build/edk2/DXECORE.EFI"
else
 cp Build/KotlAlpha/DEBUG_ALPHAGCC/ALPHA64/AlphaSmoke.efi "$ROOT/build/edk2/ALPHASMOKE.EFI"
 cp Build/KotlAlpha/DEBUG_ALPHAGCC/ALPHA64/RuntimeSmoke.efi "$ROOT/build/edk2/RUNTIMESMOKE.EFI"
fi
