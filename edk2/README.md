# Kotl EDK II

An experimental EDK II ALPHA64 port for the Kotl EV9 QEMU platform, pinned to
`edk2-stable202608`. This image runs actual upstream DXE Core, its allocator,
protocol/event services and PE/COFF loader, plus upstream runtime, timer and
watchdog drivers. A Kotl SEC entry constructs HOBs and loads DXE Core.

The platform supplies NVMe/GPT/FAT32 boot, serial and Bochs GOP consoles,
persistent boot variables, a Kotl boot logo, and dark firmware menus. **F10**
opens settings; **F12** selects a boot entry. Native Alpha GRUB runs here.
Native EV9 Linux boot is still unfinished.

## Build and run

Use Apple Silicon macOS, Xcode command line tools, Python 3 and the host tools
required by the EDK II build. Keep `kotl-qemu`, `kotl-firmware` and `kotl-edk2`
checkouts side by side. Build QEMU and the cross-toolchain in `kotl-qemu`, then:

```sh
ln -s ../kotl-qemu/toolchain toolchain
make edk2-firmware
make run-edk2
make run-edk2-display
```

The build downloads pinned EDK II dependencies and verifies their SHA-256
checksums. The run targets also fetch/build the included Alpha GRUB port.
The default emulator is `../kotl-qemu/build/qemu-kotl/qemu-system-alpha`;
override it with `KOTL_QEMU=/absolute/path/to/qemu-system-alpha`.
Current EDK II scripts expect the cross-toolchain under `toolchain/`.

```sh
make run-edk2-display KOTL_DISPLAY_WIDTH=1920 KOTL_DISPLAY_HEIGHT=1080
make run-edk2-display KOTL_DISPLAY_WIDTH=2560 KOTL_DISPLAY_HEIGHT=1440
make run-edk2-display KOTL_DISPLAY_WIDTH=3840 KOTL_DISPLAY_HEIGHT=2160
make edk2-app
make test-edk2-firmware
make test-edk2-ui
```

The flash image is `build/edk2-flash/kotl-edk2-flash.bin`. Run targets preserve
settings and variables under `build/edk2/` and use snapshot boot disks.
Tests exercise DXE applications, GRUB, BootOrder/BootNext and runtime calls
across ExitBootServices and SetVirtualAddressMap. The restored workspace passed
all five firmware scenarios before this repository split. Exit serial QEMU
with Ctrl-a x.

## Port structure

`edk2/KotlPkg/` contains the platform and Alpha libraries. `edk2/patches/` records
upstream changes, while preparation scripts build a separate generated tree.
A local GenFw adapter converts Alpha ELF images; native EDK II tools assemble
PI firmware volumes. Full upstream source trees are fetched rather than committed.
See [port internals and limits](PORTING.md).

The included `firmware/`, `include/`, artwork and test apps are a snapshot of the
shared hardware support from Kotl Firmware. Keeping that snapshot here makes
this repository buildable without an unpublished submodule. It also includes
the standalone EFI test harness and Alpha GRUB integration sources. Hardware
support updates should be coordinated with the firmware repository.

## Current limits

The port is BSP-only with an integer-only proposed Alpha EFI ABI. SEC creates
HOBs directly; there is no separate PEI phase. Secure Boot, networking, general
USB support, capsules, ACPI/SMBIOS and complete driver binding remain unfinished.
Native EV9 uses the earlier direct-CSR machine ABI in this snapshot, not the
later PAL-centric specification. Clipper Linux compatibility does not establish
native EV9 Linux support. This is not a certified or production UEFI port.

## Development with Codex

OpenAI Codex was used extensively for the Kotl-specific implementation and
porting work, debugging, integration tests and documentation. Upstream QEMU,
EDK II and other dependencies retain their original authorship and licenses.

## License

EDK II additions retain their BSD-2-Clause-Patent or MIT notices. Upstream EDK II
licensing is included as `LICENSE-EDK2.txt`; the shared firmware's MIT license
is in `LICENSE`. GRUB code retains GPL notices and `LICENSE-GRUB.txt` supplies
the upstream license. Font licensing is in `firmware/kotl/font/OFL.txt`.
