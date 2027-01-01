#!/bin/bash
# flash.sh [loader] [kernel] [rootfs]: write only the named parts
R=$(cd "$(dirname "$0")" && pwd); A=()
for p in "$@"; do case $p in
 loader) A+=(0x0 $R/build/loader${PROFILE:+-profile}/bootloader/bootloader.bin);;
 kernel) A+=(0x10000 $R/build/linux/arch/xtensa/boot/xipImage);;
 rootfs) A+=(0x400000 $R/build/rootfs.cramfs);;
esac; done
exec $R/tools/venv/bin/esptool --chip esp32s3 -p "${PORT:-/dev/ttyACM0}" -b 2000000 write-flash --flash-mode dio --flash-freq 80m --flash-size 16MB "${A[@]}"
