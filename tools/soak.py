#!/usr/bin/env python3
"""Reliability test over the serial console: many resets, then a stress run, ^C and reboot."""
import os, serial, time, sys, statistics
P = b'esp32s3:'
s = serial.Serial(None, 115200, timeout=.01); s.port = os.environ.get('PORT', '/dev/ttyACM0'); s.dtr = False; s.rts = False; s.open()
def until(t, tmo):
    b = b''; e = time.time() + tmo
    while time.time() < e:
        b += s.read(4096)
        if t in b: return b
    return None
def reset():
    s.rts = True; time.sleep(.05); s.reset_input_buffer(); s.rts = False; t = time.perf_counter()
    b = until(P, 3); return time.perf_counter() - t if b else None
def cmd(c, tmo=5):
    s.reset_input_buffer(); s.write(b'echo B$((0+1)); ' + c.encode() + b'; echo E$((1+1))\n'); b = until(b'E2\r\n', tmo)
    return 'TIMEOUT' if b is None else b.decode('latin1').split('B1\r\n', 1)[-1].split('E2\r\n')[0].replace('\r', '').strip()
n = int(sys.argv[1]) if len(sys.argv) > 1 else 30
r = [reset() for _ in range(n)]; ok = [x for x in r if x]
print('resets: %d/%d reached a shell, min %.0f median %.0f max %.0f ms' % (len(ok), n, min(ok)*1e3, statistics.median(ok)*1e3, max(ok)*1e3))
print('free before:', cmd('free | sed -n 2p'))
t = time.time(); print('500 launches:', cmd('i=0; f=0; while [ $i -lt 500 ]; do /bin/true || f=$((f+1)); i=$((i+1)); done; echo failures $f', 40), '%.1f s' % (time.time() - t))
print('file check x10:', cmd('dd if=/dev/urandom of=/tmp/a bs=1k count=1024 2>/dev/null; m=$(md5sum < /tmp/a); b=0; for i in 1 2 3 4 5 6 7 8 9 10; do cp /tmp/a /tmp/b; [ "$m" = "$(md5sum < /tmp/b)" ] || b=$((b+1)); done; rm /tmp/a /tmp/b; echo mismatches $b', 40))
print('threads x50:', cmd('i=0; while [ $i -lt 50 ]; do hello-esp; i=$((i+1)); done | sort | uniq -c', 20))
print('pipes/jobs:', cmd('(sleep 1; echo bg) & seq 1 2000 | sort -rn | head -1; wait', 10))
s.write(b'sleep 100\n'); time.sleep(.5); s.write(b'\x03'); print('ctrl-C returns to shell:', until(P, 2) is not None)
print('free after:', cmd('free | sed -n 2p')); print('kernel errors:', cmd('dmesg | grep -icE "bug|oops|warn|segfault"'))
s.reset_input_buffer(); s.write(b'reboot\n'); print('reboot command:', 'back at shell' if until(b'ESP-ROM', 8) and until(P, 4) else 'FAILED')
