#pragma once
#include "config.h"
#include "gpio.h"
#include "ADBMS6830.h"
#include "bms_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void coreTask (void *pvParameters);
void startCoreTask();

bool copyMeasureData(Data_t* out_data, TickType_t wait_ticks);

#ifdef __cplusplus
}
#endif