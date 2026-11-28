# Kotl firmware PAL binding, development revision 1

The supplied Markdown specifications define the intended platform. GUIDs,
structure offsets and function numbers here remain provisional. The developer
firmware supports a trusted compiled-in image; it does not claim the complete
production PAL protocol or a complete SRM/Linux platform. The resident image
now implements the OSF/1 CPU interface described below.

## UEFI and selection

Firmware/EFI applications run at physical F privilege with FMODEL=0. The common
`KOTL_NATIVE` build macro identifies the platform, not a hardware-only OS model.
`include/efi-kotl-pal.h` defines the provisional protocol GUID and C structures.
GetInfo reports PPI 1.0, OSF/1 personality 1, resident ID 1 and supported
models 1/2. Policy 1 means the resident-only Permissive developer build.
External Stage returns EFI_UNSUPPORTED and never publishes an image ID.

Activate accepts resident ID, model, a fixed-size KOTL_OS_HANDOFF and output
Enter/context pointers. It validates the model, descriptor version/size,
canonical/aligned entry and stack, roots and format. Both half-roots must select the same format; a legacy root requires 43-bit
canonical entry/stack/GP addresses. Full-PAL requires explicit legacy roots. The resident copy is compared with its immutable ROM source;
code, scratch and metadata are prepared in fixed reserved memory. The supplied
descriptor is copied. All fallible work precedes the one-shot selection lock.
Repeated Activate returns EFI_ALREADY_STARTED, preserving the first transfer.
FMODEL remains zero. No dynamic transfer allocation is needed. At transfer, private EFI RAM and
IOMMU metadata remain F-only alongside PAL regions. The OS receives K access
to the emulated UART/IOMMU/PCI apertures; syscon, timer and KAIA remain F-only.
DMA cannot enter an explicit F-only region, even with an OS-controlled context.

KOTL_OS_HANDOFF contains u64 magic/version/size, virtual entry/stack/GP,
physical lower/upper roots including selectors, and six argument values.
The selected PAL consumes the retained copy at Info+0x800. This remains the
UEFI transport descriptor; it is not the stock SRM/Linux boot-parameter ABI.

Early Enter returns EFI_NOT_READY without changing state. Failed
ExitBootServices/map-key attempts preserve the preparation. After successful
exit, Enter checks context identity, the complete prepared Info/context CRC and the
resident code copy, masks interrupts,
quiesces hart timer/IPI files, programs F-only PMAs for EFI runtime/private
metadata and PAL code/data/Info, and commits FMODEL, then
enters the PAL reset vector with PPI registers. It allocates nothing and calls
no Boot Services. Invalid context after exit is fail-stop. A successful transfer
never returns. The CRC detects accidental modification, not hostile F code;
UEFI applications already execute with F privileges in this prototype.

The PAL region is linked at RAM+6 MiB, private data at +8 MiB (8 MiB total), Info at +0x6f0000.
The generated `kotl-pal.kpal` records canonical SHA-384 metadata for that resident
payload. It is a fixed-layout firmware artifact, not a generally relocatable
PAL image for arbitrary loaders. Runtime resident trust derives from the
compiled firmware; no external image verification or signature trust is claimed.

## PAL Info and discovery

Info uses the companion QEMU provisional PPI layout: version/header at +0,
features +8, hart count/list +0x10/+0x18, code +0x20/+0x28, data +0x30/+0x38,
KAIA/timer/UART +0x40/+0x48/+0x50, memory map +0x58, KSI +0x60,
DTB +0x70, copied OS handoff +0x80, IDs +0x100, identity +0x180,
memory map +0x200. Full-PAL lists only one thread per core; other harts remain
parked. Sixteen 64 KiB scratch areas permit physical hart IDs up to 15. The remaining
7 MiB holds shared, demand-allocated legacy KSEG page tables. OS allocations
begin at RAM+16 MiB; kernel-accessible bootstrap PCBs are at RAM+4 MiB.

Before normal EFI boot, firmware extends the existing reserved DTB in place
with `/firmware/kotl-pal`. `kotl,resident-image=1`, `kotl,personality`,
`kotl,ppi-version`, `kotl,policy`, `kotl,default-personality`, `kotl,pending-model` and `kotl,active-model`
distinguish resident/prepared/committed state. It allocates no OS memory and
never changes DTB size during final transfer.

## Retained KSI

