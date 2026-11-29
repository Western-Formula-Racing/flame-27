idf_component_register( SRCS "adbms_measure.c" "gpio_measure.c" "adc_measure.c"
                        INCLUDE_DIRS "." "../../include"
                        REQUIRES bms_data
)
