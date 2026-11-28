#!/bin/sh
# Only the GRUB sources needed by the EDK II run targets.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"
mkdir -p downloads third_party
[ -f downloads/grub-2.12.tar.xz ] || curl --fail --location --retry 2 https://ftp.gnu.org/gnu/grub/grub-2.12.tar.xz -o downloads/grub-2.12.tar.xz
[ -f downloads/musl-1.2.5-elf.h ] || curl --fail --location --retry 2 'https://git.musl-libc.org/cgit/musl/plain/include/elf.h?h=v1.2.5' -o downloads/musl-1.2.5-elf.h
python3 - <<'PY'
from pathlib import Path
import hashlib
wanted={'downloads/grub-2.12.tar.xz','downloads/musl-1.2.5-elf.h'}
for line in Path('scripts/os-sources.sha256').read_text().splitlines():
    checksum,name=line.split()
    if name in wanted:
        assert hashlib.sha256(Path(name).read_bytes()).hexdigest()==checksum,name
        wanted.remove(name)
assert not wanted,wanted
PY
[ -d third_party/grub-2.12 ] || tar -xf downloads/grub-2.12.tar.xz -C third_party
