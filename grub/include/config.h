/* Static Alpha EFI port configuration. SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ALPHA_GRUB_CONFIG_H
#define ALPHA_GRUB_CONFIG_H
#define GRUB_FILE __FILE__
#define GRUB_MACHINE_EFI 1
#define GRUB_MACHINE_ALPHA_EFI 1
#define GRUB_TARGET_CPU "alpha"
#define GRUB_PLATFORM "efi"
#define PACKAGE "grub"
#define PACKAGE_NAME "GRUB"
#define PACKAGE_VERSION "2.12"
#define PACKAGE_STRING "GRUB 2.12"
#define PACKAGE_BUGREPORT "bug-grub@gnu.org"
#define GRUB_BOOT_DIR_NAME "boot"
#define GRUB_DIR_NAME "grub"
#define GRUB_KERNEL_PRELOAD_SPACE_REUSABLE 0
#define GRUB_TARGET_NO_MODULES 1
#define ENABLE_NLS 0
#define HAVE_STPCPY 0
#define HAVE_MEMPCPY 0
#define HAVE_DECL_MEMPCPY 0
#define HAVE_POSIX_MEMALIGN 0
#define _FILE_OFFSET_BITS 64
#endif
