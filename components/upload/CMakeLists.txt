idf_component_register(SRCS "upload.c"
                INCLUDE_DIRS "."
                       REQUIRES 
                                   driver  
                                   shared 
                                   uart_dtu  
                                   sensor
                            REQUIRES espressif__cjson
                                   )

