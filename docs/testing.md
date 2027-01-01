# Testing and measurements

## Results

Measured on 1 January 2027 on a single N16R8 board, kernel build #26. They say nothing about other boards, temperatures or
long-term use.

| Test | Result |
|---|---|
| Reset to shell prompt, 10 runs | median 210 ms (210 to 211 ms) |
| Reset to shell prompt, 20 runs (`soak.py`) | 20 of 20 booted, 214 to 216 ms |
| 500 program launches from a shell loop | 0 failures, 5.5 s |
| 1 MB copied and checksummed, 10 times | 0 mismatches |
| 50 runs of the thread and epoll program | 50 correct |
| File operations on JFFS2, before and after a reset | 13 of 13 correct |
| 10 resets at random moments while writing files | 10 of 10 booted, older files intact, slowest boot 224 ms |
| Kernel errors logged during the above | none |
| Free memory after boot | 6.2 MB of 8 MB |

Boot time is measured on the host, from releasing the reset line to receiving the prompt. It includes the ROM and the USB serial
bridge. The two scripts hold reset for different times, hence the 4 ms between them.

Not tested: sudden loss of power (a reset is gentler), flash wear, weeks of uptime, other boards.

## Repeat them

```sh
tools/bench.sh 'esp32s3:' 10                         # boot time
tools/venv/bin/python tools/soak.py 30               # reliability
tools/venv/bin/python tools/fstest.py ops            # storage; also: big, crash 20
```

Close the serial terminal first. `fstest.py` **deletes** `/root/t`, `/root/a.txt`, `/root/b`, `/root/c` and `/root/fill*`, and
overwrites `/etc/motd`. `big` fills the storage.

`tools/bootlog.py` resets the board, can type commands, and records the console with timestamps:

```sh
tools/venv/bin/python tools/bootlog.py -u 'esp32s3:' -s 'dmesg | tail -5' -o boot.txt
```

## Profiling

Build the loader with `PROFILE=<milliseconds>` defined in `linuxboot.c`, and the unused second core samples the first one's program
counter, without slowing it down. Then `tools/prof.py boot.txt` names the functions, and `tools/hotlist.py <bytes>` writes the best
ones to the kernel's `esp32-hot.lds.h`. Rebuild the kernel to use the list.

- `tools/initcalls.sh boot.txt`: slowest kernel init calls. Needs `initcall_debug` on the kernel command line.
- `tools/tune.sh`: builds, flashes and times one variant of the cache settings. It overwrites `tune.h` and the loader on the board.
- `tools/camprobe/`: finds out which camera is connected. Runs from RAM, writes nothing to flash.