At fixed boot-info address 0x01000000, field +128 contains the physical service
entry. Its raw F ABI is R16=function, R17=argument, R0=value, R1=signed error,
R26=return address. The assembly C adapter handles Alpha aggregate returns and
preserves GP. PAL receives the same entry through Info and uses only that entry
and its own private regions, rather than reaching into other firmware state.

Provisional services: 0 version, 1 probe, 2 off, 3 reset, 4 putc, 5 nonblocking
getc (error -6 when empty), 6 24 MHz time, 16 boot-ownership release, 17 wall
clock nanoseconds, 18 per-process RPCC offset (low 32 bits, current hart).
Service 18 uses provisional F-only syscon+0x6010 and needs the updated companion
QEMU. Unsupported returns error -2. MODEL_SELECT is internal to
the protocol in this revision; the old raw native-model selection call is gone.
No post-exit Boot Services entry is exposed through the PAL console bridge.

## Setup default

F10 -> Main -> PALcode cycles exactly two choices with Enter:
**UNIX (OSF/1)** and **VMS (not available)**. F10 saves; Esc discards; F9 restores
UNIX. The version-1 settings record uses the former reserved u32 at offset 40:
0 UNIX, 1 VMS. Zero-filled older settings retain UNIX; other values invalidate
the record. Saving updates the existing fixed-size DTB default property.

Activate image 0 resolves this setup default. VMS returns EFI_UNSUPPORTED before
ExitBootServices without committing a model or selecting UNIX. Explicit image 2
is also reserved/unavailable. Explicit resident image 1 requests UNIX regardless
of the setup default. GetInfo continues to describe the available UNIX image,
so a loader can discover and explicitly request it even with VMS saved.

## OSF/1 CPU personality

The adapted GPL PAL uses EV9 vectors/PRs, physical per-hart F stacks and XRET.
The normal dispatcher implements HALT, QEMU CSERVE time/console, SWPPAL,
WRIPIR, RDMCES/WRMCES, WRFEN, WRVPTPTR, SWPCTX, WRVAL/RDVAL, TBI, WR_ENT,
SWPIPL/RDPS, WRKGP, WRUSP/RDUSP, WHAMI, RETSYS, WTINT and RTI. Unprivileged
IMB, RDUNIQUE/WRUNIQUE, BPT, BUGCHK, GENTRAP and CALLSYS follow their OSF ABI.
WTINT permits an immediate spurious wakeup; it does not park the emulator CPU.
CSERVE 0x100/0x101 are Kotl serial output/nonblocking input extensions.

OSF SWPPAL's UNIX variant number is **2**, distinct from KPAL personality ID 1.
An unsupported variant returns 1 without changing context. SWPCTX uses the
64-byte OSF PCB: KSP, USP, 8 KiB PTBR PFN, u32 PCC/ASN, UNIQUE, FEN and two
reserved qwords. It returns the old physical PCBB, preserves FP flags, switches
roots/ASN/USP/UNIQUE/FEN, updates RPCC accounting and invalidates translation.
The initial public bootstrap PCB may be inspected by K through KSEG.

WR_ENT selectors 0..5 install interrupt, arithmetic, MM, instruction-fault,
unaligned and syscall entry points. Entry builds the 48-byte OSF kernel frame:
PS, PC, GP, A0, A1, A2. User entry switches USP to the saved KSP and installs
WRKGP. RTI restores that frame and selects KSP/USP from PS; RETSYS preserves
syscall result registers while returning to U. OSF instruction/arithmetic and
unaligned PCs point after the instruction; MM PCs retain the faulting PC.
Frames and PCBs are accessed through checked OS-owned RAM. Nested F faults use
an emergency stack and fail-stop instead of overwriting the interrupted stack.

MM delivery distinguishes TNV, ACV, FOR, FOE and FOW for legacy PTEs. Native
format failures use TNV/ACV. The arithmetic argument contains EV9's fault flags;
the write mask is zero because the EV9 faulting operation has no committed
register write. IRQ causes map to OSF IPI/clock/device/performance/machine-check
classes; IPL controls the EV9 class mask, with IPI/timer acknowledgements in PAL.
Device routing, periodic clock scheduling and an SRM device-vector contract are
not supplied by this CPU layer. Debug interrupts are not implemented.

EV9 translates KSEG rather than bypassing translation. Each hart has a private
upper root: the OS's upper-half VMALLOC entries are copied on TBI/context switch,
while KSEG entries use demand-created 8 KiB legacy tables. A refill is allowed
only for K, for OS-owned RAM, the public PCB window, or approved MMIO apertures.
The 7 MiB shared table pool is bounded and fails closed on exhaustion; mapping
the entire 128 GiB board memory through KSEG is not currently supported. Native
4/8/16 KiB roots keep their loader-provided mappings until an OSF PCB switch
selects the legacy 8 KiB format.

