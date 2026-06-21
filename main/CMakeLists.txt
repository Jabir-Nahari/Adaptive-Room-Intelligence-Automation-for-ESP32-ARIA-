idf_component_register(SRCS "main.c"
                            "./drivers/sources/dht11.c"
                       PRIV_REQUIRES spi_flash esp_timer driver
                       INCLUDE_DIRS "."
                                    "./drivers/sources"
                                    "./drivers/headers")
