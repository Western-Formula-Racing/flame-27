cmake_minimum_required(VERSION 3.16.0)

idf_component_register( SRCS "main.c"
                        INCLUDE_DIRS "." "../components" "../include" "../build"
                        REQUIRES "spi" "ADBMS6830" esp_driver_spi esp_driver_gpio coretask statetask bms_errors logger esp_driver_usb_serial_jtag gpio sdcard usbmsc LP5012 CAN bms_utils bms_adc bms_data bms_measure)