## Provisional Kotl board CSERVE extensions

Kotl Linux uses these K-only CALL_PAL 9 selectors while the board timer and
interrupt controller remain F-only. A0 selects the operation; A1/A2 carry
arguments, and V0 returns the result. These are Kotl extensions, not an SRM ABI.

| Selector | Operation |
| --- | --- |
| 0x100 / 0x101 | Serial character output / input |
| 0x102 | Firmware reset; does not return |
| 0x110 | Read the 24 MHz board counter |
| 0x111 | Set the current hart's timer comparator from A1 |
| 0x120 | Claim the current hart's KAIA interrupt |
| 0x121 | Set KAIA enable word A1 to A2 |
| 0x122 | Read KAIA enable word A1 |
| 0x130 | Pop an AT set-1 keyboard byte (bit 63 valid; zero when empty) |
| 0x131 | Keyboard ownership: A1=0 firmware priority, A1=1 prefer USB/fallback |
| 0x140 | Read IOMMU register offset A1 (aligned 0..0x90) |
| 0x141 | Write allowlisted IOMMU register A1 with value A2 |

The existing CSERVE 3 wall-time result is Unix-epoch nanoseconds. Kotl Linux's
persistent-clock hook reads it before timekeeping initialization, so OpenRC
starts with the firmware RTC date. PAL's private Info extension at qword 17
records the F-only syscon base for the keyboard dequeue bridge.

Enable-word indices must be below 16; invalid indices return -3. The Linux
clockevent driver reprograms one-shot deadlines after PAL acknowledges a timer
interrupt. CALL_PAL HALT requests firmware shutdown.

## Validation and remaining platform work

`make test-kotl-pal` runs actual UEFI -> ExitBootServices -> Enter -> PAL -> K.
The additional PALOSF.EFI kernel checks BPT/illegal/unaligned/MM/FEN/arithmetic
frames, a masked self-IPI, PCB/root/stack/USP/UNIQUE/PCC switching, demand KSEG,
unsupported SWPPAL, RTI into U, CALLSYS, RETSYS, and return to K. EDK II runs the
same payload through upstream DXE. The setup regression verifies persisted VMS,
rejection without UNIX fallback, explicit UNIX override, discard and UNIX save.

The companion Kotl Linux machine vector obtains RAM, devices and CPU data
from UEFI/DTB, retaining upstream Alpha PAL exception and context handling.
Linux 7.3.6 boots the supplied Gentoo SquashFS into Bash with glibc 2.42 under
EDK II. Firmware HWRPB/CRB/SRM callbacks are outside this boot path. Secondary
CPU startup and Linux IOMMU/DMA mappings remain pending. Stock Clipper kernels
still require their traditional platform ABI.
External PAL signature/SVN/TPM policy also remains outside this resident-only
prototype. OpenAI Codex assisted this port, its tests and documentation.

### Linux PCI DMA bridge

PAL's private Info qword 18 records the DTB IOMMU base. CSERVE 0x141 allows
translation enable/disable, context-base installation, global invalidation,
fault reporting/queue registers and invalidation-queue setup. It rejects unknown
or read-only offsets, misaligned/non-OS-owned table/queue memory, unsupported
queue sizes and invalid control values. A context base must cover an aligned
2 MiB table in OS-owned RAM; queue bases must cover 4 KiB. The prototype bridge
bounds queue counts at 128 entries. Hardware performs its normal descriptor,
requester, permission and retained-memory checks on every DMA operation.

Kotl Linux installs one native 8 KiB table hierarchy per PCI requester and
opens only DMA-API mappings in a 256 MiB IOVA window. Coherent and streaming/SG
buffers are supported, with synchronous invalidation on map/unmap. The fault
ring drives KAIA source 4. The initial standard NVMe/xHCI/AHCI/e1000 drivers
use wired INTx; Linux MSI/MSI-X domains are not implemented yet.

Approved KSEG MMIO refills include the platform's PCI64 aperture at
0x10000000000..0x1ffffffffff, allowing Linux-assigned 64-bit device BARs. PMAs
continue to enforce F-only access to protected control blocks. Keyboard
ownership at syscon+0x2020 moves the firmware handler behind USB when A1=1;
without a USB handler the board mailbox remains the fallback. Reset restores
firmware priority, preserving F10/F12 before Linux takes over.
