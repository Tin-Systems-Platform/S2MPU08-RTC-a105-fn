/** @file
  Hardware-independent S2MPU08 RTC counter codec.

  Register byte order and field semantics follow the Samsung A10 downstream
  rtc-s2mpu08 driver. This module does not access the PMIC.

  SPDX-License-Identifier: BSD-2-Clause
**/

#include <Uefi.h>

#include <Library/BaseMemoryLib.h>
#include <Library/TimeBaseLib.h>

#include "S2MPU08RtcCodec.h"

#define RTC_SECONDS_MASK  0x7F
#define RTC_MINUTES_MASK  0x7F
#define RTC_HOURS_MASK    0x1F
#define RTC_WEEKDAY_MASK  0x7F
#define RTC_DAY_MASK      0x1F
#define RTC_MONTH_MASK    0x0F
#define RTC_YEAR_MASK     0x7F
#define RTC_HOUR_PM_MASK  0x40

EFI_STATUS
S2mpu08RtcDecodeTime (
  IN CONST UINT8  Data[S2MPU08_RTC_TIME_REGISTER_COUNT],
  OUT EFI_TIME    *Time
  )
{
  EFI_TIME  UtcTime;
  UINTN     EpochSeconds;
  UINT8     Weekday;

  if ((Data == NULL) || (Time == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  Weekday = Data[3] & RTC_WEEKDAY_MASK;
  if ((Weekday == 0) || ((Weekday & (Weekday - 1)) != 0)) {
    return EFI_DEVICE_ERROR;
  }

  ZeroMem (&UtcTime, sizeof (UtcTime));
  UtcTime.Year   = (UINT16)(2000 + (Data[6] & RTC_YEAR_MASK));
  UtcTime.Month  = Data[5] & RTC_MONTH_MASK;
  UtcTime.Day    = Data[4] & RTC_DAY_MASK;
  UtcTime.Hour   = Data[2] & RTC_HOURS_MASK;
  UtcTime.Minute = Data[1] & RTC_MINUTES_MASK;
  UtcTime.Second = Data[0] & RTC_SECONDS_MASK;
  UtcTime.TimeZone = EFI_UNSPECIFIED_TIMEZONE;

  if (!IsTimeValid (&UtcTime)) {
    return EFI_DEVICE_ERROR;
  }

  EpochSeconds = EfiTimeToEpoch (&UtcTime);
  if (Time->TimeZone != EFI_UNSPECIFIED_TIMEZONE) {
    if (Time->TimeZone < 0) {
      EpochSeconds -= (UINTN)(-(INT32)Time->TimeZone) * SEC_PER_MIN;
    } else {
      EpochSeconds += (UINTN)Time->TimeZone * SEC_PER_MIN;
    }
  } else if ((Time->Daylight & EFI_TIME_IN_DAYLIGHT) != 0) {
    EpochSeconds += SEC_PER_HOUR;
  }

  // EpochToEfiTime changes only calendar fields, preserving timezone/daylight
  // settings supplied by RealTimeClockRuntimeDxe.
  EpochToEfiTime (EpochSeconds, Time);
  Time->Pad1 = 0;
  Time->Pad2 = 0;

  return EFI_SUCCESS;
}

EFI_STATUS
S2mpu08RtcEncodeTime (
  IN CONST EFI_TIME  *Time,
  OUT UINT8          Data[S2MPU08_RTC_TIME_REGISTER_COUNT]
  )
{
  EFI_TIME  UtcTime;
  UINTN     EpochSeconds;
  UINTN     DayOfWeek;

  if ((Time == NULL) || (Data == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  if (!IsTimeValid ((EFI_TIME *)Time)) {
    return EFI_INVALID_PARAMETER;
  }

  CopyMem (&UtcTime, Time, sizeof (UtcTime));
  EpochSeconds = EfiTimeToEpoch (&UtcTime);
  if (Time->TimeZone != EFI_UNSPECIFIED_TIMEZONE) {
    if (Time->TimeZone < 0) {
      EpochSeconds += (UINTN)(-(INT32)Time->TimeZone) * SEC_PER_MIN;
    } else {
      UINTN  Offset;

      Offset = (UINTN)Time->TimeZone * SEC_PER_MIN;
      if (EpochSeconds < Offset) {
        return EFI_UNSUPPORTED;
      }

      EpochSeconds -= Offset;
    }
  } else if ((Time->Daylight & EFI_TIME_IN_DAYLIGHT) != 0) {
    if (EpochSeconds < SEC_PER_HOUR) {
      return EFI_UNSUPPORTED;
    }

    EpochSeconds -= SEC_PER_HOUR;
  }

  ZeroMem (&UtcTime, sizeof (UtcTime));
  EpochToEfiTime (EpochSeconds, &UtcTime);

  // The S2MPU08 year counter is seven bits with the epoch fixed at 2000.
  if ((UtcTime.Year < 2000) || (UtcTime.Year > 2127)) {
    return EFI_UNSUPPORTED;
  }

  DayOfWeek = EfiTimeToWday (&UtcTime);
  if (DayOfWeek > 6) {
    return EFI_INVALID_PARAMETER;
  }

  Data[0] = UtcTime.Second;
  Data[1] = UtcTime.Minute;
  Data[2] = UtcTime.Hour;
  if (UtcTime.Hour >= 12) {
    Data[2] |= RTC_HOUR_PM_MASK;
  }

  Data[3] = (UINT8)(1U << DayOfWeek);
  Data[4] = UtcTime.Day;
  Data[5] = UtcTime.Month;
  Data[6] = (UINT8)(UtcTime.Year - 2000);

  // The Samsung driver leaves the sub-second register unused. EFI nanoseconds
  // are intentionally rounded down to the PMIC's whole-second counter.
  return EFI_SUCCESS;
}
