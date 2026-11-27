#!/usr/bin/env python3
"""Create the ESP for native GRUB or the Clipper Linux compatibility demo."""
import argparse
import importlib.util
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location('esp', ROOT/'scripts/make-esp.py')
esp = importlib.util.module_from_spec(spec)
spec.loader.exec_module(esp)

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', choices=('native', 'clipper'), default='native')
    args = parser.parse_args()
    directory = ROOT/f'build/grub-{args.mode}'
    files = {'grub.cfg': (ROOT/f'grub/config/{"native" if args.mode == "native" else "linux"}.cfg').read_bytes()}
    if args.mode == 'clipper':
        files['vmlinux.elf'] = (ROOT/'build/linux-clipper/vmlinux.elf').read_bytes()
        files['initrd.cpi'] = (ROOT/'build/linux-clipper/initrd.cpio').read_bytes()
    output = directory/('linux.img' if args.mode == 'clipper' else 'esp.img')
    esp.build(output, (directory/'GRUBAXP64.EFI').read_bytes(), files)
    print(output)
