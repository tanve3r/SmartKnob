/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (DSB) Ds18b20 Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Ds18b20 Driver source file
 */

// Single DS18B20 on a bit-banged 1-Wire bus.
#include "ds18b20_driver.h"

#include <stdint.h>

#include "board_config.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"

static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;

static void writeBit(int bit) {
  portENTER_CRITICAL(&lock);
  gpio_set_level(board::Ds18b20, 0);
  esp_rom_delay_us(bit ? 6 : 60);
  gpio_set_level(board::Ds18b20, 1);
  esp_rom_delay_us(bit ? 64 : 10);
  portEXIT_CRITICAL(&lock);
}

static int readBit() {
  portENTER_CRITICAL(&lock);
  gpio_set_level(board::Ds18b20, 0);
  esp_rom_delay_us(3);
  gpio_set_level(board::Ds18b20, 1);
  esp_rom_delay_us(10);
  const int bit = gpio_get_level(board::Ds18b20);
  portEXIT_CRITICAL(&lock);
  esp_rom_delay_us(53);
  return bit;
}

static void writeByte(uint8_t value) {
  for (int i = 0; i < 8; i++) writeBit((value >> i) & 1);
}

static uint8_t readByte() {
  uint8_t value = 0;
  for (int i = 0; i < 8; i++) value |= readBit() << i;
  return value;
}

static bool reset() {
  gpio_set_level(board::Ds18b20, 0);
  esp_rom_delay_us(480);
  portENTER_CRITICAL(&lock);
  gpio_set_level(board::Ds18b20, 1);
  esp_rom_delay_us(70);
  const bool present = gpio_get_level(board::Ds18b20) == 0;
  portEXIT_CRITICAL(&lock);
  esp_rom_delay_us(410);
  return present;
}

void ds18b20DriverInit() {
  gpio_config_t config = {};
  config.pin_bit_mask = 1ULL << board::Ds18b20;
  config.mode = GPIO_MODE_INPUT_OUTPUT_OD;
  config.pull_up_en = GPIO_PULLUP_ENABLE;
  gpio_config(&config);
  gpio_set_level(board::Ds18b20, 1);
}

bool ds18b20DriverStart() {
  if (!reset()) return false;
  writeByte(0xCC);  // skip ROM: only one sensor
  writeByte(0x44);
  return true;
}

bool ds18b20DriverRead(float &temperatureC) {
  if (!reset()) return false;
  writeByte(0xCC);
  writeByte(0xBE);
  uint8_t data[9];
  uint8_t crc = 0;
  for (auto &b : data) b = readByte();
  for (int i = 0; i < 8; i++) {
    uint8_t byte = data[i];
    for (int bit = 0; bit < 8; bit++) {
      const uint8_t mix = (crc ^ byte) & 1;
      crc >>= 1;
      if (mix) crc ^= 0x8C;
      byte >>= 1;
    }
  }
  if (crc != data[8] || (data[4] & 0x1F) != 0x1F) return false;
  temperatureC = static_cast<int16_t>((data[1] << 8) | data[0]) / 16.0f;
  return true;
}
