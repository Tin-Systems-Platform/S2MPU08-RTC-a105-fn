# Building

## Requirements

- A Linux build environment supported by EDK II.
- An EDK II source checkout containing `MdePkg`, `EmbeddedPkg`, and compiled
  `BaseTools`.
- GCC AArch64 cross tools. The tested tool prefix is
  `aarch64-linux-gnu-`.
- The EDK II `GCC5` toolchain tag. In EDK II, `GCC5` is the toolchain tag used
  for compatible GCC versions; it does not mean GCC 5 must be installed.

The project was built against EDK II checkout revision `d46aa46c83` with the
GCC5/AARCH64 toolchain. Other EDK II revisions may require build metadata
adjustments.

## Build

Set `EDK2_ROOT` to the root of your EDK II checkout and run:

```sh
EDK2_ROOT=/path/to/edk2 ./build.sh
```

Override the cross compiler prefix when needed:

```sh
EDK2_ROOT=/path/to/edk2 \
GCC5_AARCH64_PREFIX=aarch64-linux-gnu- \
./build.sh
```

The script creates an isolated EDK II workspace under `.build/workspace/`.
Build output and generated EDK II configuration stay under `.build/`, which is
ignored by Git. To use another output workspace, set `BUILD_WORKSPACE`.

The script creates a package-name symlink inside the isolated workspace and
adds that workspace and the EDK II checkout to `PACKAGES_PATH`. This lets the
package metadata resolve from a standalone clone without relying on the
surrounding source tree. The script forwards additional arguments to EDK II's
`build` command.

## What this build verifies

The DSC compiles `S2MPU08RtcLib` for AARCH64. It does not build the complete
Galaxy A10 firmware, implement ACPM/SPEEDY communication, or test the RTC on
hardware. The transport returns
`EFI_UNSUPPORTED` for hardware reads and writes; the library uses its
volatile software fallback when the transport is unsupported.
