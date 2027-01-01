#!/usr/bin/env python3
"""prof.py log [n] [vmlinux]: symbolise a PROF dump. Writes hot functions to build/hot.txt"""
import os,sys,re,subprocess,glob,bisect
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); n=int(sys.argv[2]) if len(sys.argv)>2 else 40
nm=glob.glob(R+'/tools/espressif/tools/xtensa-esp-elf/*/xtensa-esp-elf/bin/xtensa-esp32s3-elf-nm')[0]
syms=[]
for l in subprocess.check_output([nm,'-nS','--defined-only',R+'/build/linux/vmlinux'],text=True).splitlines():
    f=l.split()
    if len(f)==4 and f[2] in 'tTwW': syms.append((int(f[0],16),int(f[1],16),f[3]))
A=[s[0] for s in syms]; c={}; tot=0
for m in re.finditer(r'P ([0-9a-f]{8}) (\d+)',open(sys.argv[1]).read()):
    a,k=int(m[1],16)+16,int(m[2]); tot+=k
    i=bisect.bisect_right(A,a)-1; s=syms[i]; c[s]=c.get(s,0)+k
m=re.search(r'PROF n (\d+) other (\d+)(?: lost (\d+))?',open(sys.argv[1]).read()); print('samples',m[1],'outside text',m[2],'in text',tot,'lost (table full)',m[3] or 0)
r=sorted(c.items(),key=lambda x:-x[1]); cum=sz=0
for i,(s,k) in enumerate(r):
    cum+=k; sz+=s[1]
    if i<n: print('%5.1f%% cum %5.1f%% size %6d cumsz %6d %s'%(100*k/int(m[1]),100*cum/tot,s[1],sz,s[2]))
print('functions sampled',len(r),'bytes',sz)
open(R+'/build/hot.txt','w').write(''.join('%s %d %d\n'%(s[2],s[1],k) for s,k in r))
