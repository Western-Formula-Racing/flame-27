#include "can.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "config.h"
#include "esp_log.h"
#include "can/WFRCanModule.hpp"
#include "bms_data.h"
#include "bms_utils.h"
#include "statetask.h"

CanStack gCanStack;
static const char* TAG = "can";
static ADBMSData_t canAdbmsData;
static GPIOData_t canGpioData;
//static ADCData_t canAdcData;

void canRxTask(void* pvParameters){
  while(true){
    //block up to 1ms, recieve CAN frame and decode.
    gCanStack.can().receiveAnyAndUpdate(1);
  }
}


#if NUM_MODULES > 5
#error "CAN messages are only defined for up to 5 modules"
#endif

template <typename T>
static void sendMsg(const T& msg){
  CanError err = gCanStack.can().send(msg);
  if (err != CanError::Ok) {
    ESP_LOGE(TAG, "Send failed: %d", static_cast<int>(err));
  }
}

// cell voltage for module index m, cell index c (0 based); 0 if the cell isn't populated
static inline float cv(int m, int c){
  return (c < CELLS_PER_MODULE) ? canAdbmsData.ADBMS_cellVoltages[m][c] : 0.0f;
}

// Pack and send one module's voltage messages (V1..V7, 4 cells each, V7 has 2).
// A message is only sent if CELLS_PER_MODULE reaches at least its first cell.
#define SEND_MODULE_VOLTS(M)                                                          \
  do {                                                                                \
    const int i = (M) - 1;                                                            \
    sendMsg(MOBOM##M##V1Message{ .m##M##Cell1 = cv(i,0),  .m##M##Cell2 = cv(i,1),     \
                                 .m##M##Cell3 = cv(i,2),  .m##M##Cell4 = cv(i,3) });  \
    if (CELLS_PER_MODULE > 4)                                                         \
      sendMsg(MOBOM##M##V2Message{ .m##M##Cell5 = cv(i,4),  .m##M##Cell6 = cv(i,5),   \
                                   .m##M##Cell7 = cv(i,6),  .m##M##Cell8 = cv(i,7) });\
    if (CELLS_PER_MODULE > 8)                                                         \
      sendMsg(MOBOM##M##V3Message{ .m##M##Cell9 = cv(i,8),  .m##M##Cell10 = cv(i,9),  \
                                   .m##M##Cell11 = cv(i,10), .m##M##Cell12 = cv(i,11) }); \
    if (CELLS_PER_MODULE > 12)                                                        \
      sendMsg(MOBOM##M##V4Message{ .m##M##Cell13 = cv(i,12), .m##M##Cell14 = cv(i,13),\
                                   .m##M##Cell15 = cv(i,14), .m##M##Cell16 = cv(i,15) }); \
    if (CELLS_PER_MODULE > 16)                                                        \
      sendMsg(MOBOM##M##V5Message{ .m##M##Cell17 = cv(i,16), .m##M##Cell18 = cv(i,17),\
                                   .m##M##Cell19 = cv(i,18), .m##M##Cell20 = cv(i,19) }); \
    if (CELLS_PER_MODULE > 20)                                                        \
      sendMsg(MOBOM##M##V6Message{ .m##M##Cell21 = cv(i,20), .m##M##Cell22 = cv(i,21),\
                                   .m##M##Cell23 = cv(i,22), .m##M##Cell24 = cv(i,23) }); \
    if (CELLS_PER_MODULE > 24)                                                        \
      sendMsg(MOBOM##M##V7Message{ .m##M##Cell25 = cv(i,24), .m##M##Cell26 = cv(i,25) }); \
  } while (0)

// thermistor temp for module index m, thermistor index t (0 based); 0 if not populated
static inline float tv(int m, int t){
  return (t < THERMISTORS_PER_MODULE) ? canAdbmsData.ADBMS_temps[m][t] : 0.0f;
}

// Pack and send one module's temperature messages (T1..T5, 4 thermistors each).
// A message is only sent if THERMISTORS_PER_MODULE reaches its first thermistor.
#define SEND_MODULE_TEMPS(M)                                                            \
  do {                                                                                  \
    const int i = (M) - 1;                                                              \
    sendMsg(MOBOM##M##T1Message{ .m##M##Therm1 = tv(i,0),  .m##M##Therm2 = tv(i,1),     \
                                 .m##M##Therm3 = tv(i,2),  .m##M##Therm4 = tv(i,3) });  \
    if (THERMISTORS_PER_MODULE > 4)                                                     \
      sendMsg(MOBOM##M##T2Message{ .m##M##Therm5 = tv(i,4),  .m##M##Therm6 = tv(i,5),   \
                                   .m##M##Therm7 = tv(i,6),  .m##M##Therm8 = tv(i,7) });\
    if (THERMISTORS_PER_MODULE > 8)                                                     \
      sendMsg(MOBOM##M##T3Message{ .m##M##Therm9 = tv(i,8),  .m##M##Therm10 = tv(i,9),  \
                                   .m##M##Therm11 = tv(i,10), .m##M##Therm12 = tv(i,11) }); \
    if (THERMISTORS_PER_MODULE > 12)                                                    \
      sendMsg(MOBOM##M##T4Message{ .m##M##Therm13 = tv(i,12), .m##M##Therm14 = tv(i,13),\
                                   .m##M##Therm15 = tv(i,14), .m##M##Therm16 = tv(i,15) }); \
    if (THERMISTORS_PER_MODULE > 16)                                                    \
      sendMsg(MOBOM##M##T5Message{ .m##M##Therm17 = tv(i,16), .m##M##Therm18 = tv(i,17),\
                                   .m##M##Therm19 = tv(i,18), .m##M##Therm20 = tv(i,19) }); \
  } while (0)

static void sendModuleTemps(){
#if NUM_MODULES >= 1
  SEND_MODULE_TEMPS(1);
#endif
#if NUM_MODULES >= 2
  SEND_MODULE_TEMPS(2);
#endif
#if NUM_MODULES >= 3
  SEND_MODULE_TEMPS(3);
#endif
#if NUM_MODULES >= 4
  SEND_MODULE_TEMPS(4);
#endif
#if NUM_MODULES >= 5
  SEND_MODULE_TEMPS(5);
#endif
}

static void sendModuleVoltages(){
#if NUM_MODULES >= 1
  SEND_MODULE_VOLTS(1);
#endif
#if NUM_MODULES >= 2
  SEND_MODULE_VOLTS(2);
#endif
#if NUM_MODULES >= 3
  SEND_MODULE_VOLTS(3);
#endif
#if NUM_MODULES >= 4
  SEND_MODULE_VOLTS(4);
#endif
#if NUM_MODULES >= 5
  SEND_MODULE_VOLTS(5);
#endif
}

static void sendPackStatus(){
  const bool* g = canGpioData.gpioStates;
  MOBOPackStatusMessage status;
  status.gPIOBSPD    = g[GPIO_BSPD];
  status.gPIOCHARGE  = g[GPIO_CHARGE];
  status.gPIOAMS     = g[GPIO_AMS];
  status.gPIOLATCH   = g[GPIO_LATCH];
  status.gPIOHVACT   = g[GPIO_HVACT];
  status.gPIOAIRN    = g[GPIO_AIRN];
  status.gPIOIMD     = g[GPIO_IMD];
  status.gPIODRDY    = g[GPIO_DRDY];
  status.gPIORTML    = g[GPIO_RTML];
  status.gPIOTSSI    = g[GPIO_TSSI];
  status.gPIOAMSOK   = g[GPIO_AMSOK];
  status.gPIOPRECHOK = g[GPIO_PRECHOK];
  status.gPIORED     = g[GPIO_RED];
  status.gPIOGREEN   = g[GPIO_GREEN];
  status.gPIOFANEN   = g[GPIO_FANEN];
  status.bMSState    = static_cast<uint8_t>(getCurrentState());
  status.sOC         = 0; // TODO: no SOC estimate exists yet
  float packV = getPackVoltage();
  status.packVoltage = static_cast<uint8_t>(packV < 0.0f ? 0.0f : (packV > 255.0f ? 255.0f : packV)); // 1 V/bit
  sendMsg(status);
}

static void sendPackInfo(){
  MOBOPackInfoMessage packInfo;
  getMinMaxCellVoltage(&packInfo.minCellVoltage, &packInfo.maxCellVoltage);
  getMinMaxTemp(&packInfo.minTemp, &packInfo.maxTemp);

}

void canTxTask(void* pvParameters){
  TickType_t last_wake = xTaskGetTickCount();
  uint16_t count = 0;

  while(true){
    count++;
    // every 10ms

    if (count%10 == 0){
      // every 100ms
      if(readADBMSData(&canAdbmsData,pdMS_TO_TICKS(5)) && readGPIOData(&canGpioData,pdMS_TO_TICKS(5))){
        sendModuleVoltages();
        sendModuleTemps();
        sendPackStatus();
        sendPackInfo();
      }
    }
    if(count >= 100){
      //every 1s

      //reset count to 0
      count = 0;
    }
    // run every 10ms on a fixed timer
    vTaskDelayUntil(&last_wake,pdMS_TO_TICKS(10));
  }
}

bool initCAN(){
  CanStackConfig canCfg;
  canCfg.platform = CanPlatform::EspTwai;
  canCfg.module = CanModule::MODULE_MOBO;
  canCfg.txPin = PIN_CANTX;
  canCfg.rxPin = PIN_CANRX;
  canCfg.bitrate = 500 * 1000;
  canCfg.rxQueueDepth = 32;
  canCfg.espidf.txQueueDepth = 64;

  gCanStack = CanStack::create(canCfg);

  if(!gCanStack.isValid()){
    ESP_LOGE(TAG,"Failed to create CAN stack");
    return false;
  }
  if(!gCanStack.start()){
    ESP_LOGE(TAG,"Failed to start CAN stack");
    return false;
  }
  // create can RX Task:
  ESP_LOGI(TAG,"Creating RX Task...");
  xTaskCreate(canRxTask, "can_rx", 4096, nullptr, 5, nullptr);
  // create can TX Task:
  ESP_LOGI(TAG,"Creating TX Task...");
  xTaskCreate(canTxTask, "can_tx", 4096, nullptr, 5, nullptr);
  return true;
}