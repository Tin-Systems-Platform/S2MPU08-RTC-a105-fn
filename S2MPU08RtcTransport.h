/** @file
  Private interface between EFI RTC services and the PMIC transport.

  SPDX-License-Identifier: BSD-2-Clause
**/

#ifndef S2MPU08_RTC_TRANSPORT_H_
#define S2MPU08_RTC_TRANSPORT_H_

#include <Uefi.h>

EFI_STATUS
S2mpu08RtcReadRegisters (
  OUT UINT8                   Data[7],
  OUT EFI_TIME_CAPABILITIES   *Capabilities OPTIONAL
  );

EFI_STATUS
S2mpu08RtcWriteRegisters (
  IN CONST UINT8  Data[7]
  );

#endif
