#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "driver/spi_master.h"
#include "driver/usb_serial_jtag.h"
#include "driver/gpio.h"
#include "spi.h"
#include "can.h"
#include "bms_errors.h"
#include "bms_data.h"
#include "bms_measure.h"
#include "statetask.h"
#include "ADBMS6830.h"
#include "LP5012.h"
#include "gpio.h"
#include "config.h"
#include "logger.h"
#include "sdcard.h"
#include "usbmsc.h"
#include "bms_adc.h"
#include "build_info.h"

__attribute__((used, section(".rodata.build_info")))
const char build_info[] = "BUILDINFO|" BUILD_ID "|" BUILD_USER "|" BUILD_HOST "|" BUILD_TIME;
static const char* TAG = "Main";

void app_main() {
  vTaskDelay(pdMS_TO_TICKS(2000));
  ESP_LOGI(TAG, "FLAME-27 BMS Firmware Starting...");
  ESP_LOGI(TAG, "Build-id: %s",BUILD_ID);
  esp_log_level_set("Main", ESP_LOG_DEBUG);
  esp_log_level_set("adbms_measure", ESP_LOG_DEBUG);
  esp_log_level_set("gpio_measure", ESP_LOG_DEBUG);
  esp_log_level_set("ADBMS6830", ESP_LOG_DEBUG);

  // Hardware Initialization
  ESP_LOGI(TAG, "GPIO Setup...");
  GPIO_Setup();
  setPinState(PIN_RED_LED,true);
  ESP_LOGI(TAG, "SPI Setup...");
  SPI_Setup();
  ESP_LOGI(TAG, "ADC Setup...");
  initADC();
  ESP_LOGI(TAG, "I2C Setup...");
  setPinState(PIN_FAN_ENABLE,true);
  I2C_Setup();
  ESP_LOGI(TAG, "Init ADBMS");
  // init all ADBMS Devices with default config
  if(ADBMS_CONNECTED) ADBMSInit();
  // errors must exist before any task raises or reads them
  initErrors();
  // data mutexes must exist before any task reads or writes data
  initData();
  // start measurement tasks
  if(!startMeasureTasks()){
    ESP_LOGE(TAG, "Failed to start measurement tasks");
  }
  // start State task
  startStateTask();
  // start CAN
  initCAN();
  //start logging task
  startLoggerTask();
  ESP_LOGI(TAG, "Setup Complete!");
  setPinState(PIN_RED_LED,false);
  while (1) {
    setPinState(PIN_GREEN_LED,true);
    vTaskDelay(pdMS_TO_TICKS(900));
    setPinState(PIN_GREEN_LED,false);
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}