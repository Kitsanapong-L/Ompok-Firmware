idf_component_register(
    SRCS "ompok_board.cpp"
    INCLUDE_DIRS "."
    REQUIRES log
    PRIV_REQUIRES esp_driver_gpio
)