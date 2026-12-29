# Galaxy A10 SM-A105FN S2MPU08 RTC for EDK II

This repository contains an EDK II `RealTimeClockLib` package and a
hardware-independent codec for the RTC counter used by the S2MPU08 PMIC
driver family.

**The hardware transport is not implemented.** The current transport stub
returns `EFI_UNSUPPORTED` and performs no MMIO, ACPM request, SPEEDY transfer,
PMIC register access, or PMIC write. This package has not been selected by the
Galaxy A10 platform configuration and has not been tested on-device.

## Project status

Implemented:

- EDK II `RealTimeClockLib` entry points and package metadata.
- Encoding and decoding for the seven RTC counter bytes described by
  Samsung's A10 downstream kernel source.
- EFI timezone/daylight conversion using the settings supplied by
  `RealTimeClockRuntimeDxe`.
- A fail-closed transport boundary.

Not implemented or validated:

- ACPM IPC or direct Exynos SPEEDY communication.
- Hardware-backed `GetTime` or `SetTime`.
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

The EDK II Galaxy A10 platform continues to select
`EmbeddedPkg/Library/VirtualRealTimeClockLib`. The optional mapping in
`S2MPU08RtcLib.dsc.inc` is a reference for a future integration. Do not select
this library until a transport and its OS/runtime ownership contract have
been established and validated.
