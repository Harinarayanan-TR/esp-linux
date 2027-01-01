# Licensing

This is an engineer's summary, not legal advice.

Unless stated otherwise below, this project is licensed under GPL-2.0-only (see `LICENSE`). The boot loader in `loader/` is licensed under Apache-2.0 (see `loader/LICENSE`).

| Part | Licence | Why |
|---|---|---|
| `patches/linux/` | GPL-2.0 (see the SPDX line in each file) | derived from the Linux kernel. Files without an SPDX line fall under the kernel's default, GPL-2.0-only |
| Xtensa core headers inside patch 0001 (`variants/*/core.h`, `tie*.h`) | MIT-style | copyright Tensilica and Cadence; their notices are kept |
| `patches/busybox/` | GPL-2.0 | changes to BusyBox, taken unmodified from Buildroot |
| `rootfs/busybox.config` | GPL-2.0 | generated from BusyBox's configuration files |
| `rootfs/fdpic-xip.ld` | FSF all-permissive | modified binutils linker script; its notice is kept |
| `loader/`, `tools/camprobe/` | Apache-2.0 | linked with ESP-IDF, which is Apache-2.0 |
| `docker/`, `tools/` (except `tools/camprobe/`), `examples/`, `docs/`, `rootfs/overlay/`, top-level scripts | GPL-2.0-only | the project's main licence |

Fetched during the build, not part of this repository:

| Source | Licence |
|---|---|
| Linux | GPL-2.0-only, with the system call exception: programs running on it may have any licence |
| BusyBox | GPL-2.0-only |
| uClibc-ng | LGPL-2.1 |
| ESP-IDF | Apache-2.0, with some components under other licences |
| cramfs-tools | GPL-2.0 |
| xtensa-dynconfig | GPL-3.0 (build tool only, not in the images) |
| crosstool-NG, GCC, binutils | GPL, with GCC's runtime library exception (build tools) |
| esp-hosted, only for the unfinished radio firmware | host driver GPL-2.0, firmware Apache-2.0, plus Espressif's binary libraries |

Licence texts: [GPL-2.0](../LICENSES/GPL-2.0.txt), [Apache-2.0](../LICENSES/Apache-2.0.txt).

## The loader and the kernel are separate programs

Apache-2.0 code cannot be linked into a GPL-2.0-only program. Here it is not: the loader is complete in itself, and starts the kernel
by jumping to it, as any boot loader does. The loader should therefore not be put under GPL-2.0-only, and no ESP-IDF code may be
copied into the kernel.

## If you distribute built images or boards

This repository contains source only. Whoever passes on a binary takes on more duties:

- **Linux and BusyBox (GPL-2.0):** provide the complete corresponding source, including patches, configuration and build scripts.
- **uClibc-ng (LGPL-2.1), linked statically:** also make it possible to relink the programs with a changed library.
- **ESP-IDF (Apache-2.0):** include the licence and its notices.
- **Espressif's radio firmware:** contains binary-only libraries under Espressif's own terms. It is not part of this repository. Read
  them before distributing it.
- **Vendor firmware backups:** not yours to distribute.
