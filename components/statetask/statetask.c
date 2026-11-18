#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "statetask.h"
#include "coretask.h"
#include "bms_errors.h"
#include "bms_utils.h"
#include "esp_log.h"

static state_e currentState;
static state_e lastState;
static Data_t stateData;
static errors_t stateErrors;

void stateTask (void *pvParameters){
  currentState = STATE_IDLE;
  lastState = STATE_IDLE;
  TickType_t prechargeStartTime = 0;
  while(1){
    // copy data from coretask
    copyMeasureData(&stateData,pdMS_TO_TICKS(50));
    // perform error check on state data
    ADBMSErrorCheck(&stateData);
    getErrors(&stateErrors);
    if(stateErrors.flags>0 && currentState != STATE_FAULT){
      lastState = currentState;
      currentState = STATE_FAULT;
    }

    switch(currentState){
      case(STATE_IDLE):
      // repeatedly check for safety loop close
      if(stateData.gpioStates[GPIO_IMD] && stateData.gpioStates[GPIO_AMSOK] && stateData.gpioStates[GPIO_BSPD] && stateData.gpioStates[GPIO_LATCH] && stateData.gpioStates[GPIO_AIRN]){
        lastState = currentState;
        currentState = STATE_PRECHARGE;
        //keep track of precharge start time
        prechargeStartTime = xTaskGetTickCount();
      }
      break;
      case(STATE_PRECHARGE):
      // check for precharge fail conditions: timeout or safety loop open
      if((xTaskGetTickCount() - prechargeStartTime) > PRECHARGE_TIMEOUT_MS){
        raiseError(ERR_PRECHARGE_TIMEOUT);
      }
      if(!stateData.gpioStates[GPIO_IMD] || !stateData.gpioStates[GPIO_AMSOK] || !stateData.gpioStates[GPIO_BSPD] || !stateData.gpioStates[GPIO_LATCH] || !stateData.gpioStates[GPIO_AIRN]){
        lastState = currentState;
        currentState = STATE_IDLE;
      }

      // check for precharge success: HV voltage within 95% of pack voltage
      if(0 > getPackVoltage() * 0.95){
        lastState = currentState;
        currentState = STATE_HV_ACTIVE;
        setPinState(PIN_PRECH_OK,true);
      }
      break;
      case(STATE_HV_ACTIVE):
      // if charge switch is active (connected to gnd), go into charge mode
      if(stateData.gpioStates[GPIO_CHARGE] == false){
        lastState = currentState;
        currentState = STATE_HV_ACTIVE;
      }
      break;
      case(STATE_CHARGING):
      // charge until the highest cell hits 4.0V
      break;
      case(STATE_BALANCING):
      // stop charging, open AIRs, and continue balancing until pack is donezo
      break;
      case(STATE_FAULT):
      default:
      break;
    }


    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

state_e getCurrentState(){
  return currentState;
}

void startStateTask(){
  xTaskCreatePinnedToCore(
    stateTask,
    "stateTask",
    4096,
    NULL,
    PRIO_CORETASK,
    NULL,
    1
  );
}