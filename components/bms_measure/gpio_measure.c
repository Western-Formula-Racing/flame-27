#include "esp_log.h"
#include "esp_task_wdt.h"
#include "bms_measure.h"
#include "gpio.h"

static const char* TAG = "gpio_measure";

void GPIOMeasureTask(void* pxParams){
  int8_t gpioBuffer[GPIO_MAX] = {0};
  bool snapshot[GPIO_MAX];
  GPIOData_t localData = {0};
  uint8_t sampleCount = 0;
  esp_task_wdt_add(NULL);  // add task to watchdog timer, NULL = current task
  TickType_t last_wake = xTaskGetTickCount();
  while(1){
    // Each loop, read all gpio inputs. Only update GPIO state if the past X inputs are the same (0 or 1).
    if(getAllPinStates(snapshot)){
      for(int i=0; i<GPIO_MAX; i++){
        // add 1 if gpio is high, subtract 1 if gpio is low.
        gpioBuffer[i] += snapshot[i] ? 1 : -1;
        // limit to max gpio buffer or 0
        if(gpioBuffer[i] >= GPIO_DEBOUNCE_COUNT){
          gpioBuffer[i] = GPIO_DEBOUNCE_COUNT;
          localData.gpioStates[i] = true;
        } else if(gpioBuffer[i] <= 0){
          gpioBuffer[i] = 0;
          localData.gpioStates[i] = false;
        }
      }
      // don't publish until the debounce buffers have had a chance to settle
      if(sampleCount < GPIO_DEBOUNCE_COUNT){
        sampleCount++;
      }
      if(sampleCount >= GPIO_DEBOUNCE_COUNT){
        writeGPIOData(&localData,pdMS_TO_TICKS(5));
      }
    }
    // reset WDT
    esp_task_wdt_reset();
    if(xTaskDelayUntil(&last_wake, pdMS_TO_TICKS(GPIO_MEASURE_PERIOD_MS)) == pdFALSE){
      last_wake = xTaskGetTickCount();  // resync, otherwise it keeps trying to catch up
      ESP_LOGE(TAG,"Task Deadline missed!");
    }
  }
}
