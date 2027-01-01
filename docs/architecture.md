# Architecture

## Boot sequence

1. **ROM** loads the boot loader from flash offset 0 into internal SRAM.
2. **`loader/`** replaces ESP-IDF's second-stage boot loader. It sets the clocks (240 MHz), starts and tunes the octal PSRAM, maps
   flash and PSRAM through the cache MMU, turns on the noise source for the random number generator and jumps to the kernel.
   There is no FreeRTOS and no ESP-IDF application: `loader/main/stub.c` exists only because the build system wants one.
3. **Linux** copies its hot functions and data to internal SRAM and runs everything else in place from flash.
4. **BusyBox init** mounts the file systems with a single `mount -a` and starts the shell.

## Flash layout (16 MB)

| Offset | Size | Content |
|---|---|---|
| `0x000000` | 64 KB | boot loader |
| `0x010000` | 4032 KB | kernel (`xipImage`, 1.7 MB used) |
| `0x400000` | 4 MB | root file system (cramfs with XIP, 2.0 MB used) |
| `0x800000` | 8 MB | data (JFFS2) |

There is no partition table. The layout is defined in `esp32s3-crazy.dts`, `flash.sh` and `linuxboot.c`.

## Address map

The same external memory is visible twice, 0x06000000 apart:

| Data bus | Instruction bus | Memory |
|---|---|---|
| `0x3c000000` | `0x42000000` | flash, 16 MB |
| `0x3d800000` | `0x43800000` | PSRAM, 8 MB: all of Linux's RAM |
| `0x3fcbe000` | | internal SRAM: kernel data |
| | `0x4037c000` | internal SRAM: exception vectors, hot functions from `0x4037d000` |

The instruction bus only supports 32-bit loads. Byte and halfword loads trap and are emulated in software, which is very slow.
Much of the design follows from that: constants must be reached through the data bus.

## Kernel patches

`patches/linux/` applies to an unmodified `linux-7.4.tar.xz`, in order.

| Patch | What it does |
|---|---|
| 0001 | Max Filippov's ESP32/ESP32-S3 port, carried from 6.16 to 7.4 without its Wi-Fi driver, plus the minimal board |
| 0002 | Links read-only data to its data bus address, so that reading constants no longer traps |
| 0003 | Runs the functions that matter most during boot from internal SRAM. The list comes from a profile, see [testing](testing.md#profiling) |
| 0004 | Keeps kernel data in internal SRAM |
| 0005 | Seeds the kernel's random number generator from the hardware one, so that boot does not wait for entropy |
| 0006 | Enables TCP/IP and epoll in the board configuration |
| 0007 | Lets two direct mappings start at the same address, as ELF segments sharing a file page do. This was a `BUG()` |
| 0008 | Flash driver for the chip the kernel is running from, JFFS2, and cache maintenance for code loaded into PSRAM |

### Writing to the flash the kernel runs from (0008)

Flash cannot be read while it programs or erases, so no code may be fetched from it then. The function that waits for the chip
lives in internal SRAM, calls nothing, and runs with interrupts off. Erases are suspended every 4 ms to let the system run.
Before erasing a block, the driver destroys the JFFS2 summary marker at its end: an interrupted erase could otherwise leave a
valid-looking summary that describes data which is gone.

## Programs

Programs are FDPIC ELF files, position-independent without an MMU. `rootfs/fdpic-xip.ld` puts constants in their own segment,
outside of the code, for the bus reason above. BusyBox is static, as that also makes each launch faster.
