idf_component_register( SRCS "can.cpp" 
                        INCLUDE_DIRS "." "../../include" 
                        REQUIRES CANModule gpio bms_data bms_utils statetask
)