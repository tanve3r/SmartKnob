/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (SCD) SCD41 Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  SHARED
 *
 *  \brief    SCD41 Driver source file
 */

#include "scd41_driver.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "i2c_bus.h"

static i2c_master_dev_handle_t device;

static uint8_t crc8(const uint8_t *data) {
  uint8_t crc = 0xFF;
  for (int i = 0; i < 2; i++) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; bit++) crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : crc << 1;
  }
  return crc;
}

static bool command(uint16_t code) {
  const uint8_t data[2] = {static_cast<uint8_t>(code >> 8), static_cast<uint8_t>(code)};
  return i2c_master_transmit(device, data, sizeof(data), 100) == ESP_OK;
}

/// Reads `words` 16-bit values, each protected by a CRC byte.
static bool readWords(uint16_t code, uint16_t *out, int words) {
  uint8_t raw[9];
  if (!command(code)) return false;
  vTaskDelay(pdMS_TO_TICKS(2));
  if (i2c_master_receive(device, raw, words * 3, 100) != ESP_OK) return false;
  for (int i = 0; i < words; i++) {
    if (crc8(&raw[i * 3]) != raw[i * 3 + 2]) return false;
    out[i] = (raw[i * 3] << 8) | raw[i * 3 + 1];
  }
  return true;
}

bool scd41DriverInit() {
  if (!i2cBusProbe(0x62)) return false;
  device = i2cBusAdd(0x62);
  command(0x3F86);  // stop, in case a previous run left it measuring
  vTaskDelay(pdMS_TO_TICKS(500));
  return command(0x21B1);
}

bool scd41DriverRead(uint16_t &co2ppm) {
  if (!device) return false;
  uint16_t status;
  if (!readWords(0xE4B8, &status, 1) || (status & 0x07FF) == 0) return false;
  uint16_t values[3];
  if (!readWords(0xEC05, values, 3) || values[0] == 0) return false;
  co2ppm = values[0];
  return true;
}
