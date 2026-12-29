/** @file
  EDK2 RealTimeClockLib interface for the Galaxy A10 RTC project.

  EFI time input validation is implemented here using EDK2 TimeBaseLib. The
  transport functions are intentionally separate so verified hardware access
  can be added without mixing PMIC details into the EFI service contract.

  SPDX-License-Identifier: BSD-2-Clause
**/

#include <Uefi.h>

#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/RealTimeClockLib.h>
#include <Library/TimerLib.h>
#include <Library/TimeBaseLib.h>

#include "S2MPU08RtcCodec.h"
#include "S2MPU08RtcTransport.h"

STATIC BOOLEAN  mSoftwareClockInitialized;
STATIC BOOLEAN  mTransportUnavailableReported;
STATIC UINT64   mSoftwareClockFrequency;
STATIC UINT64   mSoftwareClockCounter;
STATIC UINTN    mSoftwareClockEpoch;

STATIC
EFI_STATUS
S2mpu08RtcInitializeSoftwareClock (
  VOID
  )
{
  if (mSoftwareClockInitialized) {
    return EFI_SUCCESS;
  }

  mSoftwareClockFrequency = GetPerformanceCounterProperties (NULL, NULL);
  if (mSoftwareClockFrequency == 0) {
    return EFI_DEVICE_ERROR;
  }

  mSoftwareClockCounter = GetPerformanceCounter ();
  mSoftwareClockEpoch   = BUILD_EPOCH;
  mSoftwareClockInitialized = TRUE;
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
S2mpu08RtcGetSoftwareTime (
  IN OUT EFI_TIME              *Time,
  OUT EFI_TIME_CAPABILITIES    *Capabilities OPTIONAL
  )
{
  EFI_STATUS  Status;
  UINT64      Counter;
  UINT64      CounterDelta;
  UINT64      Remainder;
  UINTN       EpochSeconds;

  Status = S2mpu08RtcInitializeSoftwareClock ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Counter      = GetPerformanceCounter ();
  CounterDelta = Counter - mSoftwareClockCounter;
  EpochSeconds = mSoftwareClockEpoch +
                 DivU64x64Remainder (CounterDelta, mSoftwareClockFrequency, &Remainder);
  EpochToEfiTime (EpochSeconds, Time);
  Time->Nanosecond = (UINT32)(MultU64x64 (Remainder, 1000000000U) / mSoftwareClockFrequency);

  if (Capabilities != NULL) {
    Capabilities->Accuracy   = 0;
    Capabilities->Resolution = 1;
    Capabilities->SetsToZero = FALSE;
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
S2mpu08RtcSetSoftwareTime (
  IN EFI_TIME  *Time
  )
{
  EFI_STATUS  Status;
  UINTN       EpochSeconds;
  UINTN       Offset;

  Status = S2mpu08RtcInitializeSoftwareClock ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  EpochSeconds = EfiTimeToEpoch (Time);
  if (Time->TimeZone != EFI_UNSPECIFIED_TIMEZONE) {
    if (Time->TimeZone < 0) {
      EpochSeconds += (UINTN)(-(INT32)Time->TimeZone) * SEC_PER_MIN;
    } else {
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

  mSoftwareClockEpoch   = EpochSeconds;
  mSoftwareClockCounter = GetPerformanceCounter ();
  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
LibGetTime (
  OUT EFI_TIME               *Time,
  OUT EFI_TIME_CAPABILITIES  *Capabilities
  )
{
  EFI_STATUS  Status;
  UINT8       RtcData[S2MPU08_RTC_TIME_REGISTER_COUNT];

  if (Time == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Status = S2mpu08RtcReadRegisters (RtcData, Capabilities);
  if (Status == EFI_UNSUPPORTED) {
    if (!mTransportUnavailableReported) {
      DEBUG ((DEBUG_WARN, "S2MPU08 RTC: transport unavailable; using software clock\n"));
      mTransportUnavailableReported = TRUE;
    }

    return S2mpu08RtcGetSoftwareTime (Time, Capabilities);
  }

  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "S2MPU08 RTC: read failed (%r)\n", Status));
    return Status;
  }

  Status = S2mpu08RtcDecodeTime (RtcData, Time);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "S2MPU08 RTC: invalid counter registers (%r)\n", Status));
    return EFI_DEVICE_ERROR;
  }

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
LibSetTime (
  IN EFI_TIME  *Time
  )
{
  EFI_STATUS  Status;
  UINT8       RtcData[S2MPU08_RTC_TIME_REGISTER_COUNT];

  if (Time == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // Use EDK2's canonical Gregorian, range, timezone, and daylight validation
  // before the hardware backend can observe the request.
  if (!IsTimeValid (Time)) {
    return EFI_INVALID_PARAMETER;
  }

  Status = S2mpu08RtcEncodeTime (Time, RtcData);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = S2mpu08RtcWriteRegisters (RtcData);
  if (Status == EFI_UNSUPPORTED) {
    return S2mpu08RtcSetSoftwareTime (Time);
  }

  return Status;
}

EFI_STATUS
EFIAPI
LibGetWakeupTime (
  OUT BOOLEAN   *Enabled,
  OUT BOOLEAN   *Pending,
  OUT EFI_TIME  *Time
  )
{
  if ((Enabled == NULL) || (Pending == NULL) || (Time == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  // Alarm registers and interrupt wiring have not been verified for A105FN.
  return EFI_UNSUPPORTED;
}

EFI_STATUS
EFIAPI
LibSetWakeupTime (
  IN BOOLEAN   Enabled,
  IN EFI_TIME  *Time
  )
{
  if (Enabled && (Time == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  // Alarm registers and interrupt wiring have not been verified for A105FN.
  return EFI_UNSUPPORTED;
}

EFI_STATUS
EFIAPI
LibRtcInitialize (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  // No controller or PMIC initialization is safe until board details are known.
  return EFI_SUCCESS;
}
