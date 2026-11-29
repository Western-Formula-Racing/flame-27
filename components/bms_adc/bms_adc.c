// driver for the ADS131M06 Sigma-delta ADC

#include <stddef.h>
#include "freertos/FreeRTOS.h"
#include "bms_adc.h"
#include "driver/spi_master.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "config.h"

// SPI frames are 8 words of 24 bits: command/response, 6 channels, CRC
#define ADC_WORD_BYTES    3
#define ADC_FRAME_BYTES   (8 * ADC_WORD_BYTES)
#define ADC_CRC_OFFSET    (7 * ADC_WORD_BYTES)

// commands. The response to a command arrives in the following frame
#define ADC_CMD_NULL      0x0000 // response is the STATUS register
#define ADC_CMD_RESET     0x0011
#define ADC_CMD_WREG      0x6000 // OR with (address << 7) to write one register
#define ADC_RESET_ACK     0xFF26
#define ADC_WREG_ACK      0x4000 // OR with (address << 7)

#define ADC_REG_MODE      0x02
#define ADC_REG_CLOCK     0x03
// default with the RESET flag cleared: 24-bit words, SPI timeout enabled
#define ADC_MODE_VALUE    0x0110
// CH0-CH3 enabled, crystal oscillator on, internal 1.2V reference,
// OSR 1024 (4 kSPS with an 8.192MHz crystal), high-resolution mode
#define ADC_CLOCK_VALUE   0x0F0E

#define ADC_STATUS_RESET  (1 << 10)

// gain 1: +/-1.2V full scale over a signed 24-bit code
#define ADC_LSB_V         (1.2f / 8388608.0f)

static const char* TAG = "bms_adc";

static spi_device_handle_t adc_handle;

// CRC-16/CCITT (polynomial 0x1021, seed 0xFFFF)
static uint16_t adcCRC(const uint8_t* data, size_t length){
  uint16_t crc = 0xFFFF;
  for(size_t i = 0; i < length; i++){
    crc ^= (uint16_t)data[i] << 8;
    for(int bit = 0; bit < 8; bit++){
      crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
    }
  }
  return crc;
}

static bool adcCRCValid(const uint8_t rx[ADC_FRAME_BYTES]){
  uint16_t received = (rx[ADC_CRC_OFFSET] << 8) | rx[ADC_CRC_OFFSET + 1];
  return adcCRC(rx, ADC_CRC_OFFSET) == received;
}

// Exchanges one full frame. data is the register value for WREG, otherwise 0.
static bool adcFrame(uint16_t cmd, uint16_t data, uint8_t rx[ADC_FRAME_BYTES]){
  // 16-bit values are MSB aligned in each 24-bit word
  uint8_t tx[ADC_FRAME_BYTES] = {
    [0] = cmd >> 8,
    [1] = cmd & 0xFF,
    [ADC_WORD_BYTES] = data >> 8,
    [ADC_WORD_BYTES + 1] = data & 0xFF,
  };
  spi_transaction_t t = {
    .length = ADC_FRAME_BYTES * 8,
    .tx_buffer = tx,
    .rx_buffer = rx,
  };
  esp_err_t err = spi_device_polling_transmit(adc_handle, &t);
  if(err != ESP_OK){
    ESP_LOGE(TAG, "SPI Error (%s)", esp_err_to_name(err));
    return false;
  }
  return true;
}

// Clocks out the response to the previous command
static bool adcResponse(uint16_t* response){
  uint8_t rx[ADC_FRAME_BYTES];
  if(!adcFrame(ADC_CMD_NULL, 0, rx) || !adcCRCValid(rx)){
    return false;
  }
  *response = (rx[0] << 8) | rx[1];
  return true;
}

static bool adcWriteReg(uint8_t address, uint16_t value){
  uint8_t rx[ADC_FRAME_BYTES];
  uint16_t response;
  if(!adcFrame(ADC_CMD_WREG | (address << 7), value, rx) || !adcResponse(&response)){
    return false;
  }
  return response == (ADC_WREG_ACK | (address << 7));
}

bool initADC(void){
  spi_device_interface_config_t adc_cfg = {
    .mode = 1, // CPOL = 0, CPHA = 1
    .clock_speed_hz = 1 * 1000 * 1000, // 1MHz
    .spics_io_num = PIN_ADC_CS,
    .cs_ena_posttrans = 1, // hold CS past the last SCLK edge
    .flags = 0,
    .queue_size = 1,
  };
  ESP_ERROR_CHECK(spi_bus_add_device (SPI2_HOST, &adc_cfg, &adc_handle));

  // reset to a known state, the ADC may still be configured from before an ESP reset
  uint8_t rx[ADC_FRAME_BYTES];
  uint16_t response;
  if(!adcFrame(ADC_CMD_RESET, 0, rx)){
    return false;
  }
  esp_rom_delay_us(10); // registers need 5us to return to defaults
  if(!adcResponse(&response) || response != ADC_RESET_ACK){
    ESP_LOGE(TAG, "ADC did not acknowledge reset");
    return false;
  }

  if(!adcWriteReg(ADC_REG_MODE, ADC_MODE_VALUE) || !adcWriteReg(ADC_REG_CLOCK, ADC_CLOCK_VALUE)){
    ESP_LOGE(TAG, "Failed to configure ADC");
    return false;
  }

  esp_rom_delay_us(5000); // let the digital filters settle
  ESP_LOGI(TAG, "ADC Initialised");
  return true;
}

bool readADCChannel(uint8_t channel, float* volts){
  if(channel >= ADC_NUM_CHANNELS || volts == NULL || adc_handle == NULL){
    return false;
  }

  // Each channel buffers two samples, so after a gap in reading the first frame returns stale data.
  // Read twice back to back and keep the second.
  uint8_t rx[ADC_FRAME_BYTES];
  spi_device_acquire_bus(adc_handle, portMAX_DELAY); // lock bus for both frames
  bool ok = adcFrame(ADC_CMD_NULL, 0, rx) && adcFrame(ADC_CMD_NULL, 0, rx);
  spi_device_release_bus(adc_handle);

  if(!ok || !adcCRCValid(rx)){
    return false;
  }
  uint16_t status = (rx[0] << 8) | rx[1];
  if(status & ADC_STATUS_RESET){
    ESP_LOGE(TAG, "ADC reset unexpectedly, configuration lost");
    return false;
  }

  // channel data follows the response word, 24-bit two's complement
  const uint8_t* word = &rx[(1 + channel) * ADC_WORD_BYTES];
  int32_t code = ((int32_t)word[0] << 16) | (word[1] << 8) | word[2];
  if(code & 0x800000){
    code -= 0x1000000; // sign extend
  }
  *volts = code * ADC_LSB_V;
  return true;
}
