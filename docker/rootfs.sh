#!/bin/bash
# Build BusyBox + libs and pack an XIP cramfs (runs inside the container)
set -e
W=$(cd "$(dirname "$0")/.." && pwd); export XTENSA_GNU_CONFIG=$W/src/dynconfig-orig/esp32s3.so
T=$W/toolchain/xtensa-esp32s3-linux-uclibcfdpic; X=xtensa-esp32s3-linux-uclibcfdpic-; 
# The first-stage C compiler is what the image was tested with; the final one works as a fallback
F=$W/src/crosstool-NG/.build/xtensa-esp32s3-linux-uclibcfdpic/buildtools/bin
if [ -x $F/${X}gcc ] && ! [ -f $T/.final ]; then export PATH=$F:$PATH; else export PATH=$T/bin:$PATH; fi
B=$W/build/busybox-static; M="make -s -C $W/src/busybox O=$B ARCH=xtensa CROSS_COMPILE=$X"; mkdir -p $B
# Static, constants outside of the code segment (see rootfs/fdpic-xip.ld): 30 ms less for each exec
sed "s|@ROOT@|$W|" $W/rootfs/busybox.config > $B/.config.want
cmp -s $B/.config.want $B/.config.src || { cp $B/.config.want $B/.config; yes '' | $M oldconfig >/dev/null; cp $B/.config.want $B/.config.src; }
$M -j4 install
${X}readelf -lW $B/busybox | grep -q INTERP && { echo 'busybox is not static'; exit 1; }
R=$W/build/rootfs; rm -rf $R; mkdir -p $R/lib; cp -a $B/_install/. $R/; cp -a $W/rootfs/overlay/. $R/
# Mount points. Git does not keep empty directories, so they are not in the overlay
mkdir -p $R/{data,dev,home,mnt,proc,root,sys,tmp,var,usr/local}
# Test program used by tools/soak.py and tools/fstest.py
$T/bin/${X}gcc -Os -static -pthread -s -Wl,-z,stack-size=32768 -Wl,-z,separate-code -Wl,-T,$W/rootfs/fdpic-xip.ld $W/examples/hello.c -o $R/bin/hello-esp
S=$(${X}gcc -print-sysroot); cp -a $S/lib/*.so* $R/lib/ ; ${X}strip $R/lib/*.so* 2>/dev/null || true
ln -sf sbin/init $R/init
$W/src/cramfs-tools/mkcramfs -q -X $R $W/build/rootfs.cramfs; ls -l $W/build/rootfs.cramfs $R/lib $R/bin/busybox
