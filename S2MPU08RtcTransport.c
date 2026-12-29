/** @file
  Unimplemented, fail-closed PMIC transport for the A105FN RTC.

  This file is the only layer that should eventually contain controller and
  S2MPU08 register access. It deliberately performs no MMIO, bus probing, or
  PMIC writes. Register codec and sequence evidence is recorded in HARDWARE.md;
  actual access still needs an EDK2 SPEEDY or ACPM transport.

  SPDX-License-Identifier: BSD-2-Clause
**/

#include <Uefi.h>

#include "S2MPU08RtcTransport.h"

EFI_STATUS
S2mpu08RtcReadRegisters (
  OUT UINT8                   Data[7],
  OUT EFI_TIME_CAPABILITIES   *Capabilities OPTIONAL
  )
{
  if (Data == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  return EFI_UNSUPPORTED;
}

EFI_STATUS
S2mpu08RtcWriteRegisters (
  IN CONST UINT8  Data[7]
  )
{
  if (Data == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  return EFI_UNSUPPORTED;
}
