idf_component_register(SRCS "jsn_sr04t.c" 
                INCLUDE_DIRS "."
                       REQUIRES 
                                   driver  
                                   shared
                                   esp_timer 
                                   ec11
                       )

