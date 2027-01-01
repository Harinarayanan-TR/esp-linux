# The app is never flashed: only the 2nd-stage loader is used.
idf_component_register(SRCS "stub.c" REQUIRES esp_psram)
