idf_component_register(SRCS "main.c"
                      REQUIRES  
                       "driver" 
                       "esp_lcd"  
                       "esp_timer" 
                         "lvgl"
                         "esp_lcd_ili9488"
                         "uart_dtu"
                         "sensor"
                         "lvgl_ui"
                         "upload"
                         "button"
                         "ec11"
                         "sr04t"
                         REQUIRES esp_driver_uart
                         PRIV_REQUIRES esp_driver_uart freertos
                      INCLUDE_DIRS "."
                      )