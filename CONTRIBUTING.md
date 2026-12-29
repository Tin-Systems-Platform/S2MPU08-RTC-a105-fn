# Contributing

Contributions should preserve the distinction between source-confirmed facts,
device observations, and assumptions. Do not add register addresses, PMIC
variants, clock/reset details, or transport behavior unless a source for the
exact SM-A105FN board/revision supports them.

## Code and build changes

- Keep hardware access in `S2MPU08RtcTransport.c` or a separately reviewed
  transport module. Keep date/time conversion independent of controller I/O.
- Preserve the fail-closed behavior until an exact transport and ownership
  contract have been verified.
- Do not add generated EDK II output, firmware images, device dumps, private
  paths, credentials, or personal data.
- Build with the documented command and state exactly what the build proves.
- Do not claim on-device behavior from a compile-only build.

## Hardware changes

- Cite the source file/revision or device observation for every hardware
  assumption.
- Document whether access uses ACPM or direct SPEEDY, how channel/controller
  ownership is serialized, and what happens at `ExitBootServices()`.
- Keep unverified PMIC writes out of the implementation. The RTC snapshot
  latch is a write and must be treated as such.
- Record unsupported services explicitly, including wakeup/alarm support.

## Review checklist

- Does the package still build as a standalone EDK II package?
- Are time conversion and EDK II runtime semantics preserved?
- Are error paths bounded and safe?
- Are the target board, source evidence, and remaining assumptions clear?
- Does the change leave platform library selection unchanged unless runtime
  ownership and hardware behavior are established?
