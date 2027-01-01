#!/bin/bash
# Build the RAM-only camera probe (nothing is written to flash)
cd "$(dirname "$0")/../.." || exit 1; I=src/esp-idf/components; B=$(ls -d tools/espressif/tools/xtensa-esp-elf/*/xtensa-esp-elf/bin)/xtensa-esp32s3-elf-
INC=$(ls -d $I/soc/esp32s3/include $I/soc/esp32s3/register $I/soc/include $I/esp_rom/include $I/esp_rom/esp32s3/include $I/esp_rom/esp32s3/include/esp32s3 $I/esp_rom/esp32s3 $I/esp_common/include $I/esp_hw_support/include $I/xtensa/include $I/xtensa/esp32s3/include 2>/dev/null | sed 's/^/-I/')
SDK=$(find loader build -name sdkconfig.h | head -1)
${B}gcc -Os -mlongcalls -nostdlib -ffreestanding -Wall $INC -I$(dirname $SDK) tools/camprobe/probe.c -o tools/camprobe/probe.elf -T tools/camprobe/probe.ld -L$I/esp_rom/esp32s3/ld -T esp32s3.rom.ld -T esp32s3.rom.api.ld -lgcc || exit 1
tools/venv/bin/esptool --chip esp32s3 elf2image --flash-mode dio -o tools/camprobe/probe.bin tools/camprobe/probe.elf 2>&1 | tail -1
