# EDK II ALPHA64 firmware

The native EV9 flash image runs upstream EDK II DXE Core, its protocol/event/page
and pool services, PE/COFF loader, firmware-volume dispatcher, RuntimeDxe,
Metronome, WatchdogTimer and MonotonicCounterRuntimeDxe. A Kotl SEC entry builds PI
HOBs and loads DXE Core; the platform driver supplies CPU, timer, RTC, variables,
reset, serial console and BDS. Existing MIT hardware libraries supply NVMe, FAT32,
GPT device paths, GOP and F10/F12 setup. The standalone firmware allocator, event
engine and image loader are not linked into this image.

From the repository root:

```sh
make edk2-firmware          # build SEC, DXE modules, PI volume and flash
make run-edk2              # serial console, native GRUB ESP
make run-edk2-display      # Bochs GOP display, F10 setup / F12 boot menu
make test-edk2-firmware     # real DXE, GRUB, boot variables and runtime handoff
make test-edk2-ui           # graphical F10/F12 integration checks
```

The Bochs display shows the centered Kotl logo on black during the startup
countdown. Press F10 for firmware setup or F12 for the boot menu. The graphical
run target defaults to 1024×768 and accepts a preferred startup resolution.

```sh
make run-edk2-display KOTL_DISPLAY_WIDTH=1920 KOTL_DISPLAY_HEIGHT=1080
make run-edk2-display KOTL_DISPLAY_WIDTH=2560 KOTL_DISPLAY_HEIGHT=1440
make run-edk2-display KOTL_DISPLAY_WIDTH=3840 KOTL_DISPLAY_HEIGHT=2160
```

The run target gives Bochs 32 MiB of video memory for 4K. With 16 MiB, GOP
advertises modes through 1440p. The framebuffer stays in the mode selected
by the firmware until an EFI application or OS changes it.

Flash output: `build/edk2-flash/kotl-edk2-flash.bin`. The run targets keep settings
and EFI variables in `build/edk2/settings.bin` and `build/edk2/variables.bin`.
BootOrder, BootNext, BootCurrent and GPT HD/FilePath boot options use the same
bounded variable backend and boot manager described in `docs/boot-and-handoff.md`.
Images are loaded and started by the actual DXE Core. The hardware library's boot
loader supplies a source buffer; general Core LoadImage uses installed filesystem
and device-path protocols.

`make edk2-app` separately runs EDK II AutoGen for the ABI smoke app and the
handoff test application. `make test-edk2` runs the ABI app on standalone firmware.

Sources are pinned to edk2-stable202608, MipiSysT and Brotli revisions with SHA-256
checks in `sources.sha256`. `prepare-edk2.py` verifies changed upstream files and
constructs a separate `build/edk2-source` tree. `patches/0001-alpha64-foundation.patch`
records the upstream delta; the preparation script applies it programmatically.
The original extracted source tree remains unchanged. Native GenSec/GenFfs/GenFv
build the PI volume with the modules' real generated dependency expressions.
A local GenFw adapter converts Alpha ELF relocations because upstream GenFw does
not yet provide an Alpha backend.

This is an experimental platform port, with substantial remaining work:

- SEC constructs HOBs directly; a separate PEI phase is not implemented.
- Integer-only GNU Alpha ABI, BSP boot, proposed PE machine 0x0284 and BOOTAXP64.EFI.
  Floating-point ABI and public architecture registration remain unresolved.
- EFI allocations use 4 KiB units, runtime allocations 16 KiB, and the current
  native hardware mapping uses coarse 32 MiB leaves. Fine-grained protection,
  W^X and a complete memory-attributes implementation remain to be added.
- Variables have 32 slots and 1024-byte values. Storage remains polled, read-only
  FAT32 with one mounted ESP at a time; PCI/NVMe driver binding is not complete.
- Secure Boot/authenticated variables, capsule updates, networking, USB, ACPI,
  SMBIOS, RTC alarms, and the legacy interactive monitor are not implemented.
  Unsupported runtime capsule and alarm operations return EFI_UNSUPPORTED.
- Native EV9 Linux still needs its architecture port. GRUB runs here; the existing
  Linux demonstration uses the separate Clipper/PAL compatibility firmware.

The handoff test checks hardware-timer WaitForEvent, RTC validation/read/write,
persistent variables, stale map-key rejection, ExitBootServices, runtime calls
before and after SetVirtualAddressMap, and shutdown from a virtual caller stack.
It removes the physical syscon mapping during virtual RTC/variable calls to check
that the virtual-address-change callback really converted firmware MMIO pointers.
The graphics tests exercise keyboard navigation and capture the real GOP display.

The new port files retain their BSD-2-Clause-Patent or MIT notices. Upstream EDK II
and reused hardware libraries retain their original licenses.
