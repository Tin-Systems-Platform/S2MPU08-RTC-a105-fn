## @file
#  Minimal standalone EDK2 build description for S2MPU08RtcLib.
#
#  This build compiles the library but does not select it into the A10 firmware.
#  Hardware access remains disabled in S2MPU08RtcTransport.c.
#
#  SPDX-License-Identifier: BSD-2-Clause
##

[Defines]
  PLATFORM_NAME                  = S2MPU08RtcPkg
  PLATFORM_GUID                  = 3d00a105-f00d-4c08-8b84-0a105f00a001
  PLATFORM_VERSION               = 0.1
  DSC_SPECIFICATION              = 0x0001001B
  OUTPUT_DIRECTORY               = Build/$(PLATFORM_NAME)
  SUPPORTED_ARCHITECTURES        = AARCH64
  BUILD_TARGETS                  = DEBUG|RELEASE
  SKUID_IDENTIFIER               = DEFAULT

[LibraryClasses]
  BaseLib|MdePkg/Library/BaseLib/BaseLib.inf
  DebugLib|MdePkg/Library/BaseDebugLibNull/BaseDebugLibNull.inf
  TimerLib|ArmPkg/Library/ArmArchTimerLib/ArmArchTimerLib.inf
  TimeBaseLib|EmbeddedPkg/Library/TimeBaseLib/TimeBaseLib.inf

[Components]
  S2MPU08-RTC-a105-fn/S2MPU08RtcLib.inf
