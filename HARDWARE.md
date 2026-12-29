# Hardware evidence and assumptions

## Device observations

The following observations were supplied from a Galaxy A10 SM-A105FN running
TWRP. They are device-specific user observations, not measurements performed
by this repository's build:

- RTC name: `s2mp-rtc`; platform driver: `s2mpu08-rtc`; registered as `rtc0`.
- Parent PMIC MFD: `s2mpu08mfd`; driver: `s2mpu08`.
- Kernel device identifier: `5-0000`.
- Compatible: `samsung,s2mpu08mfd`.
- Device-tree full path: `/speedy@11CE0000/s2mpu08mfd@00`.
- The kernel read the clock repeatedly, supplied the initial Linux system
  time, and the time advanced over an observed interval of about five
  minutes.
- Kernel logs reported `use_i2c_speedy was true`.

These observations establish the S2MPU08 MFD/RTC driver path on the observed
device. They do not identify a PMIC package suffix, die revision, board
revision, or the complete live DTB.

## Samsung source evidence

The references below are pinned to commit
[`ad10da74b6b2fcccdb2a2cfdb5d02aaa79b5a282`](https://github.com/geckyn/android_kernel_samsung_exynos7885/tree/ad10da74b6b2fcccdb2a2cfdb5d02aaa79b5a282)
of the downstream A105XX kernel repository:

- [`s2mpu08_core.c`](https://github.com/geckyn/android_kernel_samsung_exynos7885/blob/ad10da74b6b2fcccdb2a2cfdb5d02aaa79b5a282/drivers/mfd/s2mpu08_core.c)
  registers the MFD driver, parses the DT, creates logical PMIC/RTC clients,
  and enables SPEEDY client handling when `i2c-speedy-address` is present.
- [`rtc-s2mpu08.c`](https://github.com/geckyn/android_kernel_samsung_exynos7885/blob/ad10da74b6b2fcccdb2a2cfdb5d02aaa79b5a282/drivers/rtc/rtc-s2mpu08.c)
  defines the RTC read-latch, write-update, and time conversion behavior.
- [`rtc-s2mp.h`](https://github.com/geckyn/android_kernel_samsung_exynos7885/blob/ad10da74b6b2fcccdb2a2cfdb5d02aaa79b5a282/include/linux/mfd/samsung/rtc-s2mp.h)
  defines the logical RTC register offsets and bit fields.
- [`a10_defconfig`](https://github.com/geckyn/android_kernel_samsung_exynos7885/blob/ad10da74b6b2fcccdb2a2cfdb5d02aaa79b5a282/arch/arm64/configs/a10_defconfig)
  enables `RTC_DRV_S2MPU08`, `EXYNOS_SPEEDY`, and `EXYNOS_ACPM`.
- [`exynos7884B-a10_common.dtsi`](https://github.com/geckyn/android_kernel_samsung_exynos7885/blob/ad10da74b6b2fcccdb2a2cfdb5d02aaa79b5a282/arch/arm64/boot/dts/exynos/dtbo/exynos7884B-a10_common.dtsi)
  describes the A10-family S2MPU08 DT node and ACPM channel 2.

The A10-family DT source corroborates the observations, but does not prove
that every SM-A105FN board/revision has identical resources.

## RTC logical register block

This is the logical S2MPU08 RTC register interface described by the Samsung
kernel sources. Offsets are relative to the PMIC's logical RTC function, not
an ordinary I2C slave address.

| Register | Offset | Source-defined use |
| --- | ---: | --- |
| CTRL | `0x00` | Binary/24-hour mode control |
| UPDATE | `0x02` | Read/update and write/update strobes |
| MSEC | `0x04` | Defined but unused by this RTC driver |
| SEC, MIN, HOUR, WEEK, DAY, MON, YEAR | `0x05`–`0x0B` | Seven-byte time block |
| Alarm 0 | `0x0C`–`0x12` | Alarm register block |
| Alarm 1 | `0x13`–`0x19` | Alarm register block |
| OSCCTRL | `0x1A` | Oscillator control |

Source-defined counter semantics:

- Binary fields; year is seven-bit offset from 2000, representing 2000–2127.
- Weekday is one-hot, Sunday at bit 0 through Saturday at bit 6.
- Hour is 24-hour value in the low five bits; the Samsung write helper also
  sets bit 6 for PM.
- Seconds, minutes, day and month are masked to 7, 7, 5 and 4 bits.
- The downstream driver does not use subsecond data.
- Snapshot: request RUDR in UPDATE, wait 1 ms, then read seven bytes from SEC.
- Set: write seven bytes from SEC, request WUDR in UPDATE, then wait 1 ms.
- The Linux initialization path may write UPDATE/control/CAPSEL and seed a
  DT-provided initial time during reset recovery. This project does not copy
  those initialization writes.

The snapshot sequence includes a write to the PMIC UPDATE register. “Read
time” therefore does not mean that the physical bus transaction is entirely
read-only.

## Transport: SPEEDY and ACPM

Samsung SPEEDY is a proprietary one-wire serial peripheral bus. The kernel
exposes it through I2C-shaped client/adapter APIs and marks clients with
`I2C_CLIENT_SPEEDY`; that does not make conventional EDK II I2C transactions
valid for this device.

With `CONFIG_EXYNOS_ACPM`, the S2MPU08 MFD read/write helpers submit logical
PMIC device/register operations over ACPM IPC. The APM executes the SPEEDY
transaction. The A10 PMIC DT node specifies channel 2. The EDK II project has
no ACPM IPC client or direct SPEEDY driver.

The source-level Exynos 7885 DTS lists candidate ACPM resources, but this
project does not treat them as verified SM-A105FN constants. The exact live
DTB, SRAM mapping, APM boot stage, and channel state must be obtained from the
target before implementing transport access. See [ARCHITECTURE.md](ARCHITECTURE.md)
for the ownership and runtime requirements.

## Unverified capabilities

Not established for the exact target board:

- PMIC package marking, silicon stepping, and board revision.
- Complete DTB and exact ACPM IPC/SRAM resource composition.
- Whether S-Boot or an earlier stage starts the APM, and what state it passes
  to EDK II.
- ACPM availability and queue ownership during EDK II Boot Services and
  after `ExitBootServices()`.
- RTC alarm/wakeup interrupt routing and wake behavior.
- RTC accuracy, power-off retention, unset-clock behavior, or valid state
  across all SM-A105FN revisions.

No PMIC control, oscillator, WTSR/SMPL, alarm, or RTC time-setting writes are
performed by the current transport stub.
