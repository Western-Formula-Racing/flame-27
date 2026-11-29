#pragma once
#include "bms_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void stateTask (void *pvParameters);
void startStateTask();
state_e getCurrentState();

#ifdef __cplusplus
}
#endif