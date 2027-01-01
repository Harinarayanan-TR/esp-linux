#!/bin/bash
# Build the xtensa-esp32s3 FDPIC toolchain from source
set -ex
W=$(cd "$(dirname "$0")/.." && pwd); cd $W/src
[ -d dynconfig-orig ] || git clone -q --depth 1 -b original https://github.com/jcmvbkbc/xtensa-dynconfig dynconfig-orig
[ -e esp32s3 ] || cp -r config-esp32s3 esp32s3
make -C dynconfig-orig ORIG=1 CONF_DIR=$W/src esp32s3.so
export XTENSA_GNU_CONFIG=$W/src/dynconfig-orig/esp32s3.so
cd crosstool-NG
./bootstrap && ./configure --enable-local && make -j4
./ct-ng xtensa-esp32s3-linux-uclibcfdpic
sed -i -E 's/^CT_LOG_PROGRESS_BAR=y/# CT_LOG_PROGRESS_BAR is not set/; s/^CT_PARALLEL_JOBS=.*/CT_PARALLEL_JOBS=4/' .config
mkdir -p $W/dl/ctng; sed -i "s|^CT_LOCAL_TARBALLS_DIR=.*|CT_LOCAL_TARBALLS_DIR=\"$W/dl/ctng\"|" .config
CT_PREFIX=$W/toolchain nice ./ct-ng build
echo TOOLCHAIN_DONE
