#!/usr/bin/env python3
"""Reset the board and capture its console with host-side timestamps.
usage: bootlog.py [-t seconds] [-b baud] [-u stop_string] [-s 'cmd to send after stop_string'] [-o file]"""
import argparse, serial, sys, time
p = argparse.ArgumentParser()
p.add_argument('-t', type=float, default=8); p.add_argument('-b', type=int, default=115200)
p.add_argument('-u', default=None); p.add_argument('-s', action='append', default=[])
p.add_argument('-o', default=None); p.add_argument('-p', default='/dev/ttyACM0')
p.add_argument('-q', action='store_true', help='only print time to the stop string')
a = p.parse_args()
s = serial.Serial(a.p, a.b, timeout=0.01)
s.dtr = False; s.rts = True; time.sleep(0.1); s.reset_input_buffer()
s.rts = False; t0 = time.monotonic()
buf = b''; line = b''; out = []; hit = None; end = t0 + a.t
while time.monotonic() < end:
    d = s.read(s.in_waiting or 1)
    if not d: continue
    now = time.monotonic() - t0; buf += d
    for c in d.splitlines(True):
        if not line: stamp = now
        line += c
        if line.endswith(b'\n'):
            out.append((stamp, line)); line = b''
    if a.u and hit is None and a.u.encode() in buf:
        hit = now
        if not a.s: break
        end = time.monotonic() + 1.0 * len(a.s) + 1
        for c in a.s: s.write(c.encode() + b'\n'); time.sleep(0.5)
if line: out.append((stamp, line))
txt = ''.join('[%7.3f] %s\n' % (t, l.decode('utf8', 'replace').rstrip()) for t, l in out)
if a.o: open(a.o, 'w').write(txt)
if not a.q: sys.stdout.write(txt)
print('time to %r: %s' % (a.u, hit))
