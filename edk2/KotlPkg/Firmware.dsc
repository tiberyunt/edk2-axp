[Defines]
 PLATFORM_NAME = KotlFirmware
 PLATFORM_GUID = 5de0520e-b176-4e02-81c7-65bcd211e364
 PLATFORM_VERSION = 0.1
 DSC_SPECIFICATION = 0x0001001B
 OUTPUT_DIRECTORY = Build/KotlFirmware
 SUPPORTED_ARCHITECTURES = ALPHA64
 BUILD_TARGETS = DEBUG|RELEASE
 SKUID_IDENTIFIER = DEFAULT
[LibraryClasses]
 UefiRuntimeServicesTableLib|MdePkg/Library/UefiRuntimeServicesTableLib/UefiRuntimeServicesTableLib.inf
 TimerLib|KotlPkg/Library/AlphaTimerLib/AlphaTimerLib.inf
 DebugPrintErrorLevelLib|MdePkg/Library/BaseDebugPrintErrorLevelLib/BaseDebugPrintErrorLevelLib.inf
 SafeIntLib|MdePkg/Library/BaseSafeIntLib/BaseSafeIntLib.inf
 BaseLib|MdePkg/Library/BaseLib/BaseLib.inf
 BaseMemoryLib|MdePkg/Library/BaseMemoryLib/BaseMemoryLib.inf
 PcdLib|MdePkg/Library/BasePcdLibNull/BasePcdLibNull.inf
 DebugLib|KotlPkg/Library/AlphaDebugLib/AlphaDebugLib.inf
 PrintLib|MdePkg/Library/BasePrintLib/BasePrintLib.inf
 CacheMaintenanceLib|KotlPkg/Library/AlphaCacheLib/AlphaCacheLib.inf
 PerformanceLib|MdePkg/Library/BasePerformanceLibNull/BasePerformanceLibNull.inf
 HobLib|MdePkg/Library/DxeCoreHobLib/DxeCoreHobLib.inf
 UefiLib|MdePkg/Library/UefiLib/UefiLib.inf
 DxeCoreEntryPoint|MdePkg/Library/DxeCoreEntryPoint/DxeCoreEntryPoint.inf
 StackCheckLib|MdePkg/Library/StackCheckLibNull/StackCheckLibNull.inf
 PeCoffLib|MdePkg/Library/BasePeCoffLib/BasePeCoffLib.inf
 PeCoffGetEntryPointLib|MdePkg/Library/BasePeCoffGetEntryPointLib/BasePeCoffGetEntryPointLib.inf
 PeCoffExtraActionLib|MdePkg/Library/BasePeCoffExtraActionLibNull/BasePeCoffExtraActionLibNull.inf
 ExtractGuidedSectionLib|MdePkg/Library/DxeExtractGuidedSectionLib/DxeExtractGuidedSectionLib.inf
 MemoryAllocationLib|MdeModulePkg/Library/DxeCoreMemoryAllocationLib/DxeCoreMemoryAllocationLib.inf
 UefiBootServicesTableLib|MdePkg/Library/UefiBootServicesTableLib/UefiBootServicesTableLib.inf
 DevicePathLib|MdePkg/Library/UefiDevicePathLib/UefiDevicePathLib.inf
 ReportStatusCodeLib|MdePkg/Library/BaseReportStatusCodeLibNull/BaseReportStatusCodeLibNull.inf
 DxeServicesLib|MdePkg/Library/DxeServicesLib/DxeServicesLib.inf
 DxeServicesTableLib|MdePkg/Library/DxeServicesTableLib/DxeServicesTableLib.inf
 DebugAgentLib|MdeModulePkg/Library/DebugAgentLibNull/DebugAgentLibNull.inf
 CpuExceptionHandlerLib|KotlPkg/Library/AlphaExceptionLib/AlphaExceptionLib.inf
 ImagePropertiesRecordLib|MdeModulePkg/Library/ImagePropertiesRecordLib/ImagePropertiesRecordLib.inf
 OrderedCollectionLib|MdePkg/Library/BaseOrderedCollectionRedBlackTreeLib/BaseOrderedCollectionRedBlackTreeLib.inf
 UefiDecompressLib|MdePkg/Library/BaseUefiDecompressLib/BaseUefiDecompressLib.inf
[Components.ALPHA64]
 MdeModulePkg/Core/Dxe/DxeMain.inf
 KotlPkg/Sec/Sec.inf
 KotlPkg/PlatformDxe/PlatformDxe.inf
 MdeModulePkg/Core/RuntimeDxe/RuntimeDxe.inf
 MdeModulePkg/Universal/Metronome/Metronome.inf
 MdeModulePkg/Universal/WatchdogTimerDxe/WatchdogTimer.inf
 MdeModulePkg/Universal/MonotonicCounterRuntimeDxe/MonotonicCounterRuntimeDxe.inf
[LibraryClasses.common.DXE_DRIVER,LibraryClasses.common.DXE_RUNTIME_DRIVER]
 HobLib|MdePkg/Library/DxeHobLib/DxeHobLib.inf
 MemoryAllocationLib|MdePkg/Library/UefiMemoryAllocationLib/UefiMemoryAllocationLib.inf
 UefiDriverEntryPoint|MdePkg/Library/UefiDriverEntryPoint/UefiDriverEntryPoint.inf

 LegacyPlatformLib|KotlPkg/Library/LegacyPlatformLib/LegacyPlatformLib.inf
 UefiRuntimeLib|MdePkg/Library/UefiRuntimeLib/UefiRuntimeLib.inf
[PcdsFixedAtBuild]
 # The current native mapping is coarse RWX; do not advertise page protection
 # which the CPU driver cannot enforce at EFI's 4 KiB allocation granularity.
 gEfiMdeModulePkgTokenSpaceGuid.PcdImageProtectionPolicy|0
 gEfiMdeModulePkgTokenSpaceGuid.PcdDxeNxMemoryProtectionPolicy|0
