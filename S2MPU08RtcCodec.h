/** @file
  Hardware-independent S2MPU08 RTC counter codec.

  SPDX-License-Identifier: BSD-2-Clause
**/

#ifndef S2MPU08_RTC_CODEC_H_
#define S2MPU08_RTC_CODEC_H_

#include <Uefi.h>

#define S2MPU08_RTC_TIME_REGISTER_COUNT  7

EFI_STATUS
S2mpu08RtcDecodeTime (
  IN CONST UINT8  Data[S2MPU08_RTC_TIME_REGISTER_COUNT],
  OUT EFI_TIME    *Time
  );

EFI_STATUS
S2mpu08RtcEncodeTime (
  IN CONST EFI_TIME  *Time,
  OUT UINT8          Data[S2MPU08_RTC_TIME_REGISTER_COUNT]
  );

#endif
