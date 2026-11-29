idf_component_register( SRCS "bms_adc.c"
                        INCLUDE_DIRS "." "../../include"
                        REQUIRES spi esp_driver_spi esp_driver_gpio
)
