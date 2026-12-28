set(arducam_source_dir "${CMAKE_CURRENT_LIST_DIR}/../../third_party/Arducam_Mega/src/Arducam")

idf_component_register(
    SRCS "ompok_camera.cpp" "spi.c" "${arducam_source_dir}/ArducamCamera.c"
    INCLUDE_DIRS "." "${arducam_source_dir}"
    REQUIRES esp_common
    PRIV_REQUIRES esp_driver_gpio esp_driver_spi esp_timer freertos ompok_board
)

# Keep the upstream SDK diagnostics visible without treating them as errors.
set_source_files_properties("${arducam_source_dir}/ArducamCamera.c" PROPERTIES
    COMPILE_OPTIONS "-Wno-error=switch;-Wno-error=type-limits;-Wno-error=implicit-fallthrough"
)
