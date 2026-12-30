/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (DS3) DS3231 Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    DS3231 Driver source file
 */

#include "ds3231_driver.h"

#include <stdint.h>

#include "i2c_bus.h"

static i2c_master_dev_handle_t device;

static bool ready() {
  if (!i2cBusProbe(0x68)) return false;
  if (!device) device = i2cBusAdd(0x68);
  return true;
}

bool ds3231DriverGet(struct tm &out) {
  if (!ready()) return false;
  const uint8_t reg = 0;
  uint8_t r[7];
  if (i2c_master_transmit_receive(device, &reg, 1, r, sizeof(r), 100) != ESP_OK) return false;
  auto bcd = [](uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); };
  out = {};
  out.tm_sec = bcd(r[0] & 0x7F);
  out.tm_min = bcd(r[1]);
  out.tm_hour = bcd(r[2] & 0x3F);
  out.tm_mday = bcd(r[4]);
  out.tm_mon = bcd(r[5] & 0x1F) - 1;
  out.tm_year = bcd(r[6]) + 100;
  return out.tm_mday >= 1 && out.tm_mon >= 0 && out.tm_mon < 12;
}

bool ds3231DriverSet(const struct tm &value) {
  if (!ready()) return false;
  auto bcd = [](int v) { return static_cast<uint8_t>(((v / 10) << 4) | (v % 10)); };
  const uint8_t frame[8] = {0x00,
                            bcd(value.tm_sec),
                            bcd(value.tm_min),
                            bcd(value.tm_hour),
                            bcd(value.tm_wday + 1),
                            bcd(value.tm_mday),
                            bcd(value.tm_mon + 1),
                            bcd(value.tm_year % 100)};
  return i2c_master_transmit(device, frame, sizeof(frame), 100) == ESP_OK;
}
