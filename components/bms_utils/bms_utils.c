#include "bms_utils.h"
#include "bms_types.h"
#include "coretask.h"

double getPackVoltage(){
  Data_t bmsdata;
  if(!copyMeasureData(&bmsdata,pdMS_TO_TICKS(10))){
    return 0;
  }
  double sum = 0;
  for(int m=0; m<NUM_MODULES; m++){
    for(int c=0; c<CELLS_PER_MODULE; c++){
      sum += bmsdata.ADBMS_cellVoltages[m][c];
    }
  }
  return sum;
}