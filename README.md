# esp-linux: native Linux 7.4 on an ESP32-S3

Linux compiled for the ESP32-S3's own Xtensa processor: no emulator, no virtual machine, no MMU.
The kernel and BusyBox execute in place from flash. From reset to a shell prompt takes about **210 ms**
([203 to 223 ms](docs/testing.md), depending on how full the storage is).

> [!WARNING]
> **This is a research project.** It is an experiment to see how far Linux can be pushed on a microcontroller. It is not a
> product, it is not supported, and it must not be used where a failure or a security hole matters. It was tested on **one
> board**. Flashing it replaces the firmware on your board: [back that up first](docs/building.md#1-back-up-your-board).

```
[  0.007] ESP-ROM:esp32s3-20210327
[  0.028] entry 0x403c8bac
[  0.211] esp32s3:~# cat /proc/version
Linux version 7.4.0-crazy+ (crazy@esp32s3) ...
```

## What works, and what does not

| | |
|---|---|
| Linux 7.4, one core at 240 MHz, 8 MB RAM | works |
| BusyBox 1.37 shell and tools, threads, epoll, pipes, job control | works |
| Persistent storage: 8 MB, JFFS2, in the same flash chip the kernel runs from | works, including resets during writes |
| TCP/IP inside the board (loopback) | works |
| Your own C programs (static FDPIC ELF) | works |
| **Wi-Fi and Bluetooth** | **do not work.** The radio firmware builds, but the kernel has no driver for it here |
| Camera, GPIO, SPI, USB | not enabled in this board's configuration |
| Second CPU core | not used by Linux |
| `fork()` | impossible without an MMU: use `vfork()` or `posix_spawn()` |
| Memory protection between programs | none: any program can overwrite the kernel |

## Hardware

An ESP32-S3 board with **16 MB flash and 8 MB octal PSRAM** ("N16R8") and a USB-to-serial bridge on UART0. The one tested is a
generic N16R8 camera board. Boards with other memory sizes need changes to the loader, device tree and flash layout.

## Quick start

There are no ready-made images: you build everything from source. You need Linux on x86-64, Docker and about 15 GB of disk.

```sh
git clone https://github.com/Harinarayanan-TR/esp-linux && cd esp-linux
tools/setup-sources.sh                                   # fetch pinned sources, apply the patches
docker build -t esp-linux-build --build-arg UID=$(id -u) --build-arg GID=$(id -g) docker
D="docker run --rm -v $PWD:$PWD esp-linux-build"
$D $PWD/docker/toolchain.sh                              # cross compiler: the slow part, one to two hours on 4 cores
./build-kernel.sh esp32s3_crazy_defconfig && ./build-kernel.sh
$D $PWD/docker/rootfs.sh
loader/build.sh
./flash.sh loader kernel rootfs                          # replaces the board's firmware
tools/venv/bin/pyserial-miniterm --raw /dev/ttyACM0 115200   # Ctrl+] leaves
```

[docs/building.md](docs/building.md) explains each step, the backup, and how to go back.

## Using it

| Where | What |
|---|---|
| `/root` `/home` `/etc` `/var` `/usr/local` | writable, kept in flash |
| `/tmp` | writable, in RAM, lost on reset |
| everything else | read-only system image |

- Run `sync` after saving something important, before pulling the power.
- `/root/bin` and `/usr/local/bin` are in the `PATH`. `/etc/rc.local` runs at boot if it exists and is executable.
- `/etc` is copied from the system image on the first boot only. `/etc/inittab` and `/etc/fstab` are always read from the image.

## Documentation

| | |
|---|---|
| [docs/architecture.md](docs/architecture.md) | how it boots, memory and flash layout, what each kernel patch does |
| [docs/building.md](docs/building.md) | backup, build, flash, compile your own programs, restore |
| [docs/testing.md](docs/testing.md) | measured results, how to repeat them, profiling |
| [docs/licensing.md](docs/licensing.md) | which licence covers which part |
| [CREDITS.md](CREDITS.md) | the work this stands on |
| [CONTRIBUTING.md](CONTRIBUTING.md) | rules, and how to send changes |
| [SECURITY.md](SECURITY.md) | no warranty, known weaknesses, reporting |

## Security, warranty and liability

There is no security to speak of: root has no password, everything runs as root, and there is no memory protection and no security
updates. Do not connect it to a network you do not trust.

**No warranty. No responsibility is accepted for any damage or loss, including broken boards and lost data. You use this at your own
risk.** The full text is in [SECURITY.md](SECURITY.md).

## Contributing

Please do! Results from other boards are especially useful. Changes come in **as pull requests only, never directly to `main`**, and
breaking the [rules](CONTRIBUTING.md) ends your participation in the project.

## Credits

The ESP32 port of Linux is the work of **Max Filippov** ([jcmvbkbc](https://github.com/jcmvbkbc)). This project carries it
forward to 7.4 and adds the fast boot path and writable storage. See [CREDITS.md](CREDITS.md).

## Licences

| Part | Licence |
|---|---|
| `patches/linux/` | GPL-2.0, like Linux. Xtensa core headers inside: MIT-style |
| `patches/busybox/`, `rootfs/busybox.config` | GPL-2.0, like BusyBox |
| `rootfs/fdpic-xip.ld` | FSF all-permissive |
| `loader/`, `tools/camprobe/` | Apache-2.0, see `loader/LICENSE` |
| `docker/`, `tools/` (except `tools/camprobe/`), `examples/`, `docs/`, `rootfs/overlay/`, top-level files | GPL-2.0-only, see `LICENSE` |

Sources fetched during the build keep their own licences. Details and the duties when passing on binaries:
[docs/licensing.md](docs/licensing.md).

Not affiliated with or endorsed by Espressif Systems or the Linux Foundation. Linux is a registered trademark of Linus Torvalds.
ESP32 is a trademark of Espressif Systems.
