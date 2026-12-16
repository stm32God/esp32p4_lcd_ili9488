idf_component_register(SRCS "esp_lcd_ili9488.c""ili9488_setup.c"
                        REQUIRES 
                        esp_lcd driver  lvgl lvgl_ui
                       INCLUDE_DIRS 
                       "include"

                       REQUIRES ${requires})
