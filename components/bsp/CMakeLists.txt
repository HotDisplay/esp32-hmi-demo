idf_component_register(
    SRCS "bsp.c"
    INCLUDE_DIRS "." "boards"
    REQUIRES esp_driver_gpio esp_io_expander
    PRIV_REQUIRES esp_driver_ledc esp_driver_i2c esp_io_expander_tca95xx_16bit
)
