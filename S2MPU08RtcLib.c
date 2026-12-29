/** @file
  EDK2 RealTimeClockLib interface for the Galaxy A10 RTC project.

  EFI time input validation is implemented here using EDK2 TimeBaseLib. The
  transport functions are intentionally separate so verified hardware access
  can be added without mixing PMIC details into the EFI service contract.

  SPDX-License-Identifier: BSD-2-Clause
**/

#include <Uefi.h>

#include <Library/DebugLib.h>
#include <Library/RealTimeClockLib.h>
#include <Library/TimeBaseLib.h>

#include "S2MPU08RtcCodec.h"
#include "S2MPU08RtcTransport.h"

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
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_WARN, "S2MPU08 RTC: read unavailable (%r)\n", Status));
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

  return S2mpu08RtcWriteRegisters (RtcData);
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
