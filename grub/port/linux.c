/* Linux/Alpha OSF PAL compatibility loader. SPDX-License-Identifier: GPL-3.0-or-later */
#include "efi.h"
#include <grub/cache.h>
#include <grub/command.h>
#include <grub/efi/efi.h>
#include <grub/elf.h>
#include <grub/file.h>
#include <grub/loader.h>
#include <grub/misc.h>
#include <grub/mm.h>
extern EFI_SYSTEM_TABLE *alpha_efi_system;
#ifdef KOTL_NATIVE
/* The EV9 handoff application is self-contained and uses the EFI FDT table.
 * Load it from a buffer so it needs no filesystem protocol of its own. */
static void *handoff_image;
static grub_size_t handoff_size;

static grub_err_t unload_ev9_handoff(void)
{
    grub_free(handoff_image);
    handoff_image = 0;
    handoff_size = 0;
    return GRUB_ERR_NONE;
}

static grub_err_t boot_ev9_handoff(void)
{
    EFI_BOOT_SERVICES *boot = alpha_efi_system->BootServices;
    EFI_HANDLE child = 0;
    EFI_STATUS status = boot->LoadImage(0, grub_efi_image_handle, 0,
                                        handoff_image, handoff_size, &child);
    if (status) {
        if (child)
            boot->UnloadImage(child);
        return grub_error(GRUB_ERR_BAD_OS, "EFI LoadImage failed (%llx)",
                          (unsigned long long)status);
    }

    grub_printf("Starting native EV9 EFI handoff\n");
    status = boot->StartImage(child, 0, 0);
    boot->UnloadImage(child);
    if (status)
        return grub_error(GRUB_ERR_BAD_OS, "EFI handoff returned error %llx",
                          (unsigned long long)status);
    return GRUB_ERR_NONE;
}

static grub_err_t ev9_handoff_command(grub_command_t cmd, int argc, char **argv)
{
    (void)cmd;
    if (argc != 1)
        return grub_error(GRUB_ERR_BAD_ARGUMENT, "ev9handoff requires an EFI application");

    grub_file_t file = grub_file_open(argv[0], GRUB_FILE_TYPE_EFI_CHAINLOADED_IMAGE);
    if (!file)
        return grub_errno;
    if (!file->size || file->size > 16 * 1024 * 1024) {
        grub_file_close(file);
        return grub_error(GRUB_ERR_BAD_OS, "invalid EV9 handoff image size");
    }

    grub_size_t size = file->size;
    void *buffer = grub_malloc(size);
    if (!buffer) {
        grub_file_close(file);
        return grub_errno;
    }
    grub_ssize_t result = grub_file_read(file, buffer, size);
    grub_file_close(file);
    if (result < 0 || (grub_size_t)result != size) {
        grub_free(buffer);
        return grub_error(GRUB_ERR_READ_ERROR, "cannot read EV9 handoff image");
    }

    grub_loader_unset();
    handoff_image = buffer;
    handoff_size = size;
    grub_loader_set(boot_ev9_handoff, unload_ev9_handoff, 0);
    return GRUB_ERR_NONE;
}

static grub_err_t linux_command(grub_command_t cmd, int argc, char **argv)
{
    (void)cmd;
    (void)argc;
    (void)argv;
    return grub_error(
        GRUB_ERR_NOT_IMPLEMENTED_YET,
        "Linux/Alpha requires OSF PAL and 8 KiB pages; native EV9 needs a kernel port");
}
#else
#define MAX_SEGMENTS 16
struct allocation {
    EFI_PHYSICAL_ADDRESS pa;
    UINTN pages;
};
struct segment {
    grub_uint64_t source, destination, filesz, memsz;
};
struct control {
    struct segment segments[MAX_SEGMENTS + 1];
    unsigned char params[8192];
    unsigned char code[1024];
};
static struct allocation kernel, initrd, control;
static struct control *handoff;
static grub_uint64_t entry, parameter_address, kernel_end;
extern const unsigned char alpha_linux_trampoline[], alpha_linux_trampoline_end[];
#define BS (alpha_efi_system->BootServices)
static EFI_MEMORY_DESCRIPTOR *memory_map(UINTN *size, UINTN *key, UINTN *stride)
{
    uint32_t version;
    *size = 0;
    EFI_STATUS status = BS->GetMemoryMap(size, 0, key, stride, &version);
    if (status != EFI_BUFFER_TOO_SMALL) {
        grub_error(GRUB_ERR_BAD_OS, "cannot query EFI memory map");
        return 0;
    }
    *size += 2 * sizeof(EFI_MEMORY_DESCRIPTOR);
    EFI_MEMORY_DESCRIPTOR *map = grub_malloc(*size);
    if (!map)
        return 0;
    status = BS->GetMemoryMap(size, map, key, stride, &version);
    if (status || *stride < sizeof(*map)) {
        grub_free(map);
        grub_error(GRUB_ERR_BAD_OS, "cannot read EFI memory map");
        return 0;
    }
    return map;
}
/* Stage above all kernel destinations. Firmware, GRUB's image and its heap may
   be overwritten by Linux; only this staging and the copied trampoline survive. */
