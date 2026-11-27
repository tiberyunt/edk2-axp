#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"
mkdir -p downloads third_party
fetch() { [ -f "downloads/$1" ] || curl --fail --location --retry 2 "$2" -o "downloads/$1"; }
fetch grub-2.12.tar.xz https://ftp.gnu.org/gnu/grub/grub-2.12.tar.xz
fetch linux-6.12.tar.xz https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-6.12.tar.xz
fetch make-4.4.1.tar.gz https://ftp.gnu.org/gnu/make/make-4.4.1.tar.gz
fetch musl-1.2.5-elf.h 'https://git.musl-libc.org/cgit/musl/plain/include/elf.h?h=v1.2.5'
shasum -a 256 -c scripts/os-sources.sha256
for package in grub-2.12 linux-6.12; do
    [ -d "third_party/$package" ] || tar -xf "downloads/$package.tar.xz" -C third_party
done
[ -d third_party/make-4.4.1 ] || tar -xf downloads/make-4.4.1.tar.gz -C third_party
