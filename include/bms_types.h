#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "config.h"
#include "gpio.h"
#include "ADBMS6830.h"

typedef enum {
  STATE_IDLE,
  STATE_PRECHARGE,
  STATE_HV_ACTIVE,
  STATE_CHARGING,
  STATE_BALANCING,
  STATE_BALANCE_COMPLETE,
  STATE_FAULT
} state_e;

typedef enum {
  ERR_ADBMS_UV,
  ERR_ADBMS_OV,
  ERR_ADBMS_CSFLT,
  ERR_UNDERVOLT,
  ERR_OVERVOLT,
  ERR_IMBALANCE,
  ERR_CANERROR,
  ERR_CANTIMEOUT,
  ERR_PRECHARGE_TIMEOUT,
  ERR_PRECHARGE_FAIL,
  ERR_THERM_OPEN
} error_e;

typedef struct{
  uint32_t flags;
  uint16_t ADBMS_uvCellMask[NUM_MODULES]; // mask that stores errored UV cell state
  uint16_t ADBMS_ovCellMask[NUM_MODULES]; // mask that stores errored OV cell state
  uint8_t ADBMS_csFltMask[NUM_MODULES];   // mask that stores errored ADC mismatch Cells (open-wire indicator)
  uint16_t overvoltCellMask[NUM_MODULES];
  uint16_t undervoltCellMask[NUM_MODULES];
  uint16_t thermOpenMask[NUM_MODULES];    // mask of thermistors that read as open circuit
  float moduleDelta[NUM_MODULES];
  float packDelta;
} errors_t;
