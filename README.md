# Galaxy A10 SM-A105FN S2MPU08 RTC for EDK II

This repository contains an EDK II `RealTimeClockLib` package and a
hardware-independent codec for the RTC counter used by the S2MPU08 PMIC
driver family.

**The hardware transport is not implemented.** The current transport stub
returns `EFI_UNSUPPORTED` and performs no MMIO, ACPM request, SPEEDY transfer,
PMIC register access, or PMIC write. When the transport reports unsupported,
the EDK II library uses a volatile software clock based on the firmware build
time and ARM performance counter so callers can continue. This is not a
hardware-backed or persistent clock.

## Project status

Implemented:

- EDK II `RealTimeClockLib` entry points and package metadata.
- Encoding and decoding for the seven RTC counter bytes described by
  Samsung's A10 downstream kernel source.
- EFI timezone/daylight conversion using the settings supplied by
  `RealTimeClockRuntimeDxe`.
- A fail-closed transport boundary.
- A software clock fallback when transport access is unavailable.

Not implemented or validated:

- ACPM IPC or direct Exynos SPEEDY communication.
- Hardware-backed `GetTime` or `SetTime`.
- Persistent time setting when the transport is unavailable; software
  `SetTime` changes are volatile and last only until reset.
- Runtime access after `ExitBootServices()`.
- RTC wakeup/alarm support.
- Hardware capabilities such as accuracy, full retention, and board revision
  compatibility.

## Documentation

- [Building](BUILDING.md)
- [Hardware evidence and assumptions](HARDWARE.md)
- [Architecture and ownership](ARCHITECTURE.md)
- [Contributing](CONTRIBUTING.md)

## Current platform selection

The Tinos-mobile root build selects this library through
`patches/edk2-exynos7885/003-s2mpu08-rtc.patch`. The patch is applied only
while building the firmware and then reversed in the Exynos source checkout.
The current build therefore links this library, but uses its software
fallback until a verified hardware transport and ownership contract exist.
