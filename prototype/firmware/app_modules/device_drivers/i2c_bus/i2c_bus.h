#pragma once
#include "driver/i2c_master.h"

void i2cBusInit();
bool i2cBusProbe(uint8_t address);
i2c_master_dev_handle_t i2cBusAdd(uint8_t address);
