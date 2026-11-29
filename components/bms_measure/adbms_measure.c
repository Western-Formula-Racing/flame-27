#include "esp_log.h"
#include "esp_task_wdt.h"
#include "bms_measure.h"
#include "ADBMS6830.h"

// slow reads are spread over this many measurement cycles
#define ADBMS_SLOW_SLOTS 5

static const char* TAG = "adbms_measure";
static uint16_t cyclesSinceFTTI;
static owState_e owState;

static void stepOWCheck(){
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
  ADBMSData_t localData = {0};
  uint8_t slowSlot = 0;
  bool allSlotsRead = false;
  esp_task_wdt_add(NULL);  // add task to watchdog timer, NULL = current task
  // start ADCV continuous reading
  ADBMSCommand(ADCV(1,1,0,0,0));
  TickType_t last_wake = xTaskGetTickCount();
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
      if(slowSlot == ADBMS_SLOW_SLOTS - 1){
        allSlotsRead = true;
      }
      slowSlot = (slowSlot + 1) % ADBMS_SLOW_SLOTS;
      // don't publish until every field holds a real reading
      if(allSlotsRead){
        writeADBMSData(&localData, pdMS_TO_TICKS(5));
      }
    }
    // reset WDT
    esp_task_wdt_reset();
    // returns pdFALSE if the deadline was already missed, in which case it doesn't block.
    if(xTaskDelayUntil(&last_wake, pdMS_TO_TICKS(ADBMS_MEASURE_PERIOD_MS)) == pdFALSE){
      last_wake = xTaskGetTickCount();  // resync, otherwise it keeps trying to catch up
      ESP_LOGE(TAG,"Task Deadline missed!");
    }
  }
}