static int allocate_high(struct allocation *a, UINTN bytes, grub_uint64_t floor, uint32_t type)
{
    UINTN size, key, stride;
    EFI_MEMORY_DESCRIPTOR *map = memory_map(&size, &key, &stride);
    if (!map)
        return 0;
    a->pages = (bytes + 4095) / 4096;
    grub_uint64_t best = 0;
    for (UINTN off = 0; off < size; off += stride) {
        EFI_MEMORY_DESCRIPTOR *d = (void *)((char *)map + off);
        if (d->Type != EfiConventionalMemory || d->NumberOfPages < a->pages)
            continue;
        grub_uint64_t end = d->PhysicalStart + d->NumberOfPages * 4096;
        if (end > 0x40000000ULL)
            continue;
        grub_uint64_t candidate = end - a->pages * 4096;
        if (candidate >= floor && candidate >= d->PhysicalStart && candidate > best)
            best = candidate;
    }
    grub_free(map);
    a->pa = best;
    if (!best || BS->AllocatePages(AllocateAddress, type, a->pages, &a->pa)) {
        a->pages = 0;
        grub_error(GRUB_ERR_OUT_OF_MEMORY, "no staging space above Linux");
        return 0;
    }
    return 1;
}
static void release(struct allocation *a)
{
    if (a->pages)
        BS->FreePages(a->pa, a->pages);
    a->pa = a->pages = 0;
}
static grub_err_t unload(void)
{
    release(&initrd);
    release(&kernel);
    release(&control);
    handoff = 0;
    entry = kernel_end = parameter_address = 0;
    return GRUB_ERR_NONE;
}
static grub_err_t boot_linux(void)
{
    grub_printf("Starting Linux/Alpha via OSF PAL compatibility handoff\n");
    grub_arch_sync_caches(handoff->code, 1024);
    /* No EFI calls, GRUB callbacks, stack use or firmware references after a
       successful exit. The copied leaf trampoline disables interrupts. */
    UINTN size, key, stride;
    EFI_MEMORY_DESCRIPTOR *map = memory_map(&size, &key, &stride);
    if (!map)
        return grub_errno;
    EFI_STATUS status = BS->ExitBootServices(grub_efi_image_handle, key);
    if (status == EFI_INVALID_PARAMETER) {
        grub_free(map);
        map = memory_map(&size, &key, &stride);
        if (!map)
            return grub_errno;
        status = BS->ExitBootServices(grub_efi_image_handle, key);
    }
    if (status) {
        grub_free(map);
        return grub_error(GRUB_ERR_BAD_OS, "ExitBootServices failed");
    }
    ((void (*)(struct segment *, void *, grub_uint64_t, grub_uint64_t))handoff->code)(
        handoff->segments, handoff->params, parameter_address, entry);
    __builtin_unreachable();
}
static grub_err_t linux_command(grub_command_t cmd, int argc, char **argv)
{
    (void)cmd;
    if (!argc)
        return grub_error(GRUB_ERR_BAD_ARGUMENT, "linux requires an uncompressed Alpha ELF kernel");
    grub_loader_unset();
    unload();
    grub_file_t file = grub_file_open(argv[0], GRUB_FILE_TYPE_LINUX_KERNEL);
    if (!file)
        return grub_errno;
    Elf64_Ehdr eh;
    Elf64_Phdr ph[MAX_SEGMENTS];
    unsigned segments = 0;
    if (grub_file_read(file, &eh, sizeof eh) != sizeof eh ||
        grub_memcmp(eh.e_ident, ELFMAG, SELFMAG) || eh.e_ident[EI_CLASS] != ELFCLASS64 ||
        eh.e_ident[EI_DATA] != ELFDATA2LSB || eh.e_ident[EI_VERSION] != EV_CURRENT ||
        eh.e_version != EV_CURRENT || eh.e_machine != EM_ALPHA || eh.e_type != ET_EXEC ||
        eh.e_ehsize != sizeof eh || eh.e_phentsize != sizeof ph[0] || !eh.e_phnum ||
        eh.e_phnum > MAX_SEGMENTS || eh.e_phoff > file->size ||
        eh.e_phnum * sizeof ph[0] > file->size - eh.e_phoff) {
        grub_error(GRUB_ERR_BAD_OS, "not a supported Linux/Alpha ELF64 image");
        goto fail;
    }
    grub_file_seek(file, eh.e_phoff);
    if (grub_file_read(file, ph, eh.e_phnum * sizeof ph[0]) !=
        (grub_ssize_t)(eh.e_phnum * sizeof ph[0]))
        goto fail;
    grub_uint64_t low = ~0ULL, high = 0;
    int executable_entry = 0;
    for (unsigned i = 0; i < eh.e_phnum; i++) {
        if (ph[i].p_type == PT_INTERP || ph[i].p_type == PT_DYNAMIC) {
            grub_error(GRUB_ERR_BAD_OS, "dynamic kernel is unsupported");
            goto fail;
        }
        if (ph[i].p_type != PT_LOAD || !ph[i].p_memsz)
            continue;
        Elf64_Phdr *p = &ph[i];
        if (p->p_vaddr < ALPHA_KSEG + 0x310000 || p->p_vaddr >= ALPHA_KSEG + 0x40000000 ||
            p->p_memsz > ALPHA_KSEG + 0x40000000 - p->p_vaddr || p->p_filesz > p->p_memsz ||
            p->p_offset > file->size || p->p_filesz > file->size - p->p_offset ||
            (p->p_align > 1 && ((p->p_align & (p->p_align - 1)) ||
                                ((p->p_vaddr - p->p_offset) & (p->p_align - 1))))) {
            grub_error(GRUB_ERR_BAD_OS, "invalid Linux load segment");
            goto fail;
        }
        for (unsigned j = 0; j < i; j++)
            if (ph[j].p_type == PT_LOAD && ph[j].p_memsz &&
                p->p_vaddr < ph[j].p_vaddr + ph[j].p_memsz &&
                ph[j].p_vaddr < p->p_vaddr + p->p_memsz) {
                grub_error(GRUB_ERR_BAD_OS, "overlapping Linux segments");
                goto fail;
            }
        if (p->p_vaddr < low)
            low = p->p_vaddr;
        if (p->p_vaddr + p->p_memsz > high)
            high = p->p_vaddr + p->p_memsz;
        if ((p->p_flags & PF_X) && eh.e_entry >= p->p_vaddr &&
            eh.e_entry - p->p_vaddr < p->p_filesz)
            executable_entry = 1;
        segments++;
    }
    /* Linux/Alpha's two supported link layouts both put PARAM 24 KiB below
       the first loaded byte. Reject other ELF applications as kernels. */
    if (!segments || !executable_entry ||
        (low != ALPHA_KSEG + 0x310000 && low != ALPHA_KSEG + 0x1010000)) {
        grub_error(GRUB_ERR_BAD_OS, "unsupported Linux/Alpha link layout");
        goto fail;
    }
    kernel_end = high - ALPHA_KSEG;
    if (file->size > 64 * 1024 * 1024 ||
        !allocate_high(&kernel, file->size, kernel_end, EfiLoaderData) ||
        !allocate_high(&control, sizeof(struct control), kernel_end, EfiLoaderCode))
        goto fail;
    handoff = (void *)(ALPHA_KSEG + control.pa);
    grub_memset(handoff, 0, sizeof *handoff);
    grub_file_seek(file, 0);
    if (grub_file_read(file, (void *)(ALPHA_KSEG + kernel.pa), file->size) !=
        (grub_ssize_t)file->size)
        goto fail;
    unsigned n = 0;
    for (unsigned i = 0; i < eh.e_phnum; i++)
        if (ph[i].p_type == PT_LOAD && ph[i].p_memsz) {
            handoff->segments[n++] = (struct segment){ALPHA_KSEG + kernel.pa + ph[i].p_offset,
                                                      ph[i].p_vaddr, ph[i].p_filesz, ph[i].p_memsz};
        }
    unsigned offset = 0;
    for (int i = 1; i < argc; i++) {
        grub_size_t len = grub_strlen(argv[i]);
        if (len + (i > 1) + offset >= 256) {
            grub_error(GRUB_ERR_BAD_ARGUMENT, "Alpha kernel command line exceeds 255 bytes");
            goto fail;
        }
        if (i > 1)
            handoff->params[offset++] = ' ';
        grub_memcpy(handoff->params + offset, argv[i], len);
        offset += len;
    }
    grub_size_t code_size = alpha_linux_trampoline_end - alpha_linux_trampoline;
    if (code_size > sizeof handoff->code) {
        grub_error(GRUB_ERR_BUG, "Linux trampoline too large");
        goto fail;
    }
    grub_memcpy(handoff->code, alpha_linux_trampoline, code_size);
    entry = eh.e_entry;
    parameter_address = low - 0x6000;
    grub_file_close(file);
    grub_loader_set(boot_linux, unload,
                    GRUB_LOADER_FLAG_NORETURN | GRUB_LOADER_FLAG_EFI_KEEP_ALLOCATED_MEMORY);
    grub_printf("Linux/Alpha ELF staged; OSF PAL compatibility path\n");
    return GRUB_ERR_NONE;
fail:
    grub_file_close(file);
    unload();
    if (!grub_errno)
        grub_error(GRUB_ERR_BAD_OS, "short Linux kernel read");
    return grub_errno;
}
static grub_err_t initrd_command(grub_command_t cmd, int argc, char **argv)
{
    (void)cmd;
    if (!handoff)
        return grub_error(GRUB_ERR_BAD_ARGUMENT, "load Linux before initrd");
    if (argc != 1)
        return grub_error(GRUB_ERR_BAD_ARGUMENT, "initrd requires one archive");
    release(&initrd);
    grub_memset(handoff->params + 0x100, 0, 16);
    grub_file_t file = grub_file_open(argv[0], GRUB_FILE_TYPE_LINUX_INITRD);
    if (!file)
        return grub_errno;
    if (!file->size || file->size > 64 * 1024 * 1024 ||
        !allocate_high(&initrd, file->size, kernel_end, EfiLoaderData)) {
        grub_file_close(file);
        if (!grub_errno)
            grub_error(GRUB_ERR_BAD_ARGUMENT, "invalid initrd size");
        return grub_errno;
    }
    if (grub_file_read(file, (void *)(ALPHA_KSEG + initrd.pa), file->size) !=
        (grub_ssize_t)file->size) {
        grub_file_close(file);
        release(&initrd);
        return grub_error(GRUB_ERR_READ_ERROR, "short initrd read");
    }
    grub_uint64_t values[2] = {ALPHA_KSEG + initrd.pa, file->size};
    grub_memcpy(handoff->params + 0x100, values, sizeof values);
    grub_file_close(file);
    return GRUB_ERR_NONE;
}
#endif
void alpha_linux_init(void)
{
    grub_register_command("linux", linux_command, "FILE [ARGS...]",
                          "Load Linux/Alpha (OSF PAL compatibility only).");
#ifdef KOTL_NATIVE
    grub_register_command("ev9handoff", ev9_handoff_command, "FILE",
                          "Stage a self-contained EV9 EFI handoff application.");
#else
    grub_register_command("initrd", initrd_command, "FILE", "Load a Linux initramfs archive.");
#endif
}
