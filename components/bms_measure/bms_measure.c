#include "bms_measure.h"

bool startMeasureTasks(void){
  bool ok = true;

  if(ADBMS_CONNECTED){
    ok &= xTaskCreatePinnedToCore(
      ADBMSMeasureTask,
      "adbmsMeasure",
      4096,
      NULL,
      PRIO_ADBMS_MEASURE,
      NULL,
      1
    ) == pdPASS;
  }

  ok &= xTaskCreatePinnedToCore(
    GPIOMeasureTask,
    "gpioMeasure",
    4096,
    NULL,
    PRIO_GPIO_MEASURE,
    NULL,
    1
  ) == pdPASS;

  // ADCMeasureTask isn't implemented yet, so it isn't started

  return ok;
}
