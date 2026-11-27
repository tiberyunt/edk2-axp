#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"
mkdir -p downloads third_party
fetch() { [ -f "downloads/$1" ] || curl --fail --location --retry 2 "$2" -o "downloads/$1"; }
fetch edk2-stable202608.tar.gz https://codeload.github.com/tianocore/edk2/tar.gz/refs/tags/edk2-stable202608
fetch mipisyst-370b594.tar.gz https://codeload.github.com/MIPI-Alliance/public-mipi-sys-t/tar.gz/370b5944c046bab043dd8b133727b2135af7747a
fetch brotli-e230f47.tar.gz https://codeload.github.com/google/brotli/tar.gz/e230f474b87134e8c6c85b630084c612057f253e
shasum -a 256 -c edk2/sources.sha256
[ -d third_party/edk2-edk2-stable202608 ] || tar -xzf downloads/edk2-stable202608.tar.gz -C third_party
