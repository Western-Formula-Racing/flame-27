#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "can/WFRCanModule.hpp"

typedef struct {
  uint32_t dropped;
  uint32_t errors;
  uint32_t busOffs;

} canStatus_t;


bool initCan(void);
canStatus_t getCanStatus();