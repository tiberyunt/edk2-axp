/* Alpha EFI platform adapter. SPDX-License-Identifier: GPL-3.0-or-later */
#include <grub/command.h>
#include <grub/dl.h>
#include <grub/efi/console.h>
#include <grub/efi/efi.h>
#include <grub/kernel.h>
#include <grub/misc.h>
#include <grub/mm.h>
#include <grub/time.h>
#ifdef KOTL_NATIVE
#include "../firmware/kotl/kotl.h"
#endif
#include "efi.h"
EFI_SYSTEM_TABLE *alpha_efi_system;
#define system alpha_efi_system
extern void alpha_efi_disk_init(void);
extern void alpha_selftest_init(void);
extern void alpha_linux_init(void);
extern char *alpha_efi_boot_device(void);
static EFI_HANDLE image;
int grub_efi_is_finished;
grub_addr_t grub_modbase;
static grub_uint64_t time_ms(void)
{
#ifdef KOTL_NATIVE
    KSI_RESULT result = ksi_call(KSI_TIME, 0);
    if (result.error)
        grub_fatal("KSI clock failed");
    return result.value / 24000;
#else
    register UINTN a0 __asm__("$16") = 7;
    register UINTN v0 __asm__("$0");
    __asm__ volatile("call_pal 9"
                     : "=r"(v0)
                     : "r"(a0)
                     : "$1", "$22", "$23", "$24", "$25", "memory");
    return v0 / 1000000;
#endif
}
static grub_err_t halt_command(grub_command_t cmd, int argc, char **argv)
{
    (void)cmd;
    (void)argc;
    (void)argv;
    system->RuntimeServices->ResetSystem(2, EFI_SUCCESS, 0, 0);
    for (;;) {
    }
}
void grub_machine_init(void)
{
    grub_console_init();
    EFI_PHYSICAL_ADDRESS heap = 0;
    if (system->BootServices->AllocatePages(AllocateAnyPages, EfiLoaderData, 2048, &heap))
        grub_fatal("cannot allocate GRUB heap");
    grub_mm_init_region((void *)(ALPHA_KSEG + heap), 2048 * 4096);
    grub_install_get_time_ms(time_ms);
    alpha_efi_disk_init();
    alpha_selftest_init();
    alpha_linux_init();
    grub_dl_load("boot");
    grub_dl_load("terminal");
    grub_dl_load("ls");
    grub_dl_load("cat");
    grub_dl_load("echo");
    grub_dl_load("sleep");
    grub_dl_load("test");
    grub_register_command("halt", halt_command, 0, "Shut down the machine.");
    grub_printf("GNU GRUB 2.12 - experimental Alpha EFI port\n");
}
void grub_machine_fini(int flags)
{
    (void)flags;
}
void grub_machine_get_bootlocation(char **device, char **path)
{
    *device = alpha_efi_boot_device();
    *path = grub_strdup("/EFI/BOOT");
    EFI_GUID guid = EFI_LOADED_IMAGE_PROTOCOL_GUID;
    EFI_LOADED_IMAGE_PROTOCOL *loaded = 0;
    if (system->BootServices->HandleProtocol(image, &guid, (void **)&loaded) || !loaded->FilePath)
        return;
    const unsigned char *p = loaded->FilePath;
    if (p[0] != 4 || p[1] != 4)
        return;
    unsigned bytes = p[2] | ((unsigned)p[3] << 8);
    if (bytes < 6 || bytes > 1024 || (bytes & 1))
        return;
    char name[512];
    unsigned n = 0;
    for (unsigned i = 4; i + 2 < bytes && n + 1 < sizeof name; i += 2) {
        unsigned c = p[i] | ((unsigned)p[i + 1] << 8);
        if (!c || c > 127)
            return;
        name[n++] = c == '\\' ? '/' : c;
    }
    name[n] = 0;
    char *slash = grub_strrchr(name, '/');
    if (!slash)
        return;
    if (slash == name)
        slash[1] = 0;
    else
        *slash = 0;
    grub_free(*path);
    *path = grub_strdup(name);
}
void grub_arch_sync_caches(void *start, grub_size_t size)
{
    (void)start;
    (void)size;
    __asm__ volatile("mb; call_pal 0x86" ::: "memory");
}
void grub_arch_sync_dma_caches(volatile void *start, grub_size_t size)
{
    (void)start;
    (void)size;
    __asm__ volatile("mb" ::: "memory");
}
EFI_STATUS efi_main(EFI_HANDLE handle, EFI_SYSTEM_TABLE *table)
{
    image = handle;
    system = table;
    grub_efi_image_handle = handle;
    grub_efi_system_table = (void *)table;
    grub_main();
    return EFI_LOAD_ERROR;
}
