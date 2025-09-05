idf_component_register(SRCS "hc_sr04.c"
                    INCLUDE_DIRS "."
                    REQUIRES esp_driver_gpio esp_timer log freertos esp_rom)