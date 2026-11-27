/* SPDX-License-Identifier: BSD-2-Clause-Patent */
#include <Base.h>
#include <Library/TimerLib.h>
#include <Library/BaseLib.h>
UINT64 EFIAPI GetPerformanceCounter(VOID){UINT64 t=*(volatile UINT64*)0x04000000;MemoryFence();return t;}
UINT64 EFIAPI GetPerformanceCounterProperties(UINT64 *Start,UINT64 *End){if(Start)*Start=0;if(End)*End=MAX_UINT64;return 24000000;}
UINT64 EFIAPI GetTimeInNanoSecond(UINT64 Ticks){return (Ticks/3)*125+(Ticks%3)*125/3;}
UINTN EFIAPI MicroSecondDelay(UINTN Value){UINT64 start=GetPerformanceCounter();while(GetPerformanceCounter()-start<(UINT64)Value*24)CpuPause();return Value;}
UINTN EFIAPI NanoSecondDelay(UINTN Value){UINT64 start=GetPerformanceCounter(),ticks=(Value/125)*3+((Value%125)*3+124)/125;while(GetPerformanceCounter()-start<ticks)CpuPause();return Value;}
