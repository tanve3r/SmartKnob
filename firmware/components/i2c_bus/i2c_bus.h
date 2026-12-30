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
 *  \brief    Public definitions and declarations for the I2c Bus module
 */

#pragma once
#include "driver/i2c_master.h"

void i2cBusInit(int sda, int scl);
bool i2cBusProbe(uint8_t address);
i2c_master_dev_handle_t i2cBusAdd(uint8_t address);
