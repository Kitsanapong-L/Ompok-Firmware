idf_component_register(
    SRCS "ompok_feeding.cpp" "ompok_feeding_task.cpp"
    INCLUDE_DIRS "."
    REQUIRES esp_common ompok_camera
    PRIV_REQUIRES esp_timer freertos log ompok_motor
)
