#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/usb_serial_jtag.h"
#include "esp_log.h"

#include "logger.h"
#include "bms_data.h"
#include "bms_errors.h"
#include "gpio.h"
#include "config.h"

static const char* TAG = "logger";

uint16_t logMask = (1 << LOG_GPIO);
uint16_t logModules = 0xFF;   // set bit to 0 to ignore module

// adbms and gpio may be NULL if that data isn't available, their sections are then skipped
void sendTeleplot(const ADBMSData_t* adbms, const GPIOData_t* gpio, const errors_t* errors){
  // format all data in a big block then send it all at once
  //teleplot telemetry format: >[name]:[optional timestamp]:[value]§[unit]|[flags]
  //flags include xy for xy plots, t for text, np to disable auto plot
  static char json_buf[4096];
  int offset = 0;

  if(adbms){
    for(int i=0; i<NUM_MODULES; i++){
      //raw cell voltages
      if(logMask & (1 << LOG_VOLTAGES))
      for(int j=0; j<CELLS_PER_MODULE; j++){
        offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, ">v[%d][%d], M%dCV:%.4f\n",i,j,i,adbms->ADBMS_cellVoltages[i][j]);
      }
      //filtered cell voltages
      if(logMask & (1 << LOG_FILTERED_VOLTAGES))
      for(int j=0; j<CELLS_PER_MODULE; j++){
        offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, ">fv[%d][%d], M%dFCV:%.4f\n",i,j,i,adbms->ADBMS_filteredCellVoltages[i][j]);
      }
      //S-ADC cell voltages
      if(logMask & (1 << LOG_S_VOLTAGES))
      for(int j=0; j<CELLS_PER_MODULE; j++){
        offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, ">sv[%d][%d], M%dSCV:%.4f\n",i,j,i,adbms->ADBMS_sCellVoltages[i][j]);
      }
      //cell temps
      if(logMask & (1 << LOG_TEMPS))
      for(int j=0; j<THERMISTORS_PER_MODULE; j++){
        offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, ">t[%d][%d], M%dT:%.4f\n",i,j,i,adbms->ADBMS_temps[i][j]);
      }
    }
    if(logMask & (1 << LOG_MODULE_VOLTAGE))
    for(int i=0; i<NUM_MODULES; i++){
      //overall module voltage
      offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, ">vpv[%d], M%dV:%.4f\n",i,i,adbms->ADBMS_moduleVoltage[i]);
    }

    // ground reference
    if(logMask & (1 << LOG_VMV)){
      offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, ">Module Ground Reference:");
      for(int i=0; i<NUM_MODULES; i++){
        offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, "vmv[%d]:%.4f,",i,adbms->ADBMS_VMV[i]);
      }
      offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, "|t,np\n");
    }
    // internal temps
    if(logMask & (1 << LOG_ITMP))
    for(int i=0; i<NUM_MODULES; i++){
      offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, ">itmp[%d], M%dITMP:%.4f\n",i,i,adbms->ADBMS_STAT.itmp[i]);
    }
    // balance states
    if(logMask & (1<<LOG_DCC)){
      offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, ">Cells Actively Balancing:");
      for(int i=0; i<NUM_MODULES; i++){
        offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, "M[%d]:",i);
        for(int b=CELLS_PER_MODULE-1; b>=0; b--){
          offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, "%d",(adbms->ADBMS_config[i].dcc >> b) & 1);
        }
      }
      offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, "|t,np\n");
    }
  }
  // UV/OV/CSFLT cell masks per module, hex
  offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, ">Errors:");
  for(int i=0; i<NUM_MODULES; i++){
    offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, "M%d UV:%03X OV:%03X CS:%02X ",i,errors->ADBMS_uvCellMask[i],errors->ADBMS_ovCellMask[i],errors->ADBMS_csFltMask[i]);
  }
  offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, "|t,np\n");

  if(gpio && (logMask & (1<<LOG_GPIO)))
  for(int i=0;i<GPIO_MAX;i++){
    offset += snprintf(json_buf + offset, sizeof(json_buf) - offset, ">%s:%d\n",gpioInfo[i].pinName,gpio->gpioStates[i]);
  }

  if (offset > 0 && offset < sizeof(json_buf)) {
    usb_serial_jtag_write_bytes(json_buf, offset, pdMS_TO_TICKS(10));
  } else{
    ESP_LOGE(TAG,"Teleplot Buffer Exceeded!");
  }
}

void logTask(void *pvParameters){

  usb_serial_jtag_driver_config_t usbCfg = {
    .tx_buffer_size = 4096,
    .rx_buffer_size = 1024,
  };
  usb_serial_jtag_driver_install(&usbCfg);

  char stats_buf[512];
  uint8_t logCounter = 0;
  TickType_t last_wake = xTaskGetTickCount();
  ADBMSData_t adbmsData;
  GPIOData_t gpioData;
  while(true){
    logCounter++;
    if(logCounter % 10 == 0){
      // Every 100ms
      bool haveADBMS = readADBMSData(&adbmsData,pdMS_TO_TICKS(10));
      bool haveGPIO = readGPIOData(&gpioData,pdMS_TO_TICKS(10));
      errors_t errors;
      getErrors(&errors);
      sendTeleplot(haveADBMS ? &adbmsData : NULL, haveGPIO ? &gpioData : NULL, &errors);
    }
    if(logCounter % 100 == 0){
      // Every 1s
      vTaskGetRunTimeStats(stats_buf);
      logCounter = 0;
      ESP_LOGI(TAG, "\n%s", stats_buf);
    }
    vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(10));
  }
}

void startLoggerTask(){
  xTaskCreatePinnedToCore(
    logTask,
    "loggerTask",
    4096,
    NULL,
    PRIO_LOGTASK,
    NULL,
    0
  );
}