#pragma once
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// returns sum of individual cell voltages (0 if the measurement data couldn't be read)
float getPackVoltage();

// writes the lowest and highest cell voltage across all modules. Returns false (outputs untouched)
// if the measurement data couldn't be read in time.
bool getMinMaxCellVoltage(float* minV, float* maxV);

// writes the lowest and highest thermistor reading across all modules (NaN readings are skipped).
// Returns false (outputs untouched) if the data couldn't be read or no valid reading exists.
bool getMinMaxTemp(float* minT, float* maxT);

#ifdef __cplusplus
}
#endif
