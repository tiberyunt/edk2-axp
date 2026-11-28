# EDK II ALPHA64 migration to physical F mode

The image uses real upstream DXE Core and RuntimeDxe, not the standalone EFI
allocator/event/image implementation. SEC validates a 152-byte platform-info
ABI, constructs PI HOBs and loads DXE Core at RAM+16 MiB. Stage one copies SEC
to RAM+2 MiB and calls it at F. FMODEL stays zero until a loader completes a
prepared PAL transfer. F translation is always off. CPU HOB physical width is
44 bits, matching current EV9 parts.

## Platform interface

The shared hardware snapshot now uses revised F privileged registers, direct
retained KSI and v2 IOMMU contexts (32 bytes/RID). Native 16 KiB IOMMU tables
have three levels; only six private NVMe DMA pages are mapped. NVMe remains
polled/read-only, and ExitBootServices removes bus mastering and translations.
GOP, GPT/FAT32, device paths, boot variables and F10/F12 use the shared hardware
library bridged to actual DXE services. A source-buffer boot image is loaded,
relocated and started by the upstream PE/COFF loader and DXE Core.

The platform information extends the old 128-byte prefix with KSI entry,
hart count and threads/core. Its fixed stage-one copy starts at 0x01000000;
KSI field +128 points to the physical F service. Assembly adapters preserve GP
and translate the Alpha C aggregate-return ABI to R0=value/R1=error.

## Events and timer dispatch

F masks ordinary interrupts, so the old K IRQ vector/ERET path was removed.
BaseLib maintains logical interrupt/TPL state in a reserved SRAM control block
at 0x01007000. EnableInterrupts and CpuPause poll a driver callback, with a shared
reentrancy guard. The callback checks the 24 MHz timer and supplies elapsed
100 ns units to the upstream timer notification handler at TPL_HIGH_LEVEL.
Core WaitForEvent/TPL loops and delay routines provide polling safe points.
This is cooperative delivery, not hardware IRQ preemption. No K-mode excursion
is used to emulate F-mode UEFI.

Stage one clears the control block on every reset. ExitBootServices stops polling
and clears the callback before runtime-only execution. CPU hardware interrupt
handler registration returns unsupported. Synchronous F failures retain the
stage-one vector; IMB is completed safely there, while cache-library instruction
synchronization uses EV9 ICSYNC directly. Faults are not redirected through an
obsolete kernel trap vector.

## Runtime services and retained arena

RTC, reset and bounded variables remain runtime services. RuntimeDxe still
performs its actual virtual-address-change processing, but a platform guard
accepts only identity mappings. A non-identity map returns EFI_UNSUPPORTED
without relocation or callbacks. Identity conversion preserves physical F
pointers and the caller stack. The runtime smoke test checks both rejection
and a successful identity transition; it no longer enables page tables at F.
A future PAL broker is required for OS virtual-address runtime calls.

Before BDS loads applications, the platform reserves the free pages in the top
16 MiB of RAM. Four KiB BootServicesData backing allocations avoid accidental
rounding across adjacent 16 KiB runtime allocations. The exported GetMemoryMap
reports non-runtime pages in this tail arena as reserved; real runtime entries
retain their attributes. Loader/page allocations cannot consume that reserved
backing. Actual runtime images are validated to fit in the arena, including
modules dispatched after PlatformDxe. A later runtime allocation outside it
makes PAL Activate fail before selection is locked.

The retained PAL entry additionally programs an F-only PMA for the arena.
SEC/private metadata/PAL code, scratch and Info remain protected separately.
The companion QEMU IOMMU excludes every explicit F-only region except its broad
bootstrap RAM descriptor, so an OS-owned DMA context cannot expose firmware.
The PAL memory map also reports this upper retained arena.

## PAL protocol

The shared experimental EFI_KOTL_PAL_PROTOCOL offers GetInfo, Stage and Activate.
Only the trusted resident QEMU-derived Kotl image is supported; Stage explicitly
returns unsupported. Activate prepares fixed code/data/Info, copies the supplied
kernel descriptor, validates runtime placement, then locks a pending model.
It leaves FMODEL=0 and returns a stable physical Enter/context pair.

Early Enter and stale memory-map keys cannot activate PAL. After successful
ExitBootServices, Enter validates the complete Info/context CRC and resident
code copy, masks devices, installs PMAs, commits FMODEL=1/2 and enters PAL reset
with the PPI register state. PAL configures the kernel regime and enters K with
XRET. Invalid post-exit context is fail-stop. No allocation or Boot Services call
occurs in final transfer. The frozen DTB layout records resident/pending/active
state without resizing during transfer.

The resident UNIX image now implements OSF/1 PCB switching, exception/interrupt
frames, user/syscall return and demand KSEG mappings. Kotl Linux now discovers
the platform through a UEFI memory-map/DTB boot block and boots Gentoo Bash;
firmware HWRPB/SRM is outside that path. Secondary scheduling remains work. F10 Main saves a
UNIX/VMS default; VMS activation is explicitly unsupported. QEMU PALcode sources and hashes are retained for provenance;
the adapted GPL sources compile into this image. External signatures/Db/Dbx,
SVN persistence and TPM measurement are not implemented.

## Build and test

```sh
make edk2-firmware
make edk2-app
make test-edk2-firmware
make test-edk2-ui
make test-edk2-pal
make run-edk2-pal EDK2_PAL_MODEL=pal-4k
```

The firmware suite tests DXE, GRUB, RTC/variables, stale EBS keys, identity runtime
and boot variables. The eight PAL cases cover native 4 KiB/16 KiB and legacy
full-PAL, SMT exclusion, retained-copy behavior, corrupt context, and protected
reads of SEC/PAL/runtime image code. GUI tests capture actual black F10/F12 menus,
the centered logo, and 1080p/1440p/4K framebuffers through QMP.

Build inputs are hashed; unchanged run targets reuse SEC, flash, apps and disks.
The EDK II source and dependencies are pinned and checksummed. Alpha GenFw adapts
ELF relocations; native GenSec/GenFfs/GenFv build PI volumes using generated DEPEX.
The original upstream extraction is unchanged. `scripts/prepare-edk2.py` owns
upstream integration, and `edk2/patches/` records the existing foundation patch.

## Other limits

BSP-only integer ABI, direct SEC-to-DXE HOB construction, experimental PE machine
and EFI filename. No separate PEI, full network/USB stack, capsules, Secure Boot,
ACPI/SMBIOS or complete PCI/NVMe driver binding. EFI uses 4 KiB allocation units;
runtime allocations remain 16 KiB in this experimental binding, with image
section alignment/memory-attributes work still pending. F code/data is not
protected per ELF/PE section at EFI page granularity. No certification claim.

OpenAI Codex assisted implementation, debugging, tests and documentation.
