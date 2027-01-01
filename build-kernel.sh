#!/bin/bash
# Build xipImage: build-kernel.sh [make targets]
R=$(cd "$(dirname "$0")" && pwd)
P=$(ls -d $R/tools/espressif/tools/xtensa-esp-elf/*/xtensa-esp-elf/bin)/xtensa-esp32s3-elf-
mkdir -p $R/build/linux
exec nice make -C $R/src/linux-7.4 O=$R/build/linux ARCH=xtensa CROSS_COMPILE=$P KBUILD_BUILD_USER=crazy KBUILD_BUILD_HOST=esp32s3 -j${J:-3} "${@:-xipImage}"
