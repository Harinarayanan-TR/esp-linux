#!/bin/bash
# Build the 2nd-stage loader: loader/build.sh
R=$(cd "$(dirname "$0")/.." && pwd); T=$R/tools/espressif/tools
export IDF_SKIP_CHECK_SUBMODULES=1
export IDF_PATH=$R/src/esp-idf IDF_TOOLS_PATH=$R/tools/espressif ESP_IDF_VERSION=5.5
export IDF_PYTHON_ENV_PATH=$(ls -d $R/tools/espressif/python_env/*) ESP_ROM_ELF_DIR=$(ls -d $T/esp-rom-elfs/*)/
export PATH=$IDF_PYTHON_ENV_PATH/bin:$(ls -d $T/xtensa-esp-elf/*/xtensa-esp-elf/bin):$(ls -d $T/cmake/*/bin):$(ls -d $T/ninja/*):$PATH
if [ $# -eq 0 ] && [ -f $R/build/loader/bootloader/build.ninja ]; then exec ninja -C $R/build/loader/bootloader; fi
cd $R/loader && python $IDF_PATH/tools/idf.py -B $R/build/loader "${@:-bootloader}"
