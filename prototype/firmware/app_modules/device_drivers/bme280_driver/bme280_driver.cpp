/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (BME) BME280 Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    BME280 Driver source file
 */

#include "bme280_driver.h"

#include <string.h>

#include "bme280.h"
#include "esp_rom_sys.h"
#include "i2c_bus.h"

static i2c_master_dev_handle_t device;
static struct bme280_dev sensor;
static bool present = false;

static BME280_INTF_RET_TYPE readRegs(uint8_t reg, uint8_t *data, uint32_t len, void *) {
  return i2c_master_transmit_receive(device, &reg, 1, data, len, 100) == ESP_OK ? 0 : -1;
}

static BME280_INTF_RET_TYPE writeRegs(uint8_t reg, const uint8_t *data, uint32_t len, void *) {
  uint8_t frame[32];
  if (len + 1 > sizeof(frame)) return -1;
  frame[0] = reg;
  memcpy(frame + 1, data, len);
  return i2c_master_transmit(device, frame, len + 1, 100) == ESP_OK ? 0 : -1;
}

static void delayUs(uint32_t us, void *) { esp_rom_delay_us(us); }

bool bme280DriverInit() {
  uint8_t address = 0x76;
  if (!i2cBusProbe(address)) address = 0x77;
  if (!i2cBusProbe(address)) return false;
  device = i2cBusAdd(address);
  sensor.intf = BME280_I2C_INTF;
  sensor.intf_ptr = &device;
  sensor.read = readRegs;
  sensor.write = writeRegs;
  sensor.delay_us = delayUs;
  if (bme280_init(&sensor) != BME280_OK) return false;

  struct bme280_settings settings = {};
  settings.osr_h = BME280_OVERSAMPLING_1X;
  settings.osr_p = BME280_OVERSAMPLING_1X;
  settings.osr_t = BME280_OVERSAMPLING_1X;
  settings.filter = BME280_FILTER_COEFF_OFF;
  settings.standby_time = BME280_STANDBY_TIME_1000_MS;
  present = bme280_set_sensor_settings(BME280_SEL_ALL_SETTINGS, &settings, &sensor) == BME280_OK &&
            bme280_set_sensor_mode(BME280_POWERMODE_NORMAL, &sensor) == BME280_OK;
  return present;
}

bool bme280DriverRead(float &temperatureC, float &humidity, float &pressureHpa) {
  struct bme280_data data;
  if (!present || bme280_get_sensor_data(BME280_ALL, &data, &sensor) != BME280_OK) return false;
  temperatureC = data.temperature;
  humidity = data.humidity;
  pressureHpa = data.pressure / 100.0f;
  return true;
}
