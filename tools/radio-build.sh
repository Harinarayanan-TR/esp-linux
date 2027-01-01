#!/bin/bash
# radio-build.sh [targets]: build the radio firmware (core 0) with its pinned ESP-IDF
W=$(cd "$(dirname "$0")/.." && pwd); H=$W/src/esp-hosted/esp_hosted_ng/esp/esp_driver
export IDF_PATH=$H/esp-idf IDF_TOOLS_PATH=$W/tools/espressif-5.1 IDF_SKIP_CHECK_SUBMODULES=1 IDF_COMPONENT_MANAGER=0 IDF_TARGET=esp32s3
PY=$(ls -d $IDF_TOOLS_PATH/python_env/*/bin | head -1); export IDF_PYTHON_ENV_PATH=$(dirname $PY)
X=$(ls -d $IDF_TOOLS_PATH/tools/xtensa-esp32s3-elf/*/xtensa-esp32s3-elf/bin | head -1)
C=$(ls -d $W/tools/espressif/tools/cmake/*/bin $W/tools/espressif/tools/ninja/* | tr '\n' ':')
export ESP_ROM_ELF_DIR=$(ls -d $IDF_TOOLS_PATH/tools/esp-rom-elfs/* | head -1)/
export PATH=$PY:$X:$C$PATH
B=$W/build/radio; mkdir -p $B
[ -f $B/build.ninja ] || cmake -G Ninja -S $H/network_adapter -B $B -DIDF_TARGET=esp32s3 -DPYTHON=$PY/python -DSDKCONFIG=$B/sdkconfig -DSDKCONFIG_DEFAULTS="$H/network_adapter/sdkconfig.defaults.esp32s3" || exit 1
ninja -C $B -j${J:-3} "$@"
