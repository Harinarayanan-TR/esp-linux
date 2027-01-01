#!/bin/bash
# Build the 2nd-stage loader: loader/build.sh
# PROFILE=300 loader/build.sh: variant that profiles the first 300 ms, in build/loader-profile
R=$(cd "$(dirname "$0")/.." && pwd); T=$R/tools/espressif/tools; B=$R/build/loader${PROFILE:+-profile}
[ -z "$PROFILE" ] || rm -rf "$B"
export IDF_SKIP_CHECK_SUBMODULES=1
export IDF_PATH=$R/src/esp-idf IDF_TOOLS_PATH=$R/tools/espressif ESP_IDF_VERSION=5.5
export IDF_PYTHON_ENV_PATH=$(ls -d $R/tools/espressif/python_env/*) ESP_ROM_ELF_DIR=$(ls -d $T/esp-rom-elfs/*)/
export PATH=$IDF_PYTHON_ENV_PATH/bin:$(ls -d $T/xtensa-esp-elf/*/xtensa-esp-elf/bin):$(ls -d $T/cmake/*/bin):$(ls -d $T/ninja/*):$PATH
if [ $# -eq 0 ] && [ -f $B/bootloader/build.ninja ]; then exec ninja -C $B/bootloader; fi
cd $R/loader && python $IDF_PATH/tools/idf.py -B $B "${@:-bootloader}"
