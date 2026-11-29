idf_component_register( SRCS "statetask.c"
                        INCLUDE_DIRS "." "../../include"
                        REQUIRES bms_data bms_errors bms_utils gpio
)