#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  uint32_t dropped;
  uint32_t errors;
  uint32_t busOffs;

} canStatus_t;


bool initCAN(void);

#ifdef __cplusplus
}
#endif
