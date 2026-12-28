idf_component_register(
    SRCS "ompok_motor.cpp"
    INCLUDE_DIRS "."
    REQUIRES esp_common
    PRIV_REQUIRES ompok_board esp_driver_gpio esp_driver_rmt log
)