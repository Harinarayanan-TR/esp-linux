import os, time
from esptool.cmds import detect_chip, load_ram
esp = detect_chip(os.environ.get('PORT', '/dev/ttyACM0'), 115200)
load_ram(esp, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'probe.bin'))
p = esp._port; p.timeout = .2; t = time.time(); b = b''
while time.time() - t < 10 and b'PROBEEND' not in b: b += p.read(4096)
print(b.decode('latin1'))
p.setDTR(False); p.setRTS(True); time.sleep(.1); p.setRTS(False)  # back to Linux
