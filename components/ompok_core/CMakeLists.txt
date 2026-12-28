idf_component_register(
    SRCS "ompok_core.cpp"
    INCLUDE_DIRS "."
    REQUIRES log ompok_config ompok_board
    PRIV_REQUIRES ompok_camera ompok_feeding
)
