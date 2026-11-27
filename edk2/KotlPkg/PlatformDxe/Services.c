/* Native CPU/timer, serial console, RTC and BDS architectural services.
 * SPDX-License-Identifier: BSD-2-Clause-Patent */
#include <PiDxe.h>
#include <KotlPlatform.h>
#include <Protocol/Cpu.h>
#include <Protocol/Timer.h>
#include <Protocol/Bds.h>
#include <Protocol/Security.h>
#include <Protocol/Security2.h>
#include <Protocol/Variable.h>
#include <Protocol/VariableWrite.h>
#include <Protocol/Reset.h>
#include <Protocol/RealTimeClock.h>
#include <Protocol/Capsule.h>
#include <Guid/EventGroup.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/HobLib.h>
#include <Library/DxeServicesTableLib.h>
#include <Guid/Fdt.h>
#include <Library/LegacyPlatformLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
static EFI_TIMER_NOTIFY TickNotify;
static UINT64 TickPeriod,LastTick;
static EFI_CPU_INTERRUPT_HANDLER Handlers[64];
static UINT64 RtcBase;
extern VOID KotlIrqEntry(VOID);
static UINT64 Counter(VOID){UINT64 value=*(volatile UINT64*)0x04000000;MemoryFence();return value;}
static EFI_STATUS EFIAPI CpuFlush(EFI_CPU_ARCH_PROTOCOL *This,EFI_PHYSICAL_ADDRESS Address,UINT64 Length,EFI_CPU_FLUSH_TYPE Type){(void)This;(void)Address;(void)Length;if(Type>=EfiCpuMaxFlushType)return EFI_INVALID_PARAMETER;MemoryFence();return EFI_SUCCESS;}
static EFI_STATUS EFIAPI CpuEnable(EFI_CPU_ARCH_PROTOCOL *This){(void)This;EnableInterrupts();return EFI_SUCCESS;}
static EFI_STATUS EFIAPI CpuDisable(EFI_CPU_ARCH_PROTOCOL *This){(void)This;DisableInterrupts();return EFI_SUCCESS;}
static EFI_STATUS EFIAPI CpuState(EFI_CPU_ARCH_PROTOCOL *This,BOOLEAN *State){(void)This;if(!State)return EFI_INVALID_PARAMETER;*State=GetInterruptState();return EFI_SUCCESS;}
static EFI_STATUS EFIAPI CpuInit(EFI_CPU_ARCH_PROTOCOL *This,EFI_CPU_INIT_TYPE Type){(void)This;(void)Type;return EFI_UNSUPPORTED;}
static EFI_STATUS EFIAPI CpuRegister(EFI_CPU_ARCH_PROTOCOL *This,EFI_EXCEPTION_TYPE Type,EFI_CPU_INTERRUPT_HANDLER Handler){(void)This;if(Type<0 || Type>=64)return EFI_UNSUPPORTED;if(Type==2)return Handler?EFI_ALREADY_STARTED:EFI_ACCESS_DENIED;if(Handler&&Handlers[Type])return EFI_ALREADY_STARTED;if(!Handler&&!Handlers[Type])return EFI_INVALID_PARAMETER;Handlers[Type]=Handler;return EFI_SUCCESS;}
static EFI_STATUS EFIAPI CpuTimer(EFI_CPU_ARCH_PROTOCOL *This,UINT32 Index,UINT64 *Value,UINT64 *Period){(void)This;if(Index||!Value)return EFI_INVALID_PARAMETER;*Value=Counter();if(Period)*Period=41666667;return EFI_SUCCESS;}
static EFI_STATUS EFIAPI CpuAttributes(EFI_CPU_ARCH_PROTOCOL *This,EFI_PHYSICAL_ADDRESS Address,UINT64 Length,UINT64 Attributes){(void)This;if(!Length || Address+Length<Address)return EFI_INVALID_PARAMETER;if(Attributes&~(EFI_MEMORY_UC|EFI_MEMORY_WB|EFI_MEMORY_RUNTIME))return EFI_UNSUPPORTED;if((Address>=0x100000000ULL && (Attributes&EFI_MEMORY_UC)) || (Address<0x100000000ULL && (Attributes&EFI_MEMORY_WB)))return EFI_UNSUPPORTED;MemoryFence();return EFI_SUCCESS;}
static EFI_CPU_ARCH_PROTOCOL Cpu={CpuFlush,CpuEnable,CpuDisable,CpuState,CpuInit,CpuRegister,CpuTimer,CpuAttributes,1,1};
static EFI_STATUS EFIAPI TimerRegister(EFI_TIMER_ARCH_PROTOCOL *This,EFI_TIMER_NOTIFY Handler){(void)This;if(Handler&&TickNotify)return EFI_ALREADY_STARTED;if(!Handler&&!TickNotify)return EFI_INVALID_PARAMETER;TickNotify=Handler;return EFI_SUCCESS;}
static EFI_STATUS EFIAPI TimerPeriod(EFI_TIMER_ARCH_PROTOCOL *This,UINT64 Period){(void)This;if(Period>MAX_UINT64/24)return EFI_INVALID_PARAMETER;BOOLEAN Old=SaveAndDisableInterrupts();TickPeriod=Period;LastTick=Counter();*(volatile UINT64*)0x04000100=Period?LastTick+(Period*24+9)/10:MAX_UINT64;*(volatile UINT64*)0x03010200=Period?(1ULL<<2):0;MemoryFence();SetInterruptState(Old);return EFI_SUCCESS;}
static EFI_STATUS EFIAPI TimerGet(EFI_TIMER_ARCH_PROTOCOL *This,UINT64 *Period){(void)This;if(!Period)return EFI_INVALID_PARAMETER;*Period=TickPeriod;return EFI_SUCCESS;}
static EFI_STATUS EFIAPI TimerSoft(EFI_TIMER_ARCH_PROTOCOL *This){(void)This;EFI_TPL Old=gBS->RaiseTPL(TPL_HIGH_LEVEL);if(TickNotify)TickNotify(TickPeriod);gBS->RestoreTPL(Old);return EFI_SUCCESS;}
static EFI_TIMER_ARCH_PROTOCOL Timer={TimerRegister,TimerPeriod,TimerGet,TimerSoft};
VOID KotlIrqDispatch(UINT64 *Registers)
{
 register UINT64 Cause __asm__("$1");__asm__ volatile(".long 0x64200003":"=r"(Cause));
 if(!(Cause>>63)){DEBUG((DEBUG_ERROR,"Kotl K trap %Lx\n",Cause));ASSERT(FALSE);}
 UINT32 Source=*(volatile UINT32*)0x03010000;
 if(Source==2){UINT64 Now=Counter(),Elapsed=Now-LastTick;LastTick=Now;*(volatile UINT64*)0x04000100=TickPeriod?Now+(TickPeriod*24+9)/10:MAX_UINT64;MemoryFence();EFI_TPL Old=gBS->RaiseTPL(TPL_HIGH_LEVEL);if(TickNotify)TickNotify((Elapsed/24)*10+(Elapsed%24)*10/24);gBS->RestoreTPL(Old);}
 else if(Source<64 && Handlers[Source]){EFI_SYSTEM_CONTEXT Context;ZeroMem(&Context,sizeof Context);Context.SystemContextAlpha64=(EFI_SYSTEM_CONTEXT_ALPHA64*)Registers;Handlers[Source](Source,Context);}
 else {DEBUG((DEBUG_ERROR,"Unhandled KAIA source %u\n",Source));ASSERT(FALSE);}
}
static EFI_SIMPLE_TEXT_OUTPUT_MODE TextMode={1,0,7,0,0,TRUE};
static EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL TextOut;
static EFI_STATUS EFIAPI TextClear(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This);
static VOID Char(CHAR8 c){KotlLegacyConsoleChar(c);}
static VOID String(CONST CHAR8 *s){while(*s)Char(*s++);}
static VOID Decimal(UINTN n){if(n>=10)Decimal(n/10);Char('0'+n%10);}
static EFI_STATUS EFIAPI TextReset(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,BOOLEAN Extended){(void)Extended;return TextClear(This);}
static EFI_STATUS EFIAPI TextWrite(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,CHAR16 *s){(void)This;if(!s)return EFI_INVALID_PARAMETER;while(*s){CHAR16 c=*s++;CHAR8 a=c<128?c:(c==0x2500?'-':c==0x2502?'|':c>=0x250c&&c<=0x253c?'+':'?');Char(a);if(a=='\r')TextMode.CursorColumn=0;else if(a=='\n'){if(TextMode.CursorRow<24)TextMode.CursorRow++;}else if(a=='\b'){if(TextMode.CursorColumn)TextMode.CursorColumn--;}else if(a>=32 && ++TextMode.CursorColumn==80){TextMode.CursorColumn=0;if(TextMode.CursorRow<24)TextMode.CursorRow++;}}return EFI_SUCCESS;}
static EFI_STATUS EFIAPI TextTest(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,CHAR16 *s){(void)This;if(!s)return EFI_INVALID_PARAMETER;while(*s)if(*s++>0x253c)return EFI_UNSUPPORTED;return EFI_SUCCESS;}
static EFI_STATUS EFIAPI TextQuery(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,UINTN Mode,UINTN *Cols,UINTN *Rows){(void)This;if(Mode)return EFI_UNSUPPORTED;if(!Cols||!Rows)return EFI_INVALID_PARAMETER;*Cols=80;*Rows=25;return EFI_SUCCESS;}
static EFI_STATUS EFIAPI TextModeSet(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,UINTN Mode){return Mode?EFI_UNSUPPORTED:TextClear(This);}
extern VOID KotlLegacyConsoleAttribute(UINTN);
extern VOID KotlLegacyConsolePosition(UINTN,UINTN);
static EFI_STATUS EFIAPI TextAttribute(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,UINTN Attribute){(void)This;if(Attribute>127)return EFI_UNSUPPORTED;TextMode.Attribute=Attribute;static CONST UINT8 Ansi[8]={0,4,2,6,1,5,3,7};String("\033[");Decimal((Attribute&8?90:30)+Ansi[Attribute&7]);Char(';');Decimal(40+Ansi[(Attribute>>4)&7]);Char('m');KotlLegacyConsoleAttribute(Attribute);return EFI_SUCCESS;}
static EFI_STATUS EFIAPI TextClear(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This){(void)This;String("\033[2J\033[H");TextMode.CursorColumn=TextMode.CursorRow=0;return EFI_SUCCESS;}
static EFI_STATUS EFIAPI TextPosition(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,UINTN x,UINTN y){(void)This;if(x>=80||y>=25)return EFI_UNSUPPORTED;String("\033[");Decimal(y+1);Char(';');Decimal(x+1);Char('H');KotlLegacyConsolePosition(x,y);TextMode.CursorColumn=x;TextMode.CursorRow=y;return EFI_SUCCESS;}
static EFI_STATUS EFIAPI TextCursor(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,BOOLEAN Visible){(void)This;TextMode.CursorVisible=Visible;String(Visible?"\033[?25h":"\033[?25l");return EFI_SUCCESS;}
static EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL TextOut={TextReset,TextWrite,TextTest,TextQuery,TextModeSet,TextAttribute,TextClear,TextPosition,TextCursor,&TextMode};
static EFI_INPUT_KEY Pending;
static BOOLEAN KeyReady;
static VOID PollKey(VOID){if(!KeyReady){UINT32 Key=KotlLegacyKey();if(Key){Pending.ScanCode=Key>>16;Pending.UnicodeChar=Key&0xffff;KeyReady=TRUE;}}}
static EFI_STATUS EFIAPI InputReset(EFI_SIMPLE_TEXT_INPUT_PROTOCOL *This,BOOLEAN Extended){(void)This;(void)Extended;KeyReady=FALSE;return EFI_SUCCESS;}
static EFI_STATUS EFIAPI InputRead(EFI_SIMPLE_TEXT_INPUT_PROTOCOL *This,EFI_INPUT_KEY *Key){(void)This;if(!Key)return EFI_INVALID_PARAMETER;PollKey();if(!KeyReady)return EFI_NOT_READY;*Key=Pending;KeyReady=FALSE;return EFI_SUCCESS;}
static VOID EFIAPI KeyWait(EFI_EVENT Event,VOID *Context){(void)Context;PollKey();if(KeyReady)gBS->SignalEvent(Event);}
static EFI_SIMPLE_TEXT_INPUT_PROTOCOL Input={InputReset,InputRead,NULL};
static EFI_STATUS EFIAPI Authenticate(CONST EFI_SECURITY_ARCH_PROTOCOL *This,UINT32 Status,CONST EFI_DEVICE_PATH_PROTOCOL *Path){(void)This;(void)Path;return (Status&EFI_AUTH_STATUS_TEST_FAILED)?EFI_SECURITY_VIOLATION:EFI_SUCCESS;}
static EFI_STATUS EFIAPI Authenticate2(CONST EFI_SECURITY2_ARCH_PROTOCOL *This,CONST EFI_DEVICE_PATH_PROTOCOL *Path,VOID *Buffer,UINTN Size,BOOLEAN BootPolicy){(void)This;(void)Path;(void)Buffer;(void)Size;(void)BootPolicy;return EFI_SUCCESS; /* Secure Boot is not enabled. */}
static EFI_SECURITY_ARCH_PROTOCOL Security={Authenticate};
static EFI_SECURITY2_ARCH_PROTOCOL Security2={Authenticate2};
static BOOLEAN Leap(UINTN y){return y%4==0&&(y%100!=0||y%400==0);}
static UINTN Days(UINTN y,UINTN m){static CONST UINT8 Month[12]={31,28,31,30,31,30,31,31,30,31,30,31};return Month[m-1]+(m==2&&Leap(y));}
static EFI_STATUS EFIAPI GetTime(EFI_TIME *Time,EFI_TIME_CAPABILITIES *Caps){if(!Time)return EFI_INVALID_PARAMETER;INT64 seconds;UINT32 nanos;do{seconds=*(volatile UINT64*)(UINTN)RtcBase;nanos=*(volatile UINT64*)(UINTN)(RtcBase+8);}while(seconds!=(INT64)*(volatile UINT64*)(UINTN)RtcBase);INT64 days=seconds/86400,rest=seconds%86400;if(rest<0){rest+=86400;days--;}UINTN year=1970;if(days<0){do{year--;days+=Leap(year)?366:365;}while(days<0);}else{while(days>=(Leap(year)?366:365)){days-=Leap(year)?366:365;year++;}}UINTN month=1;while(days>=(INT64)Days(year,month)){days-=Days(year,month);month++;}ZeroMem(Time,sizeof *Time);Time->Year=year;Time->Month=month;Time->Day=days+1;Time->Hour=rest/3600;Time->Minute=rest/60%60;Time->Second=rest%60;Time->Nanosecond=nanos;Time->TimeZone=0;if(Caps){Caps->Resolution=1;Caps->Accuracy=50000000;Caps->SetsToZero=FALSE;}return EFI_SUCCESS;}
static EFI_STATUS EFIAPI SetTime(EFI_TIME *Time){if(!Time||Time->Year<1900||Time->Year>9999||Time->Month<1||Time->Month>12||Time->Day<1||Time->Day>Days(Time->Year,Time->Month)||Time->Hour>23||Time->Minute>59||Time->Second>59||Time->Nanosecond>=1000000000||((Time->TimeZone<-1440||Time->TimeZone>1440)&&Time->TimeZone!=EFI_UNSPECIFIED_TIMEZONE)||(Time->Daylight&~3))return EFI_INVALID_PARAMETER;INT64 days=0;for(UINTN y=1970;y<Time->Year;y++)days+=Leap(y)?366:365;for(UINTN y=Time->Year;y<1970;y++)days-=Leap(y)?366:365;for(UINTN m=1;m<Time->Month;m++)days+=Days(Time->Year,m);days+=Time->Day-1;INT64 seconds=days*86400+Time->Hour*3600+Time->Minute*60+Time->Second;if(Time->TimeZone!=EFI_UNSPECIFIED_TIMEZONE)seconds-=Time->TimeZone*60;*(volatile UINT64*)(UINTN)RtcBase=seconds;MemoryFence();return *(volatile UINT64*)(UINTN)(RtcBase+24)?EFI_DEVICE_ERROR:EFI_SUCCESS;}
static EFI_STATUS EFIAPI GetWakeup(BOOLEAN *Enabled,BOOLEAN *PendingWake,EFI_TIME *Time){(void)Enabled;(void)PendingWake;(void)Time;return EFI_UNSUPPORTED;}
static EFI_STATUS EFIAPI SetWakeup(BOOLEAN Enable,EFI_TIME *Time){(void)Enable;(void)Time;return EFI_UNSUPPORTED;}
static VOID EFIAPI Reset(EFI_RESET_TYPE Type,EFI_STATUS Status,UINTN Bytes,VOID *Data){(void)Status;(void)Bytes;(void)Data;DisableInterrupts();KotlLegacyReset(Type);for(;;){}}
static EFI_STATUS EFIAPI UpdateCapsule(EFI_CAPSULE_HEADER **Caps,UINTN Count,EFI_PHYSICAL_ADDRESS List){(void)Caps;(void)Count;(void)List;return EFI_UNSUPPORTED;}
static EFI_STATUS EFIAPI QueryCapsule(EFI_CAPSULE_HEADER **Caps,UINTN Count,UINT64 *Maximum,EFI_RESET_TYPE *Type){(void)Caps;(void)Count;(void)Maximum;(void)Type;return EFI_UNSUPPORTED;}
static VOID EFIAPI ExitNotify(EFI_EVENT Event,VOID *Context){(void)Event;(void)Context;TimerPeriod(&Timer,0);DisableInterrupts();KotlLegacyExit();}
static VOID EFIAPI VirtualNotify(EFI_EVENT Event,VOID *Context){(void)Event;(void)Context;gRT->ConvertPointer(0,(VOID**)&RtcBase);KotlLegacyVirtualize(gRT->ConvertPointer);}
static VOID EFIAPI BdsEntry(EFI_BDS_ARCH_PROTOCOL *This){(void)This;DEBUG((DEBUG_INFO,"PASS: EDK II DXE architectural protocols available; entering BDS\n"));KotlLegacyBoot();ASSERT(FALSE);}
static EFI_BDS_ARCH_PROTOCOL Bds={BdsEntry};
VOID KotlInstallServices(EFI_HANDLE Image,EFI_SYSTEM_TABLE *Table)
{
 EFI_HOB_GUID_TYPE *Hob=GetFirstGuidHob(&gKotlPlatformHobGuid);ASSERT(Hob!=NULL);KOTL_PLATFORM_INFO *Info=GET_GUID_HOB_DATA(Hob);RtcBase=Info->Syscon+0x5000;
 EFI_HANDLE Console=NULL;EFI_STATUS Status=gBS->InstallMultipleProtocolInterfaces(&Console,&gEfiSimpleTextOutProtocolGuid,&TextOut,&gEfiSimpleTextInProtocolGuid,&Input,NULL);ASSERT_EFI_ERROR(Status);
 Table->ConOut=Table->StdErr=&TextOut;Table->ConIn=&Input;Table->ConsoleOutHandle=Table->StandardErrorHandle=Table->ConsoleInHandle=Console;
 Status=gBS->CreateEvent(EVT_NOTIFY_WAIT,TPL_CALLBACK,KeyWait,NULL,&Input.WaitForKey);ASSERT_EFI_ERROR(Status);
 KotlLegacyInitialize(Image,Table,Info);
 Status=gBS->InstallConfigurationTable(&gFdtTableGuid,(VOID*)(UINTN)Info->Dtb);ASSERT_EFI_ERROR(Status);
 register UINT64 Vector __asm__("$1")=(UINTN)KotlIrqEntry;__asm__ volatile(".long 0x74010001"::"r"(Vector):"memory");
 Table->RuntimeServices->GetTime=GetTime;Table->RuntimeServices->SetTime=SetTime;Table->RuntimeServices->GetWakeupTime=GetWakeup;Table->RuntimeServices->SetWakeupTime=SetWakeup;Table->RuntimeServices->ResetSystem=Reset;Table->RuntimeServices->UpdateCapsule=UpdateCapsule;Table->RuntimeServices->QueryCapsuleCapabilities=QueryCapsule;
 EFI_HANDLE Arch=NULL;
 Status=gBS->InstallMultipleProtocolInterfaces(&Arch,&gEfiCpuArchProtocolGuid,&Cpu,&gEfiTimerArchProtocolGuid,&Timer,&gEfiSecurityArchProtocolGuid,&Security,&gEfiSecurity2ArchProtocolGuid,&Security2,&gEfiBdsArchProtocolGuid,&Bds,&gEfiVariableArchProtocolGuid,NULL,&gEfiVariableWriteArchProtocolGuid,NULL,&gEfiResetArchProtocolGuid,NULL,&gEfiRealTimeClockArchProtocolGuid,NULL,&gEfiCapsuleArchProtocolGuid,NULL,NULL);ASSERT_EFI_ERROR(Status);
 Status=gDS->AddMemorySpace(EfiGcdMemoryTypeMemoryMappedIo,Info->Syscon,0x20000,EFI_MEMORY_UC|EFI_MEMORY_RUNTIME);ASSERT_EFI_ERROR(Status);
 Status=gDS->SetMemorySpaceAttributes(Info->Syscon,0x20000,EFI_MEMORY_UC|EFI_MEMORY_RUNTIME);ASSERT_EFI_ERROR(Status);
 EFI_EVENT Event;Status=gBS->CreateEventEx(EVT_NOTIFY_SIGNAL,TPL_NOTIFY,ExitNotify,NULL,&gEfiEventExitBootServicesGuid,&Event);ASSERT_EFI_ERROR(Status);Status=gBS->CreateEventEx(EVT_NOTIFY_SIGNAL,TPL_NOTIFY,VirtualNotify,NULL,&gEfiEventVirtualAddressChangeGuid,&Event);ASSERT_EFI_ERROR(Status);
 Status=TimerPeriod(&Timer,100000);ASSERT_EFI_ERROR(Status);
 DEBUG((DEBUG_INFO,"Kotl EDK II native CPU, IRQ timer, RTC, variable, reset and console drivers installed\n"));
}
