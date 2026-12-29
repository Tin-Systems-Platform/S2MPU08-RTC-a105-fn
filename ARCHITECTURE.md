# Architecture and ownership

## Layering

```text
EmbeddedPkg RealTimeClockRuntimeDxe
                 |
          RealTimeClockLib
                 |
         S2MPU08RtcLib.c
          /            \
  S2MPU08RtcCodec   S2MPU08RtcTransport
                         |
             not implemented (returns EFI_UNSUPPORTED)
```

`S2MPU08RtcLib.c` implements EDK II's `RealTimeClockLib` interface. The codec
converts between `EFI_TIME` and the seven RTC counter bytes. The transport is
the only intended layer for eventual hardware access.

The codec follows EDK II's runtime RTC convention: `RealTimeClockRuntimeDxe`
stores EFI timezone/daylight settings and passes them to the library; the RTC
counter is treated as UTC. Nanoseconds round down to whole seconds because the
Samsung RTC driver does not use subsecond data. Counter years outside
2000–2127 return `EFI_UNSUPPORTED` from the codec.

## Current behavior

- `LibGetTime` asks the transport for seven bytes. If the current stub
  returns `EFI_UNSUPPORTED`, the library serves a volatile software clock
  anchored to the firmware build epoch and ARM performance counter.
- `LibSetTime` validates EFI time and encodes the bytes, then calls the
  transport. If the transport returns `EFI_UNSUPPORTED`, it sets the
  software clock in memory. That setting is lost at reset.
- Wakeup/alarm calls return `EFI_UNSUPPORTED` after required-pointer checks.
- Initialization performs no controller or PMIC setup.
- The Tinos-mobile root build selects this library through a temporary
  platform patch. No hardware transport or on-device RTC test is present.

The software fallback exists so an unavailable RTC transport does not make
UEFI time callers fail. It does not read or write PMIC registers, does not
survive reset, and is only as accurate as the ARM performance counter after
using the firmware build timestamp as its starting epoch.

## Preferred transport direction: ACPM

The device-specific downstream A10 kernel selects ACPM for S2MPU08 access.
Its MFD helpers send logical PMIC device/register operations through ACPM IPC;
the APM then performs SPEEDY transfers. This is the preferred direction for a
future implementation because it matches the observed Linux path and avoids
duplicating the SPEEDY controller driver.

This package does not implement ACPM. A correct client would need verified
live IPC and shared-SRAM resources, the actual ACPM framework/channel ABI,
current channel indices and sequencing, bounded response handling, and
serialization with all other clients. It must attach to running ACPM state;
it must not restart APM, clear channel state, or assume zeroed queue indices.

## Boot Services and `ExitBootServices()`

Boot Services ACPM access may be possible as a single-owner request/response
client before Linux starts, but only after its queue attachment and channel
protocol are verified. Linux has no ACPM IRQ consumer before its driver starts;
APM remains an active separate participant. EDK II currently does not capture
the incoming FDT handoff or expose ACPM resources to this library.

`ExitBootServices()` does not itself reset APM or erase shared SRAM. It changes
the EDK II service/memory ownership context. Linux later uses ACPM on the
observed device, but this does not establish that UEFI runtime requests can
coexist with Linux.

`RealTimeClockRuntimeDxe` is a DXE runtime driver and continues to call its
selected library after handoff. Runtime use would require runtime-resident
code/data, runtime-valid MMIO and SRAM mappings, and correct virtual-address
handling. Linux's ACPM driver also owns channel 2's AP-side ring/response path
and runs PMIC clients. There is no shared UEFI/Linux mutex or response
dispatch contract here. ACPM runtime access must remain unimplemented until
that contract is established.

A boot-services-only diagnostic is a possible intermediate milestone, but it
must be a separate UEFI app or Boot Services DXE probe, not the platform's
`RealTimeClockLib` implementation. It should attach to existing ACPM state,
complete one verified RTC snapshot, leave no in-flight messages, then stop
before Linux starts. The RTC snapshot uses an UPDATE latch strobe, so it
includes a PMIC register write. Such a probe is not part of this repository's
current implementation.

## Direct SPEEDY alternative

Direct SPEEDY would need a new Exynos controller implementation, verified
clock/controller/batcher resources and an ownership contract. The Samsung
kernel driver resets the controller and manages batcher/semaphore state;
Linux uses the same controller for PMIC and other peripherals. An independent
UEFI runtime owner could conflict with Linux. Direct SPEEDY is not a safe
fallback for unresolved ACPM runtime ownership.

## Platform integration gate

`S2MPU08RtcLib.dsc.inc` shows the future `RealTimeClockLib` mapping. Do not add
that mapping to the Galaxy A10 platform DSC until all of these are true:

1. A transport is implemented against exact SM-A105FN resources and verified
   ACPM/SPEEDY protocol state.
2. Requests are serialized and leave clean queue/controller state for Linux.
3. Runtime ownership and virtual-address handling are specified if EFI
   runtime calls are claimed.
4. Hardware read/write behavior, failure handling and retention are validated
   on the target board.
5. Any remaining unsupported service, including wakeup, is explicitly
   represented and documented.
