/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (SHT) SHT40 Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    SHT40 Driver source file
 */

#include "sht40_driver.h"

#include <stdint.h>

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

bool sht40DriverInit() {
  if (!i2cBusProbe(0x44)) return false;
  device = i2cBusAdd(0x44);
  return true;
}

bool sht40DriverRead(float &celsius, float &humidity) {
  if (!device) return false;
  const uint8_t measure = 0xFD;  // high precision
  if (i2c_master_transmit(device, &measure, 1, 100) != ESP_OK) return false;
  vTaskDelay(pdMS_TO_TICKS(10));
  uint8_t raw[6];
  if (i2c_master_receive(device, raw, sizeof(raw), 100) != ESP_OK) return false;
  if (crc8(raw) != raw[2] || crc8(raw + 3) != raw[5]) return false;
  celsius = -45.0f + 175.0f * ((raw[0] << 8) | raw[1]) / 65535.0f;
  const float rh = -6.0f + 125.0f * ((raw[3] << 8) | raw[4]) / 65535.0f;
  humidity = rh < 0 ? 0 : (rh > 100 ? 100 : rh);
  return true;
}
