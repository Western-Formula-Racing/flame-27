#pragma once
#include "bms_types.h"

// Must be called once before any task that raises or reads errors is started
void initErrors(void);

// Run all data-driven checks against a measurement snapshot (called by coretask)
void ADBMSErrorCheck(const Data_t* data);

// Raise a single error from any task (e.g. CAN timeout). Mutex protected, do not call from an ISR
void raiseError(error_e err);

// Copy the current error state into out. Returns false if the lock could not be taken
bool getErrors(errors_t* out);

void clearAllErrors(void);
