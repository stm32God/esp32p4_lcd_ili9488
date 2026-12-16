idf_component_register(
    SRCS "uart.c"
    INCLUDE_DIRS "."
    REQUIRES
        driver
        freertos
        esp_lcd_ili9488
        esp_lcd driver  lvgl   shared button
        PRIV_REQUIRES espressif__cjson  shared
)