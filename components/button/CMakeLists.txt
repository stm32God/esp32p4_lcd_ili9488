idf_component_register(SRCS "key_ctrl.c" 
                INCLUDE_DIRS "."
                       REQUIRES 
                                   driver  
                                   esp_timer 
                                   esp_adc
                                   shared
                                   upload
                                   esp_lcd_ili9488
                                   esp_lcd driver  lvgl 
                       )

