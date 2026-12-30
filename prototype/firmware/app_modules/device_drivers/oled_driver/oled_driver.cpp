/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (OLD) OLED Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    OLED Driver source file
 */

#include "oled_driver.h"

#include <stdint.h>
#include <string.h>

#include "i2c_bus.h"

#define PROGMEM
#include "glcdfont.c"

static i2c_master_dev_handle_t device;
static uint8_t frame[1024];

static void commands(const uint8_t *list, int count) {
  uint8_t data[32];
  data[0] = 0x00;
  memcpy(data + 1, list, count);
  i2c_master_transmit(device, data, count + 1, 100);
}

bool oledDriverInit() {
  if (!i2cBusProbe(0x3C)) return false;
  device = i2cBusAdd(0x3C);
  static const uint8_t init[] = {0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40, 0x8D, 0x14, 0x20, 0x00, 0xA1,
                                 0xC8, 0xDA, 0x12, 0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF};
  commands(init, sizeof(init));
  oledDriverClear();
  oledDriverFlush();
  return true;
}

void oledDriverClear() { memset(frame, 0, sizeof(frame)); }

void oledDriverText(int row, const char *text) {
  if (row < 0 || row > 7) return;
  for (int col = 0; col < 21 && text[col]; col++) {
    const uint8_t c = static_cast<uint8_t>(text[col]);
    memcpy(&frame[row * 128 + col * 6], &font[c * 5], 5);
  }
}

void oledDriverFlush() {
  if (!device) return;
  static const uint8_t window[] = {0x21, 0x00, 0x7F, 0x22, 0x00, 0x07};
  commands(window, sizeof(window));
  static uint8_t data[1025];
  data[0] = 0x40;
  memcpy(data + 1, frame, sizeof(frame));
  i2c_master_transmit(device, data, sizeof(data), 200);
}
