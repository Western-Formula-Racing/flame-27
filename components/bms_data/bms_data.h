#pragma once
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "config.h"
#include "ADBMS6830.h"

typedef enum{
  GPIO_BSPD = 0,
  GPIO_CHARGE,
  GPIO_AMS,
  GPIO_LATCH,
  GPIO_HVACT,
  GPIO_AIRN,
  GPIO_IMD,
  GPIO_DRDY,
  GPIO_RTML,
  GPIO_TSSI,
  GPIO_AMSOK,
  GPIO_PRECHOK,
  GPIO_RED,
  GPIO_GREEN,
  GPIO_FANEN,
  GPIO_MAX
} gpioIndex_e;

typedef struct {
  float    ADBMS_cellVoltages[NUM_MODULES][CELLS_PER_MODULE];  // cell voltages
  float    ADBMS_filteredCellVoltages[NUM_MODULES][CELLS_PER_MODULE];  // filtered cell voltages
  float    ADBMS_sCellVoltages[NUM_MODULES][CELLS_PER_MODULE];  // S-ADC cell voltages
  float    ADBMS_temps[NUM_MODULES][THERMISTORS_PER_MODULE];
  float    ADBMS_moduleVoltage[NUM_MODULES];
  float    ADBMS_VMV[NUM_MODULES];
  ADBMS_Status_t ADBMS_STAT;
  BMSConfig_t ADBMS_config[NUM_MODULES];
} ADBMSData_t;

typedef struct {
  bool gpioStates[GPIO_MAX];
} GPIOData_t;

typedef struct {
  float hvSense;
  float shuntCurrent;
  float hallCurrent;
} ADCData_t;

#ifdef __cplusplus
extern "C" {
#endif

// Create all data mutexes. Call once from app_main before starting any task.
void initData(void);

// Each write/read copies the whole struct under that struct's mutex.
// Returns false if the pointer is NULL, initData() hasn't run, or the lock wasn't
// acquired within wait_ticks (in which case nothing is copied). Reads also return
// false until that struct has been written at least once.
// Each write function should only be called by the one task that owns that data.

bool writeADBMSData(const ADBMSData_t* in, TickType_t wait_ticks);  // written by ADBMS task
bool readADBMSData(ADBMSData_t* out, TickType_t wait_ticks);

bool writeGPIOData(const GPIOData_t* in, TickType_t wait_ticks);    // written by gpio task
bool readGPIOData(GPIOData_t* out, TickType_t wait_ticks);

bool writeADCData(const ADCData_t* in, TickType_t wait_ticks);      // written by adc task
bool readADCData(ADCData_t* out, TickType_t wait_ticks);

#ifdef __cplusplus
}
#endif