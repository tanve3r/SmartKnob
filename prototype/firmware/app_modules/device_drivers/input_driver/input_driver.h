/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (INP) Input Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Public definitions and declarations for the Input Driver module
 */

#pragma once
#include "driver/gpio.h"

void inputDriverInit();  // encoder and buttons; installs the GPIO ISR service
int inputDriverEncoderSteps();  // total detents turned since start
bool inputDriverDown(gpio_num_t button);
