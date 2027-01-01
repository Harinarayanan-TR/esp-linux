#!/bin/bash
# Fetch the ESP-IDF branch pinned by the radio firmware, plus its compiler
cd "$(dirname "$0")/.." || exit 1; R=src/esp-hosted
git -C $R submodule update --init --depth 1 esp_hosted_ng/esp/esp_driver/esp-idf || exit 1
I=$R/esp_hosted_ng/esp/esp_driver/esp-idf; git -C $I log --oneline -1
git -C $I config -f .gitmodules --get-regexp path | awk '{print $2}' | grep -vE 'openthread|esp_wifi/lib|esp32c[26]|esp32h|lib_esp32$|esp_ble_mesh|unity|cmock|cjson_test' > logs/radio-submodules.txt
xargs -a logs/radio-submodules.txt git -C $I submodule update --init --depth 1 --jobs 4 || exit 2
mkdir -p $I/components/esp_wifi/lib && cp -r $R/esp_hosted_ng/esp/esp_driver/lib/* $I/components/esp_wifi/lib/
export IDF_TOOLS_PATH=$PWD/tools/espressif-5.1; export IDF_PATH=$PWD/$I
python3 $I/tools/idf_tools.py --non-interactive install xtensa-esp32s3-elf esp-rom-elfs || exit 3
python3 $I/tools/idf_tools.py --non-interactive install-python-env || exit 4
echo RADIO_SETUP_DONE; du -sh $I $IDF_TOOLS_PATH
