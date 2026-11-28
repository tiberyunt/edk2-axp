/* SPDX-License-Identifier: BSD-2-Clause-Patent */
#pragma once
#include <Base.h>
typedef struct {
 UINT64 Magic,Version,BootMode;
 UINT64 RamBase,RamSize,Dtb,DtbSize;
 UINT64 Uart,Syscon,Timer,Kaia,Iommu,Ecam,EcamSize,PciMmio32,PciMmio32Size;
 UINT64 KsiEntry,HartCount,Threads;
} KOTL_PLATFORM_INFO;
STATIC_ASSERT(sizeof(KOTL_PLATFORM_INFO)==152,"stage-1 information ABI");
extern EFI_GUID gKotlPlatformHobGuid;
