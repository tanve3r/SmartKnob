/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (I2C) I2c Bus
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  SHARED
 *
 *  \brief    I2c Bus source file
 */

#include "i2c_bus.h"

static i2c_master_bus_handle_t bus;

void i2cBusInit(int sda, int scl) {
  i2c_master_bus_config_t config = {};
  config.i2c_port = I2C_NUM_0;
  config.sda_io_num = static_cast<gpio_num_t>(sda);
  config.scl_io_num = static_cast<gpio_num_t>(scl);
  config.clk_source = I2C_CLK_SRC_DEFAULT;
  config.glitch_ignore_cnt = 7;
  config.flags.enable_internal_pullup = true;
  ESP_ERROR_CHECK(i2c_new_master_bus(&config, &bus));
}

bool i2cBusProbe(uint8_t address) { return i2c_master_probe(bus, address, 20) == ESP_OK; }

i2c_master_dev_handle_t i2cBusAdd(uint8_t address) {
  i2c_device_config_t config = {};
  config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
  config.device_address = address;
  config.scl_speed_hz = 100000;
  i2c_master_dev_handle_t device = nullptr;
  ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &config, &device));
  return device;
}
