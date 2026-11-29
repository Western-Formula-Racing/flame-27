idf_component_register( SRCS "bms_measure.c" "adbms_measure.c" "gpio_measure.c" "adc_measure.c"
                        INCLUDE_DIRS "." "../../include"
                        REQUIRES bms_data gpio ADBMS6830
)
