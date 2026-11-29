#include <string.h>
#include "bms_data.h"
#include "freertos/semphr.h"

static ADBMSData_t ADBMSData;
static GPIOData_t GPIOData;
static ADCData_t ADCData;

static SemaphoreHandle_t ADBMSMutex;
static SemaphoreHandle_t GPIOMutex;
static SemaphoreHandle_t ADCMutex;

// set on the first write, so readers never mistake the zeroed structs for measurements
static bool ADBMSWritten;
static bool GPIOWritten;
static bool ADCWritten;

void initData(){
  if(ADBMSMutex == NULL) ADBMSMutex = xSemaphoreCreateMutex();
  if(GPIOMutex == NULL)  GPIOMutex = xSemaphoreCreateMutex();
  if(ADCMutex == NULL)   ADCMutex = xSemaphoreCreateMutex();
}

// Copy n bytes from src to dst while holding mutex. Returns false on NULL args or lock timeout.
static bool lockedWrite(SemaphoreHandle_t mutex, void* dst, const void* src, size_t n, bool* written, TickType_t wait_ticks){
  if(!mutex || !src) return false;
  if(xSemaphoreTake(mutex, wait_ticks) != pdTRUE) return false;
  memcpy(dst, src, n);
  *written = true;
  xSemaphoreGive(mutex);
  return true;
}

// Same as lockedWrite, but also returns false (dst untouched) if src has never been written.
static bool lockedRead(SemaphoreHandle_t mutex, void* dst, const void* src, size_t n, const bool* written, TickType_t wait_ticks){
  if(!mutex || !dst) return false;
  if(xSemaphoreTake(mutex, wait_ticks) != pdTRUE) return false;
  bool valid = *written;
  if(valid) memcpy(dst, src, n);
  xSemaphoreGive(mutex);
  return valid;
}

/////////////////////// ADBMS ///////////////////////
bool writeADBMSData(const ADBMSData_t* in, TickType_t wait_ticks){
  return lockedWrite(ADBMSMutex, &ADBMSData, in, sizeof(ADBMSData_t), &ADBMSWritten, wait_ticks);
}

bool readADBMSData(ADBMSData_t* out, TickType_t wait_ticks){
  return lockedRead(ADBMSMutex, out, &ADBMSData, sizeof(ADBMSData_t), &ADBMSWritten, wait_ticks);
}

/////////////////////// GPIO ///////////////////////
bool writeGPIOData(const GPIOData_t* in, TickType_t wait_ticks){
  return lockedWrite(GPIOMutex, &GPIOData, in, sizeof(GPIOData_t), &GPIOWritten, wait_ticks);
}

bool readGPIOData(GPIOData_t* out, TickType_t wait_ticks){
  return lockedRead(GPIOMutex, out, &GPIOData, sizeof(GPIOData_t), &GPIOWritten, wait_ticks);
}

/////////////////////// ADC ///////////////////////
bool writeADCData(const ADCData_t* in, TickType_t wait_ticks){
  return lockedWrite(ADCMutex, &ADCData, in, sizeof(ADCData_t), &ADCWritten, wait_ticks);
}

bool readADCData(ADCData_t* out, TickType_t wait_ticks){
  return lockedRead(ADCMutex, out, &ADCData, sizeof(ADCData_t), &ADCWritten, wait_ticks);
}
