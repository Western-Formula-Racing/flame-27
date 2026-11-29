idf_component_register( SRCS "logger.c"
                        INCLUDE_DIRS "." "../../include"
                        REQUIRES ADBMS6830 bms_data bms_errors gpio esp_driver_usb_serial_jtag
)