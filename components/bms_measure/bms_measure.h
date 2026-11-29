#pragma once
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "bms_data.h"

typedef enum {
  OW_IDLE = 0,
  OW_START_ODD,
  OW_START_EVEN,
  OW_RESTORE_CONT,
} owState_e;

void ADBMSMeasureTask(void *pxParams);
void GPIOMeasureTask(void *pxParams);
void ADCMeasureTask(void *pxParams);

bool startMeasureTasks(void);