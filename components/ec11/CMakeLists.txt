idf_component_register(SRCS "ec11.c" 
                INCLUDE_DIRS "."
                       REQUIRES 
                                   driver  
                                   shared
                                   nvs_flash
                                   esp_driver_pcnt
                       )

