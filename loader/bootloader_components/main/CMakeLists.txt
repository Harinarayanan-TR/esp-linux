idf_build_get_property(idf_path IDF_PATH)
set(hw ${idf_path}/components/esp_hw_support)
idf_component_register(
    SRCS "linuxboot.c"
         "${idf_path}/components/esp_psram/esp32s3/esp_psram_impl_octal.c"
         "${hw}/mspi_timing_tuning/mspi_timing_tuning.c"
         "${hw}/mspi_timing_tuning/port/esp32s3/mspi_timing_config.c"
         "${hw}/mspi_timing_tuning/port/esp32s3/mspi_timing_by_mspi_delay.c"
    PRIV_INCLUDE_DIRS
         "${idf_path}/components/esp_psram/include"
         "${idf_path}/components/esp_psram/device/include"
         "${idf_path}/components/esp_mm/include"
         "${idf_path}/components/heap/include"
         "${idf_path}/components/spi_flash/include"
         "${hw}/mspi_timing_tuning/port/esp32s3"
         "${hw}/mspi_timing_tuning/include"
         "${hw}/mspi_timing_tuning/tuning_scheme_impl/include"
    REQUIRES bootloader bootloader_support esp_hw_support efuse hal esp_rom soc spi_flash)
idf_build_get_property(scripts BOOTLOADER_LINKER_SCRIPT)
target_linker_script(${COMPONENT_LIB} INTERFACE "${scripts}")
# esp_psram's Kconfig is not visible in the bootloader subproject. Without
# these the timing tuning compiles out and PSRAM silently stays at 20 MHz.
target_compile_definitions(${COMPONENT_LIB} PRIVATE
    CONFIG_SPIRAM=1 CONFIG_SPIRAM_MODE_OCT=1 CONFIG_SPIRAM_SPEED_80M=1 CONFIG_SPIRAM_SPEED=80)

# PROFILE=<milliseconds> loader/build.sh: sample the kernel from the second core
if(DEFINED ENV{PROFILE})
    target_compile_definitions(${COMPONENT_LIB} PRIVATE PROFILE=$ENV{PROFILE})
    target_compile_options(${COMPONENT_LIB} PRIVATE -mtext-section-literals)
endif()
