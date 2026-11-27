/* SPDX-License-Identifier: MIT */
#pragma once
#include <Uefi.h>
#include <KotlPlatform.h>
VOID KotlLegacyInitialize(EFI_HANDLE,EFI_SYSTEM_TABLE *,KOTL_PLATFORM_INFO *);
VOID KotlLegacyBoot(VOID);
VOID KotlLegacyExit(VOID);
VOID KotlLegacyReset(UINT32);
VOID KotlLegacyVirtualize(EFI_CONVERT_POINTER);
VOID KotlLegacyConsoleChar(CHAR8);
UINT32 KotlLegacyKey(VOID);
