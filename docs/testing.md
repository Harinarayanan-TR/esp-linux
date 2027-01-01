# Testing and measurements

## Results

Measured on 1 January 2027 on a single N16R8 board, with a loader, kernel and root file system built from a fresh clone of this
repository. They say nothing about other boards, temperatures or long-term use.

| Test | Result |
|---|---|
| Reset to shell prompt, 10 runs, storage in normal use | median 212 ms (all within 1 ms) |
| The same with almost empty storage | median 203 ms |
| The same right after heavy writing (`big`, `crash`) | about 223 ms |
| Very first boot with erased storage: `/etc` is copied | 461 ms (one run) |
| 30 resets in a row (`soak.py`) | 30 of 30 booted, 223 to 224 ms (right after heavy writing) |
| 500 program launches from a shell loop | 0 failures, 4.5 to 5.9 s |
| 1 MB copied and checksummed, 10 times | 0 mismatches |
| 50 runs of the thread and epoll program | 50 correct |
| File operations on JFFS2, before and after a reset | 13 of 13 correct |
| 1 MB written to storage and synced | 3.3 s, data intact |
| 5 MB stored, then reset | all 5 copies intact, boot 223 ms |
| Storage filled completely | clean error, older files intact |
| 20 resets at random moments while writing files | 20 of 20 booted, older files intact, slowest boot 233 ms |
| Kernel errors logged during the above | none |
| Free memory after boot | 6.2 MB of 8 MB |

Boot time is measured on the host, from releasing the reset line to receiving the prompt. It includes the ROM and the USB serial
bridge. It grows by some milliseconds with the amount of flash JFFS2 has to look through.

Not tested: sudden loss of power (a reset is gentler), flash wear, weeks of uptime, other boards.

## Repeat them

```sh
tools/bench.sh 'esp32s3:' 10                         # boot time, 10 runs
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

A special loader lets the unused second core sample the first one's program counter, without slowing it down:

```sh
PROFILE=300 loader/build.sh && PROFILE=300 ./flash.sh loader      # first 300 ms, built in build/loader-profile
tools/venv/bin/python tools/bootlog.py -t 40 -u PROFEND -o prof.txt
tools/venv/bin/python tools/prof.py prof.txt                      # names the functions
./flash.sh loader                                                 # the normal loader again
```

`tools/hotlist.py 196608` then writes the functions that save most time per byte to the kernel's `esp32-hot.lds.h`, replacing the
list in the source tree. Rebuild the kernel to use it.

Samples are counted in 32-byte steps, so a very short function can get the samples of its neighbour, and a count stops at 65535. The
profiler uses internal SRAM from `0x3fce5000`: if `_xip_end` in `System.map` lies above that, move it in `linuxboot.c`.

- `tools/initcalls.sh boot.txt`: slowest kernel init calls. Needs `initcall_debug log_buf_len=64k` added to `bootargs` in
  `esp32s3-crazy.dts`, and the output of `dmesg` in `boot.txt`.
- `tools/tune.sh`: builds, flashes and times one variant of the cache settings. It overwrites `tune.h` and the loader on the board.
- `tools/camprobe/`: finds out which camera is connected. Runs from RAM, writes nothing to flash:
  `tools/camprobe/build.sh && tools/venv/bin/python tools/camprobe/run.py`. On the tested board no camera answered.
