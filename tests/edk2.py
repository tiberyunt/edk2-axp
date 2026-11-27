#!/usr/bin/env python3
"""Boot a genuine EDK II AutoGen-built ALPHA64 application on native EV9."""
import kotl_efi as e
image=e.disk('edk2-alpha-smoke',(e.ROOT/'build/edk2/ALPHASMOKE.EFI').read_bytes())
e.run('edk2-alpha-smoke',e.nvme(image),required=(
    'PASS: EDK II ALPHA64 application and protocol ABI','EFI application finished'))
print('EDK II ALPHA64 build and guest ABI test passed.',flush=True)
