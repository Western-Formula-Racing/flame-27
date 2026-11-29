#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "bms_data.h"

typedef enum {
  LOG_VOLTAGES,
  LOG_FILTERED_VOLTAGES,
  LOG_TEMPS,
  LOG_MODULE_VOLTAGE,
  LOG_VMV,
  LOG_ITMP,
  LOG_DCC,
  LOG_S_VOLTAGES,
  LOG_GPIO,
  LOG_MAX
}logFields_e;



void logTask(void *pvParameters);
void startLoggerTask();
