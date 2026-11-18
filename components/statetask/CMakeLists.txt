idf_component_register( SRCS "statetask.c"
                        INCLUDE_DIRS "." "../../include"
                        REQUIRES coretask bms_errors bms_utils
)