#!/usr/bin/env python3
"""Reset the board and capture its console with host-side timestamps.
usage: bootlog.py [-t seconds, again after stop_string if commands follow] [-b baud] [-u stop_string] [-s 'cmd to send after stop_string'] [-o file]"""
import argparse, os, serial, sys, time
p = argparse.ArgumentParser()
p.add_argument('-t', type=float, default=8); p.add_argument('-b', type=int, default=115200)
p.add_argument('-u', default=None); p.add_argument('-s', action='append', default=[])
p.add_argument('-o', default=None); p.add_argument('-p', default=os.environ.get('PORT', '/dev/ttyACM0'))
p.add_argument('-q', action='store_true', help='only print time to the stop string')
a = p.parse_args()
s = serial.Serial(a.p, a.b, timeout=0.01)
s.dtr = False; s.rts = True; time.sleep(0.1); s.reset_input_buffer()
s.rts = False; t0 = time.monotonic()
buf = b''; line = b''; out = []; hit = None; end = t0 + a.t; todo = list(a.s); send = 0
while time.monotonic() < end:
    # never stop reading: the host only buffers 4 KB
    if hit is not None and todo and time.monotonic() > send:
        s.write(todo.pop(0).encode() + b'\n'); send = time.monotonic() + 0.5; quiet = send + 1
    if hit is not None and not todo and time.monotonic() > quiet: break
    d = s.read(s.in_waiting or 1)
    if not d: continue
    quiet = time.monotonic() + 1
    now = time.monotonic() - t0; buf += d
    for c in d.splitlines(True):
        if not line: stamp = now
        line += c
        if line.endswith(b'\n'):
            out.append((stamp, line)); line = b''
    if a.u and hit is None and a.u.encode() in buf:
        hit = now
        if not a.s: break
        end = time.monotonic() + a.t
if line: out.append((stamp, line))
txt = ''.join('[%7.3f] %s\n' % (t, l.decode('utf8', 'replace').rstrip()) for t, l in out)
if a.o: open(a.o, 'w').write(txt)
if not a.q: sys.stdout.write(txt)
print('time to %r: %s' % (a.u, hit))
