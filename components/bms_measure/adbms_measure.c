#include "bms_measure.h"
#include "ADBMS6830.h"

static const char* TAG = "abms_measure";
static cyclesSinceFTTI;
static owState_e owState;

void stepOWCheck(){
  // Every FTTI, complete a full set of safety checks:
  cyclesSinceFTTI++;
  if(cyclesSinceFTTI*ADBMS_MEASURE_PERIOD_MS > FTTI){
    cyclesSinceFTTI = 0;
    owState = OW_START_ODD;
  }
  switch(owState){
    case OW_START_ODD:
      // odd open-wire ADSV
      ADBMSCommand(ADSV(0,0,1));
      owState++;
      break;
    case OW_START_EVEN:
      // even open-wire ADSV
      ADBMSCommand(ADSV(0,0,2));
      owState++;
      break;
    case OW_RESTORE_CONT:
      // reset continuous ADSV
      ADBMSCommand(ADSV(1,0,0));
      owState = OW_IDLE;
      break;
    default:
    break;
  }
}

void ADBMSMeasureTask(void *pxParams){
  ADBMSData_t localData;
  TickType_t last_wake;
  uint8_t slowSlot = 0;
  ADBMSCommand(ADCV(1,1,0,0,0));
  while(1){
    ADBMSCommand(ADAX(0,0,0));
    // every FTTI, spend 3 cycles doing open-wire checks, adc readings are inaccurate during this time.
    if(owState != OW_IDLE){
        stepOWCheck();
    } else{
      stepOWCheck();
      // every cycle
      ADBMSReadFilteredVoltages(localData.ADBMS_filteredCellVoltages);
      ADBMSReadStat(&localData.ADBMS_STAT);
      // slow slot, cycle through
      switch(slowSlot){
        case 1: ADBMSReadAux(localData.ADBMS_temps, localData.ADBMS_VMV, localData.ADBMS_moduleVoltage); break;
        case 2: ADBMSReadVoltages(localData.ADBMS_cellVoltages); break;
        case 3: ADBMSReadSVoltages(localData.ADBMS_sCellVoltages); break;
        case 4: ADBMSGetBMSConfig(localData.ADBMS_config); break;
      }
      slowSlot = (slowSlot + 1) % 5;
    }
    if(xTaskDelayUntil(&last_wake, pdMS_TO_TICKS(ADBMS_MEASURE_PERIOD_MS)) == pdFALSE){
      last_wake = xTaskGetTickCount();  // resync, otherwise it keeps trying to catch up
      ESP_LOGE(TAG," Task Deadline missed!");
    }
  }
}