idf_component_register( SRCS "logger.c"
                        INCLUDE_DIRS "." "../../include"
                        REQUIRES ADBMS6830 coretask bms_errors esp_driver_usb_serial_jtag
)