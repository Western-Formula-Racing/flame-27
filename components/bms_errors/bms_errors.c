#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "bms_errors.h"

static errors_t Errors;
static SemaphoreHandle_t errorMutex = NULL;

void initErrors(void){
  if(errorMutex == NULL){
    errorMutex = xSemaphoreCreateMutex();
  }
}

void raiseError(error_e err){
  if(!(errorMutex && xSemaphoreTake(errorMutex, pdMS_TO_TICKS(5)) == pdTRUE)) return;
  Errors.flags |= 1u << err;
  xSemaphoreGive(errorMutex);
}

bool getErrors(errors_t* out){
  if(!out || !(errorMutex && xSemaphoreTake(errorMutex, pdMS_TO_TICKS(5)) == pdTRUE)) return false;
  memcpy(out, &Errors, sizeof(errors_t));
  xSemaphoreGive(errorMutex);
  return true;
}

void clearAllErrors(void){
  if(!(errorMutex && xSemaphoreTake(errorMutex, pdMS_TO_TICKS(5)) == pdTRUE)) return;
  memset(&Errors, 0, sizeof(errors_t));
  xSemaphoreGive(errorMutex);
}

void ADBMSErrorCheck(const Data_t* data){
  // go through all possible errors, trigger the right flags, add relevant info to the "description"
  // "loud" errors in errors_t should never be unset in normal operation without a power cycle
  if(!data || !(errorMutex && xSemaphoreTake(errorMutex, pdMS_TO_TICKS(5)) == pdTRUE)) return;
  errors_t* errors = &Errors;
  uint8_t isError;
  uint32_t uvov;
  for(int i=0; i<NUM_MODULES; i++){
    // ADBMS_UV / ADBMS_OV
    uvov = data->ADBMS_STAT.D[i].UVOV;
    //process bit by bit, and trigger flag if bad
    for(int j=0; j<CELLS_PER_MODULE*2; j++){
      isError = (uvov & 1);
      uvov = uvov >> 1;
      if (j%2==0){ // if even, UV
        errors->flags |= isError << ERR_ADBMS_UV;
        errors->ADBMS_uvCellMask[i] |= (isError << (j/2));
      } else{ // if odd, OV
        errors->flags |= isError << ERR_ADBMS_OV;
        errors->ADBMS_ovCellMask[i] |= (isError << ((j/2)+1));
      }
    }
    // check CSflt on each module
    if (data->ADBMS_STAT.C[i].CSxFLT > 0){
      errors->ADBMS_csFltMask[i] |= data->ADBMS_STAT.C[i].CSxFLT;
      errors->flags |= 1 << ERR_ADBMS_CSFLT;
    }
    // manually check overvolt
    for(int j=0; j<CELLS_PER_MODULE; j++){
      if(data->ADBMS_cellVoltages[i][j] > OVERVOLT_THRESHOLD){
        errors->flags |= 1 << ERR_OVERVOLT;
        errors->overvoltCellMask[i] |= (1 << j);
      }
      // manually check undervolt
      if(data->ADBMS_cellVoltages[i][j] < UNDERVOLT_THRESHOLD){
        errors->flags |= 1 << ERR_UNDERVOLT;
        errors->undervoltCellMask[i] |= (1 << j);
      }
    }
  }
  xSemaphoreGive(errorMutex);
}
