/* EFI Block I/O adapter; filesystem parsing stays in GNU GRUB.
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "efi-storage.h"
#include <grub/disk.h>
#include <grub/dl.h>
extern EFI_SYSTEM_TABLE *alpha_efi_system;
static EFI_BLOCK_IO_PROTOCOL *devices[24];
static unsigned count;
static unsigned boot_disk = ~0U;
char *alpha_efi_boot_device(void)
{
    if (boot_disk == ~0U)
        grub_fatal("EFI boot device was not published");
    return grub_xasprintf("efi%u", boot_disk);
}
static int iterate(grub_disk_dev_iterate_hook_t hook, void *data, grub_disk_pull_t pull)
{
    if (pull != GRUB_DISK_PULL_NONE)
        return 0;
    for (unsigned i = 0; i < count; i++) {
        char name[16];
        grub_snprintf(name, sizeof name, "efi%u", i);
        if (hook(name, data))
            return 1;
    }
    return 0;
}
static grub_err_t open_disk(const char *name, grub_disk_t disk)
{
    if (grub_strncmp(name, "efi", 3) || !grub_isdigit(name[3]))
        return grub_error(GRUB_ERR_UNKNOWN_DEVICE, "not an EFI disk");
    const char *end;
    unsigned long n = grub_strtoul(name + 3, &end, 10);
    if (grub_errno)
        return grub_errno;
    if (*end || n >= count)
        return grub_error(GRUB_ERR_UNKNOWN_DEVICE, "unknown EFI disk");
    EFI_BLOCK_IO_MEDIA *m = devices[n]->Media;
    if (!m->MediaPresent)
        return grub_error(GRUB_ERR_BAD_DEVICE, "EFI medium absent");
    unsigned log = 0;
    while (log < 32 && (1ULL << log) < m->BlockSize)
        log++;
    if (log < 9 || log > 16 || (1ULL << log) != m->BlockSize)
        return grub_error(GRUB_ERR_BAD_DEVICE, "unsupported EFI block size");
    disk->id = n;
    disk->data = devices[n];
    disk->log_sector_size = log;
    disk->total_sectors = m->LastBlock + 1;
    disk->max_agglomerate = 1;
    return GRUB_ERR_NONE;
}
static grub_err_t read_disk(grub_disk_t disk, grub_disk_addr_t sector, grub_size_t size,
                            char *buffer)
{
    EFI_BLOCK_IO_PROTOCOL *io = disk->data;
    /* Firmware currently accepts byte-aligned buffers. Bounce when a future
       device imposes stronger alignment, rather than misusing the protocol. */
    UINTN bytes = size << disk->log_sector_size;
    UINTN align = io->Media->IoAlign;
    void *bounce = 0, *target = buffer;
    if (align > 1) {
        if ((align & (align - 1)) || align > 65536)
            return grub_error(GRUB_ERR_BAD_DEVICE, "invalid EFI I/O alignment");
        bounce = grub_memalign(align, bytes);
        if (!bounce)
            return grub_errno;
        target = bounce;
    }
    EFI_STATUS status = io->ReadBlocks(io, io->Media->MediaId, sector, bytes, target);
    if (!status && bounce)
        grub_memcpy(buffer, bounce, bytes);
    grub_free(bounce);
    return status ? grub_error(GRUB_ERR_READ_ERROR, "EFI block read failed") : GRUB_ERR_NONE;
}
static grub_err_t write_disk(grub_disk_t disk, grub_disk_addr_t sector, grub_size_t size,
                             const char *buf)
{
    (void)disk;
    (void)sector;
    (void)size;
    (void)buf;
    return grub_error(GRUB_ERR_WRITE_ERROR, "EFI disk adapter is read-only");
}
static struct grub_disk_dev driver = {.name = "alpha-efi",
                                      .id = GRUB_DISK_DEVICE_EFIDISK_ID,
                                      .disk_iterate = iterate,
                                      .disk_open = open_disk,
                                      .disk_read = read_disk,
                                      .disk_write = write_disk};
void alpha_efi_disk_init(void)
{
    EFI_GUID guid = EFI_BLOCK_IO_PROTOCOL_GUID;
    EFI_HANDLE *handles = 0;
    UINTN n = 0;
    EFI_GUID loaded_guid = EFI_LOADED_IMAGE_PROTOCOL_GUID;
    EFI_LOADED_IMAGE_PROTOCOL *loaded = 0;
    extern void *grub_efi_image_handle;
    EFI_BOOT_SERVICES *bs = alpha_efi_system->BootServices;
    bs->HandleProtocol(grub_efi_image_handle, &loaded_guid, (void **)&loaded);
    if (!bs->LocateHandleBuffer(ByProtocol, &guid, 0, &n, &handles)) {
        for (UINTN i = 0; i < n && count < 24; i++) {
            EFI_BLOCK_IO_PROTOCOL *io = 0;
            if (!bs->HandleProtocol(handles[i], &guid, (void **)&io) && io && io->Media) {
                if (loaded && handles[i] == loaded->DeviceHandle)
                    boot_disk = count;
                devices[count++] = io;
            }
        }
        bs->FreePool(handles);
    }
    grub_disk_dev_register(&driver);
    grub_dl_load("fat");
}
