#include "can.h"
#include "config.h"
#include "esp_log.h"

CanStack gCanStack;
static const char* TAG = "can";

void canRxTask(void* pvParameters){
  while(true){
    //block up to 1ms, recieve CAN frame and decode.
    gCanStack.can().receiveAnyAndUpdate(1);
  }
}


void canTxTask(void* pvParameters){
  TickType_t last_wake = xTaskGetTickCount();
  uint16_t count = 0;
  while(true){
    count++;
    // every 10ms

    if (count%10){
      // every 100ms
    }
    if(count >= 100){
      //every 1s

      //reset count to 0
      count = 0;
    }
    // run every 10ms on a fixed timer
    vTaskDelayUntil(&last_wake,pdMS_TO_TICKS(10));
  }
}

bool initCAN(){
  CanStackConfig canCfg;
  canCfg.platform = CanPlatform::EspTwai;
  canCfg.module = CanModule::MODULE_BMS;
  canCfg.txPin = PIN_CANTX;
  canCfg.rxPin = PIN_CANRX;
  canCfg.bitrate = 500 * 1000;
  canCfg.rxQueueDepth - 32;

  gCanStack = CanStack::create(canCfg);

  if(!gCanStack.isValid()){
    ESP_LOGE(TAG,"Failed to create CAN stack");
    return false;
  }
  if(!gCanStack.start()){
    ESP_LOGE(TAG,"Failed to start CAN stack");
    return false;
  }
  // create can RX Task:
  xTaskCreate(canRxTask, "can_rx", 4096, nullptr, 5, nullptr);
  // create can TX Task:
  xTaskCreate(canTxTask, "can_tx", 4096, nullptr, 5, nullptr);
  return true;
}

canStatus_t getCanStatus(){
  canStatus_t status;
  auto& driver = static_cast<TwaiDriver&>(gCanStack.driver());

}