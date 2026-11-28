# Kotl EDK II

An experimental EDK II ALPHA64 port for the revised Kotl EV9 platform, pinned
to `edk2-stable202608`. It runs upstream DXE Core, allocator, protocol/event
services, PE/COFF loader and firmware-volume dispatcher, RuntimeDxe, Metronome,
WatchdogTimer and MonotonicCounterRuntimeDxe. Kotl SEC builds PI HOBs and enters
DXE physically at F privilege, with FMODEL=0 and translation off.

The platform supplies NVMe/GPT/FAT32 boot, BootOrder/BootNext, serial and Bochs
GOP, the centered Kotl logo and black F10/F12 menus. Alpha GRUB runs here.
A QEMU-derived resident Kotl PAL provides a tested UEFI-to-kernel handoff in
native 4/16 KiB and full-PAL legacy modes. The OSF/1 CPU interface now covers PCB switching, exception/interrupt frames
and user/syscall return. The companion [Kotl Linux](../kotl-linux/README.md)
boots Gentoo Bash using UEFI/DTB platform discovery and UNIX PAL, without
firmware HWRPB/SRM. Kernel output uses serial and GOP.

## Build and run

Use Apple Silicon macOS, Xcode command line tools, Python 3 and the host tools
required by the build scripts. Keep `kotl-qemu`, `kotl-firmware` and `kotl-edk2`
beside each other. Build the emulator/cross-toolchain in `kotl-qemu`, then:

```sh
ln -s ../kotl-qemu/toolchain toolchain  # fresh checkouts without a toolchain
make edk2-firmware
make run-edk2
make run-edk2-display KOTL_DISPLAY_WIDTH=1920 KOTL_DISPLAY_HEIGHT=1080
make run-edk2-display KOTL_DISPLAY_WIDTH=2560 KOTL_DISPLAY_HEIGHT=1440
make run-edk2-display KOTL_DISPLAY_WIDTH=3840 KOTL_DISPLAY_HEIGHT=2160
```

F10 opens setup; F12 chooses a boot entry. Serial stays available with GOP.
The default emulator is `../kotl-qemu/build/qemu-kotl/qemu-system-alpha`;
override with `KOTL_QEMU=/absolute/path/to/qemu-system-alpha`. Scripts expect
the cross-toolchain under `toolchain/`. EDK II run targets use four 21564 cores.
Unchanged firmware/GRUB/disk outputs are reused. The native GRUB run path does
not fetch Linux or build the separate Clipper GRUB port.

Flash: `build/edk2-flash/kotl-edk2-flash.bin`. Settings and variables persist
under `build/edk2/`; disks use snapshot mode. Exit serial QEMU with Ctrl-a x.

F10 -> Main -> PALcode selects UNIX (OSF/1) or VMS. VMS is saved for future use;
activation returns unsupported without silently falling back to UNIX.

## PAL transfer demo

```sh
make run-edk2-pal                         # native 4 KiB kernel transport test
make run-edk2-pal EDK2_PAL_MODEL=pal       # native 16 KiB
make run-edk2-pal EDK2_PAL_MODEL=full-pal  # legacy 8 KiB
make run-edk2-pal EDK2_PAL_MODEL=osf       # PCB, traps and U-mode syscalls
make test-edk2-pal
```

The EFI loader selects the resident image before ExitBootServices. The returned
physical Enter function commits the model only after successful exit, invokes
PAL reset, and lets PAL initialize the kernel. It prints
`KOTL PAL KERNEL HANDOFF PASS` and shuts down. This small kernel is a transport
test, not a Linux distribution. The current protocol supports the trusted
resident image; external Stage, Enforce policy and measured boot remain work.

A retained arena at the top 16 MiB of RAM keeps EDK II runtime code/data private.
The loader receives an adjusted memory map, and future OS allocations stay
outside that arena. Final PMAs protect it along with SEC, metadata and PAL.
The resident personality derives from pinned QEMU PALcode; its upstream source,
hashes and GPL notices are included under `firmware/kotl/pal/`.

## Validation and limits

```sh
make edk2-app
make test-edk2-firmware
make test-edk2-ui
make test-edk2-pal
```

Tests exercise real DXE applications, GRUB arithmetic/parser/menu execution,
BootOrder/BootNext, RTC/variables across ExitBootServices, F10/F12 and 1080p,
1440p and 4K. PAL tests cover copied descriptors, early Enter, stale map keys,
SMT exclusion, corrupt context and K-mode reads of protected PAL/EFI/runtime
code. See [port details](edk2/PORTING.md).

`python3 tests/runtime_map.py` checks retained-arena memory-map splitting.
Even when DXE coalesces allocations across the arena boundary, boot-only pages
inside the retained 16 MiB tail are reported as reserved. Descriptor extensions,
runtime attributes and the map key are preserved without allocating memory.

F masks ordinary hardware interrupts by specification. Firmware timer events
therefore run cooperatively at BaseLib enable/pause safe points; arbitrary
application loops are not preempted. Runtime services currently accept only
physical/identity virtual maps; non-identity SetVirtualAddressMap returns
EFI_UNSUPPORTED before changing state. A future PAL runtime broker must handle
OS virtual pointers. These limits replace the previous K-mode interrupt/alias
implementation explicitly.

The port is BSP-only with an integer-only experimental Alpha EFI ABI. There is
no separate PEI phase. Secure Boot, authenticated updates, network/USB boot,
ACPI/SMBIOS, full driver binding and complete OSF/1/Linux support are unfinished.
This is a functional prototype, not a certified or production UEFI port.

## Development with Codex

OpenAI Codex was used extensively for Kotl implementation, porting, debugging,
integration tests and documentation. Upstream QEMU, EDK II, GRUB and other
projects retain their original authorship and licenses.

## License

EDK II additions retain BSD-2-Clause-Patent or MIT notices. Upstream EDK II
licensing is in `LICENSE-EDK2.txt`; original shared firmware uses `LICENSE`.
The adapted QEMU PAL is GPL-2.0-or-later, with `COPYING` and original notices
included. Firmware images containing it include GPL code; preserve its notices and
meet its corresponding-source requirements when redistributing. GRUB retains
its GPL notices and `LICENSE-GRUB.txt`. Fonts retain their SIL OFL notices.
