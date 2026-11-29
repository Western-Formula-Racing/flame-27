#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "statetask.h"
#include "bms_data.h"
#include "bms_errors.h"
#include "bms_utils.h"
#include "gpio.h"
#include "esp_log.h"

static state_e currentState;
static state_e lastState;
static ADBMSData_t adbmsData;
static GPIOData_t gpioData;
static errors_t stateErrors;

void stateTask (void *pvParameters){
  currentState = STATE_IDLE;
  lastState = STATE_IDLE;
  TickType_t prechargeStartTime = 0;
  bool haveADBMSData = false;
  while(1){
    // copy data. A failed read leaves the previous copy in place
    if(readADBMSData(&adbmsData,pdMS_TO_TICKS(50))){
      haveADBMSData = true;
    }
    // all pins read false (safety loop open) until the first successful read
    readGPIOData(&gpioData,pdMS_TO_TICKS(50));
    // perform error check on measured data
    if(haveADBMSData){
      ADBMSErrorCheck(&adbmsData);
    }
    getErrors(&stateErrors);
    if(stateErrors.flags>0 && currentState != STATE_FAULT){
      lastState = currentState;
      currentState = STATE_FAULT;
    }

    switch(currentState){
      case(STATE_IDLE):
      // repeatedly check for safety loop close. Never precharge without cell data to check
      if(haveADBMSData && gpioData.gpioStates[GPIO_IMD] && gpioData.gpioStates[GPIO_AMS] && gpioData.gpioStates[GPIO_BSPD] && gpioData.gpioStates[GPIO_LATCH] && gpioData.gpioStates[GPIO_AIRN]){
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
      if(!gpioData.gpioStates[GPIO_IMD] || !gpioData.gpioStates[GPIO_AMS] || !gpioData.gpioStates[GPIO_BSPD] || !gpioData.gpioStates[GPIO_LATCH] || !gpioData.gpioStates[GPIO_AIRN]){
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
      if(gpioData.gpioStates[GPIO_CHARGE] == false){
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
    PRIO_STATETASK,
    NULL,
    1
  );
}