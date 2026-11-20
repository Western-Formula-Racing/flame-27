#pragma once
#include "bms_types.h"

void stateTask (void *pvParameters);
void startStateTask();
state_e getCurrentState();
