#pragma once
#include <stdbool.h>
#include <stdint.h>

#define ADC_NUM_CHANNELS 4 // inputs on CH0-CH3

// Resets and configures the ADC. SPI_Setup() must have run first.
bool initADC(void);
// Latest conversion of one channel, in volts at the ADC pins (+/-1.2 V).
// Returns false (volts untouched) on a bad channel, SPI/CRC error or unexpected ADC reset.
// Call from one task only.
bool readADCChannel(uint8_t channel, float* volts);
