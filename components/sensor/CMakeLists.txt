idf_component_register(SRCS "sensor.c" 
                INCLUDE_DIRS "."
                       REQUIRES 
                                   driver  
                                   esp_timer 
                                   esp_adc
                                   shared
                                   lvgl_ui
                       )

