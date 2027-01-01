#!/bin/bash
# initcalls.sh boot.log [n]: slowest init calls with symbol names
R=$(cd "$(dirname "$0")/.." && pwd); NM=$(ls -d $R/tools/espressif/tools/xtensa-esp-elf/*/xtensa-esp-elf/bin)/xtensa-esp32s3-elf-nm
grep -oE 'initcall [^ ]+ returned.*after [0-9]+ usecs' $1 | awk '{print $2,$(NF-1)}' | sort -u | python3 -c "
import sys,subprocess
s={}
for l in subprocess.check_output(['$NM','$R/build/linux/vmlinux'],text=True).splitlines():
    a,_,n=l.split(None,2); s[int(a,16)]=n
r=sorted(((int(u),s.get(int(a,16),a)) for a,u in (l.split() for l in sys.stdin)),reverse=True)
for u,n in r[:${2:-20}]: print('%8d us  %s'%(u,n))
print('%8d us  total'%sum(u for u,_ in r))"
