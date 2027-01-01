#!/usr/bin/env python3
"""hotlist.py max_bytes: turn build/hot.txt (profile) into the kernel's IRAM function list"""
import os,sys,re
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); lim=int(sys.argv[1]); out=[]; sz=0
ent=[l.split() for l in open(R+'/build/hot.txt')]
# best time saved per byte first
ent.sort(key=lambda e:-int(e[2])/(int(e[1])+16))
for n,s,k in ent:
    s=int(s)
    if sz+s+8>lim: continue
    sz+=s+8; out.append('*(.text.%s)'%n)
open(R+'/src/linux-7.4/arch/xtensa/kernel/esp32-hot.lds.h','w').write(
 '/* Generated from a boot PC profile by tools/hotlist.py */\n'+'\n'.join(out)+'\n')
print(len(out),'functions',sz,'bytes')
