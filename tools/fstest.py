#!/usr/bin/env python3
"""Persistent storage test: file operations, integrity, survival across (ill-timed) resets"""
import os, serial, time, sys, random, re
s = serial.Serial(None, 115200, timeout=.01); s.port = os.environ.get('PORT', '/dev/ttyACM0'); s.dtr = False; s.rts = False; s.open()
bad = 0
def until(t, tmo):
    b = b''; e = time.time() + tmo
    while time.time() < e:
        b += s.read(4096)
        if t in b: return b
def reset():
    s.rts = True; time.sleep(.05); s.reset_input_buffer(); s.rts = False; t = time.perf_counter()
    r = until(b'esp32s3:', 8); dt = time.perf_counter() - t; time.sleep(.05); return dt if r else None
def cmd(c, tmo=10):
    s.reset_input_buffer(); s.write(('echo B$((0+1)); ' + c + '; echo E$((1+1))\n').encode()); b = until(b'E2\r\n', tmo)
    return 'TIMEOUT' if b is None else b.decode('latin1').split('B1\r\n', 1)[-1].split('E2\r\n')[0].replace('\r', '').strip()
def check(name, got, want):
    global bad; ok = got == want; bad += not ok; print('%-34s %s' % (name, 'ok' if ok else 'FAIL: got %r want %r' % (got[-200:], want)))
part = sys.argv[1]
print('boot %.0f ms' % (reset() * 1e3))
if part == 'ops':
    cmd('rm -rf /root/t /root/a.txt; mkdir /root/t; cd /root/t')
    check('create, append, read', cmd('echo one > f; echo two >> f; cat f'), 'one\ntwo')
    check('overwrite in the middle', cmd('printf XX | dd of=f bs=1 seek=1 conv=notrunc 2>/dev/null; cat f'), 'oXX\ntwo')
    check('copy, rename, delete', cmd('cp f g; mv g h; rm f; ls | cat'), 'h')
    check('nested folders', cmd('mkdir -p d/e/f; echo deep > d/e/f/x; cat d/e/f/x; rm -r d; ls | cat'), 'deep\nh')
    check('symlink, hard link', cmd('ln -s h s; ln h k; cat s | head -1; rm h; head -1 k; rm s k; ls'), 'oXX\noXX')
    check('permissions', cmd('touch p; chmod 640 p; ls -l p | cut -c1-10'), '-rw-r-----')
    check('run a script', cmd("printf '#!/bin/sh\\nfor i in 1 2 3; do echo n$i $1; done\\n' > r.sh; chmod +x r.sh; ./r.sh hi"), 'n1 hi\nn2 hi\nn3 hi')
    check('run a program from flash storage', cmd('cp /bin/hello-esp ./h; ./h'), 'C app: thread ok, epoll events 1, float 3.142')
    check('sed -i, grep, tar, gzip', cmd("seq 1 500 > n; sed -i 's/^7$/seven/' n; grep -n seven n; tar czf a.tgz n; rm n; tar xzf a.tgz; wc -l < n"), '7:seven\n500')
    check('edit with vi', (s.write(b'vi v.txt\n'), time.sleep(.7), s.write(b'ihello from vi'), time.sleep(.3), s.write(b'\x1b'), time.sleep(.4), s.write(b':wq\n'), time.sleep(1), cmd('cat v.txt'))[-1], 'hello from vi')
    check('edit /etc, remembered', cmd('echo "# mine" > /etc/motd; sync'), '')
    print('reset: boot %.0f ms' % (reset() * 1e3))
    check('files still there after reset', cmd('cd /root/t; cat v.txt; ./r.sh yo | tail -1; cat /etc/motd; grep -c . n'), 'hello from vi\nn3 yo\n# mine\n500')
if part == 'big':
    cmd('rm -rf /root/t /root/b; mkdir /root/b; cd /root/b')
    t = time.time(); r = cmd('dd if=/dev/urandom of=/tmp/a bs=4k count=256 2>/dev/null; time sh -c "cp /tmp/a a; sync" 2>&1 | grep real', 40); print('write 1 MB:', r)
    check('1 MB intact', cmd('cmp /tmp/a a && echo same', 20), 'same')
    for i in range(4): cmd('cp /tmp/a a%d' % i, 30)
    print('df:', cmd('df /data | tail -1')); print('boot with 5 MB stored: %.0f ms' % (reset() * 1e3))
    check('all copies intact after reset', cmd('cd /root/b; md5sum * | cut -d" " -f1 | sort | uniq -c | awk "{print \\$1}"', 30), '5')
    check('fill the disk: clean error', cmd('i=0; while cat a > fill$i 2>/dev/null; do i=$((i+1)); [ $i -gt 9 ] && break; done; echo full; rm fill*; [ $i -lt 9 ] && echo ok', 75), 'full\nok')
    check('old files survive a full disk', cmd('md5sum a a? | cut -d" " -f1 | sort | uniq -c | awk "{print \\$1}"', 30), '5')
    cmd('rm -rf /root/b; sync'); 
if part == 'crash':
    cmd('rm -rf /root/t /root/c; mkdir /root/c; cd /root/c; seq 1 3000 > keep; md5sum keep > keep.md5; sync')
    n = int(sys.argv[2]); okb = 0; okf = 0; bt = []
    for i in range(n):
        s.write(b'cd /root/c; while true; do seq 1 4000 > w$((RANDOM%4)); rm -f w$((RANDOM%4)); done\n'); time.sleep(.8 + random.random() * 1.2)
        b = reset(); okb += b is not None; bt.append(b or 9); okf += cmd('cd /root/c; md5sum -c keep.md5 2>&1') == 'keep: OK'
    check('%d resets while writing: boots' % n, str(okb), str(n)); check('  earlier files intact', str(okf), str(n)); print('  slowest boot %.0f ms' % (max(bt) * 1e3))
    check('still writable', cmd('echo fine > z; cat z; rm -rf /root/c /root/fill*; sync'), 'fine')
r = cmd('dmesg | grep -iE "jffs2.*(error|crc|bad|wrong|notice)|bug|oops|erase.*fail|flash.*fail" | tail -6'); check('no kernel errors', r, '')
print('RESULT', 'ALL OK' if not bad else '%d FAILED' % bad)
