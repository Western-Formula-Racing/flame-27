idf_component_register( SRCS "can.cpp" 
                        INCLUDE_DIRS "." "../../include" 
                        REQUIRES CANModule gpio coretask bms_utils statetask
)