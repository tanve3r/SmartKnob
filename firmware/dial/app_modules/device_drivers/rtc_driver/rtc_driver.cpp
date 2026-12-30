/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (RTC) RTC Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    RTC Driver source file
 */

#include "rtc_driver.h"

#include <M5GFX.h>
#include <stdint.h>

#include "board_config.h"

static constexpr int Address = 0x51;
static constexpr uint8_t Seconds = 0x02;

static int fromBcd(uint8_t value) { return (value >> 4) * 10 + (value & 0x0F); }
static uint8_t toBcd(int value) { return static_cast<uint8_t>((value / 10) << 4 | value % 10); }

void rtcDriverInit() { lgfx::i2c::init(board::InternalI2cPort, board::InternalSda, board::InternalScl); }

bool rtcDriverGet(struct tm &out) {
  uint8_t data[7];
  if (lgfx::i2c::readRegister(board::InternalI2cPort, Address, Seconds, data, sizeof(data)).has_error()) return false;
  if (data[0] & 0x80) return false;  // voltage-low flag: the time is not trustworthy
  out = {};
  out.tm_sec = fromBcd(data[0] & 0x7F);
  out.tm_min = fromBcd(data[1] & 0x7F);
  out.tm_hour = fromBcd(data[2] & 0x3F);
  out.tm_mday = fromBcd(data[3] & 0x3F);
  out.tm_mon = fromBcd(data[5] & 0x1F) - 1;
  out.tm_year = fromBcd(data[6]) + 100;  // 2000 onwards
  return true;
}

bool rtcDriverSet(const struct tm &value) {
  const uint8_t data[8] = {Seconds,
                           toBcd(value.tm_sec),
                           toBcd(value.tm_min),
                           toBcd(value.tm_hour),
                           toBcd(value.tm_mday),
                           static_cast<uint8_t>(value.tm_wday),
                           toBcd(value.tm_mon + 1),
                           toBcd(value.tm_year % 100)};
  return !lgfx::i2c::transactionWrite(board::InternalI2cPort, Address, data, sizeof(data)).has_error();
}
