# Building and flashing

Developed on Ubuntu 22.04, x86-64, with 4 CPU cores and 8 GB RAM.

**What has been checked:** on 1 January 2027, a fresh clone was set up and the loader, kernel and root file system were built from it on
that machine. The results match the build that [was tested on the board](testing.md), apart from build times, version strings and
directory permissions. **Not checked:** building the cross compiler with the published `docker/toolchain.sh` (an existing build of it
was reused), a different computer, and flashing the images made from the fresh clone. If a step fails, please report it.

Besides Docker you need `git curl patch make gcc flex bison bc
python3-venv` and zlib headers on the host. Your user needs access to the serial port (group `dialout`).

Set `PORT` if your board is not `/dev/ttyACM0`, for example `PORT=/dev/ttyUSB0 ./flash.sh kernel`.

## 1. Back up your board

Flashing overwrites the firmware your board came with. Save it first, after `tools/setup-sources.sh` has installed `esptool`:

```sh
mkdir -p backup
tools/venv/bin/esptool --chip esp32s3 -p /dev/ttyACM0 read-flash 0 0x1000000 backup/factory-16MB.bin
sha256sum backup/factory-16MB.bin > backup/SHA256
```

Keep that file to yourself. It is the vendor's software, and can contain Wi-Fi passwords and device keys. Git ignores `backup/`.

To restore it: `tools/venv/bin/esptool --chip esp32s3 -p /dev/ttyACM0 write-flash 0x0 backup/factory-16MB.bin`

## 2. Sources

`tools/setup-sources.sh` fetches everything at pinned commits or checksums into `src/` and `dl/`, applies `patches/`, and installs
Espressif's compiler under `tools/espressif/`. It can be run again after a network failure.

## 3. Compilers

Two are needed: Espressif's bare-metal compiler for the loader and kernel (installed above), and a Linux one for programs, which
`docker/toolchain.sh` builds with crosstool-NG and uClibc-ng. The container must see the project at the same path as the host:

```sh
docker build -t esp-linux-build --build-arg UID=$(id -u) --build-arg GID=$(id -g) docker
docker run --rm -v $PWD:$PWD esp-linux-build $PWD/docker/toolchain.sh
```

## 4. Kernel, root file system, loader

```sh
./build-kernel.sh esp32s3_crazy_defconfig && ./build-kernel.sh                     # J=8 for more parallel jobs
docker run --rm -v $PWD:$PWD esp-linux-build $PWD/docker/rootfs.sh
loader/build.sh
```

Files in `rootfs/overlay/` are copied into the root file system. Use `./build-kernel.sh menuconfig` to change kernel options.

## 5. Flash

Close any serial terminal first. Any subset of the parts can be written: `./flash.sh loader kernel rootfs`

The data area is not touched. On a board that had other firmware, erase it once, or JFFS2 will find foreign data there. The same
command deletes all files you stored:

```sh
tools/venv/bin/esptool --chip esp32s3 -p /dev/ttyACM0 erase-region 0x800000 0x800000
```

## Your own C programs

Inside the container (`docker run --rm -it -v $PWD:$PWD -w $PWD esp-linux-build bash`):

```sh
export XTENSA_GNU_CONFIG=$PWD/src/dynconfig-orig/esp32s3.so
toolchain/xtensa-esp32s3-linux-uclibcfdpic/bin/xtensa-esp32s3-linux-uclibcfdpic-gcc -Os -static -pthread -s \
  -Wl,-z,stack-size=32768 -Wl,-z,separate-code -Wl,-T,rootfs/fdpic-xip.ld examples/hello.c -o rootfs/overlay/bin/hello
```

Keep the linker script: without it each launch is far slower. The stack does not grow, so choose its size. Use `vfork()` or
`posix_spawn()`, not `fork()`.

## Radio firmware (unfinished)

`tools/radio-setup.sh` and `tools/radio-build.sh` build the Wi-Fi firmware for the second core. **The result is not usable
yet**: nothing loads it and the kernel has no driver for it. They need an extra source tree:

```sh
git clone -b ipc-5.1.1 https://github.com/jcmvbkbc/esp-hosted src/esp-hosted     # tested at e2f19eda
```
