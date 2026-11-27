/** @file Experimental GCC Alpha AXP EFI ABI binding.
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 */
#pragma once
#if !defined(__alpha__) || !defined(__GNUC__)
#error This binding requires the GNU Alpha compiler
#endif
#define MDE_CPU_ALPHA64
#define EFIAPI
#define ASM_GLOBAL .globl
typedef unsigned long long UINT64;
typedef long long INT64;
typedef unsigned int UINT32;
typedef int INT32;
typedef unsigned short UINT16;
typedef short INT16;
typedef unsigned char UINT8;
typedef signed char INT8;
typedef unsigned char BOOLEAN;
typedef char CHAR8;
typedef unsigned short CHAR16;
typedef unsigned long UINTN;
typedef long INTN;
#define MAX_BIT 0x8000000000000000ULL
#define MAX_2_BITS 0xc000000000000000ULL
#define MAX_ADDRESS 0xffffffffffffffffULL
#define MAX_ALLOC_ADDRESS MAX_ADDRESS
#define MAX_INTN ((INTN)0x7fffffffffffffffULL)
#define MAX_UINTN ((UINTN)0xffffffffffffffffULL)
#define CPU_STACK_ALIGNMENT 16
/* EFI allocation units stay 4 KiB; native hardware pages are 16 KiB. */
#define DEFAULT_PAGE_ALLOCATION_GRANULARITY 0x1000
#define RUNTIME_PAGE_ALLOCATION_GRANULARITY 0x4000
#define FUNCTION_ENTRY_POINT(FunctionPointer) ((VOID *)(UINTN)(FunctionPointer))
#ifndef __USER_LABEL_PREFIX__
#define __USER_LABEL_PREFIX__
#endif
