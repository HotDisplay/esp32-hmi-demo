idf_component_register(
    SRCS "panel.c"
    INCLUDE_DIRS "." "panels" "panels/rgb" "panels/dsi"
    REQUIRES esp_lcd_mipi
)
