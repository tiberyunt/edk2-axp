#!/bin/sh
# Build the upstream OSF PAL compatibility kernel, not a native EV9 kernel.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"
./scripts/fetch-os-sources.sh
CROSS=${CROSS:-"$ROOT/toolchain/bin/alpha-linux-gnu-"}
OUT="$ROOT/build/linux-clipper"
GMAKE="$ROOT/toolchain/host/bin/make"
JOBS=${JOBS:-6}
if [ ! -x "$GMAKE" ]; then
    mkdir -p build/host-make
    (cd build/host-make
     ../../third_party/make-4.4.1/configure --prefix="$ROOT/toolchain/host"
     make -j"$JOBS"
     make install)
fi
mkdir -p "$OUT"
export KBUILD_BUILD_USER=alpha KBUILD_BUILD_HOST=alpha-efi KBUILD_BUILD_VERSION=1
export KBUILD_BUILD_TIMESTAMP='2024-11-17 00:00:00 UTC'
HOSTFLAGS='-O2'
if [ "$(uname -s)" = Darwin ]; then
    HOSTFLAGS="$HOSTFLAGS -I$ROOT/linux/host-include -include $ROOT/linux/host-include/host.h"
fi
# Regenerate only when configuration inputs change; normal invocations retain
# incremental objects. Delete .alpha-configured to deliberately reset config.
if [ ! -f "$OUT/.alpha-configured" ] || [ ! -f "$OUT/.config" ] ||
   [ linux/clipper.config -nt "$OUT/.alpha-configured" ] || [ "$0" -nt "$OUT/.alpha-configured" ]; then
    "$GMAKE" -C third_party/linux-6.12 O="$OUT" ARCH=alpha CROSS_COMPILE="$CROSS" HOSTCFLAGS="$HOSTFLAGS" defconfig
    cat linux/clipper.config >> "$OUT/.config"
    "$GMAKE" -C third_party/linux-6.12 O="$OUT" ARCH=alpha CROSS_COMPILE="$CROSS" HOSTCFLAGS="$HOSTFLAGS" olddefconfig
    touch "$OUT/.alpha-configured"
fi
"$GMAKE" -C third_party/linux-6.12 O="$OUT" ARCH=alpha CROSS_COMPILE="$CROSS" HOSTCFLAGS="$HOSTFLAGS" -j"$JOBS" vmlinux
"${CROSS}strip" -o "$OUT/vmlinux.elf" "$OUT/vmlinux"
"${CROSS}gcc" -nostdlib -static -fno-pie -Wl,--build-id=none -Wl,-Ttext=0x120000000 linux/init.S -o "$OUT/smoke-init"
python3 scripts/make-initramfs.py "$OUT/smoke-init" "$OUT/initrd.cpio"
