idf_component_register(SRCS "lv_port_disp.c" "lv_tick.c" 
                INCLUDE_DIRS "."
                       REQUIRES 
                                   esp_lcd 
                                   driver  
                                   lvgl  
                                   esp_timer 
                                   esp_lcd_ili9488
                       )

