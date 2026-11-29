#include <string.h>
#include "bms_data.h"
#include "freertos/semphr.h"

static ADBMSData_t ADBMSData;
static GPIOData_t GPIOData;
static ADCData_t ADCData;

static SemaphoreHandle_t ADBMSMutex;
static SemaphoreHandle_t GPIOMutex;
static SemaphoreHandle_t ADCMutex;

void initData(){
  if(ADBMSMutex == NULL) ADBMSMutex = xSemaphoreCreateMutex();
  if(GPIOMutex == NULL)  GPIOMutex = xSemaphoreCreateMutex();
  if(ADCMutex == NULL)   ADCMutex = xSemaphoreCreateMutex();
}

// Copy n bytes from src to dst while holding mutex. Returns false on NULL args or lock timeout.
static bool lockedCopy(SemaphoreHandle_t mutex, void* dst, const void* src, size_t n, TickType_t wait_ticks){
  if(!mutex || !dst || !src) return false;
  if(xSemaphoreTake(mutex, wait_ticks) != pdTRUE) return false;
  memcpy(dst, src, n);
  xSemaphoreGive(mutex);
  return true;
}

/////////////////////// ADBMS ///////////////////////
bool writeADBMSData(const ADBMSData_t* in, TickType_t wait_ticks){
  return lockedCopy(ADBMSMutex, &ADBMSData, in, sizeof(ADBMSData_t), wait_ticks);
}

bool readADBMSData(ADBMSData_t* out, TickType_t wait_ticks){
  return lockedCopy(ADBMSMutex, out, &ADBMSData, sizeof(ADBMSData_t), wait_ticks);
}

/////////////////////// GPIO ///////////////////////
bool writeGPIOData(const GPIOData_t* in, TickType_t wait_ticks){
  return lockedCopy(GPIOMutex, &GPIOData, in, sizeof(GPIOData_t), wait_ticks);
}

bool readGPIOData(GPIOData_t* out, TickType_t wait_ticks){
  return lockedCopy(GPIOMutex, out, &GPIOData, sizeof(GPIOData_t), wait_ticks);
}

/////////////////////// ADC ///////////////////////
bool writeADCData(const ADCData_t* in, TickType_t wait_ticks){
  return lockedCopy(ADCMutex, &ADCData, in, sizeof(ADCData_t), wait_ticks);
}

bool readADCData(ADCData_t* out, TickType_t wait_ticks){
  return lockedCopy(ADCMutex, out, &ADCData, sizeof(ADCData_t), wait_ticks);
}
