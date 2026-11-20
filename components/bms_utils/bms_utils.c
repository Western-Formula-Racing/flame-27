#include <math.h>
#include "bms_utils.h"
#include "bms_types.h"
#include "coretask.h"


float getPackVoltage(){
  Data_t utilData;
  if(!copyMeasureData(&utilData,pdMS_TO_TICKS(10))){
    return 0;
  }
  float sum = 0;
  for(int m=0; m<NUM_MODULES; m++){
    for(int c=0; c<CELLS_PER_MODULE; c++){
      sum += utilData.ADBMS_cellVoltages[m][c];
    }
  }
  return sum;
}

bool getMinMaxCellVoltage(float* minV, float* maxV){
  Data_t utilData;
  if(!minV || !maxV || !copyMeasureData(&utilData,pdMS_TO_TICKS(10))){
    return false;
  }
  float lo = utilData.ADBMS_cellVoltages[0][0];
  float hi = lo;
  for(int m=0; m<NUM_MODULES; m++){
    for(int c=0; c<CELLS_PER_MODULE; c++){
      float v = utilData.ADBMS_cellVoltages[m][c];
      if(v < lo) lo = v;
      if(v > hi) hi = v;
    }
  }
  *minV = lo;
  *maxV = hi;
  return true;
}

bool getMinMaxTemp(float* minT, float* maxT){
  Data_t utilData;
  if(!minT || !maxT || !copyMeasureData(&utilData,pdMS_TO_TICKS(10))){
    return false;
  }
  float lo = 0, hi = 0;
  bool found = false;
  for(int m=0; m<NUM_MODULES; m++){
    for(int t=0; t<THERMISTORS_PER_MODULE; t++){
      float v = utilData.ADBMS_temps[m][t];
      if(isnan(v)) continue; // skip invalid readings
      if(!found){
        lo = hi = v;
        found = true;
      } else {
        if(v < lo) lo = v;
        if(v > hi) hi = v;
      }
    }
  }
  if(!found) return false;
  *minT = lo;
  *maxT = hi;
  return true;
}