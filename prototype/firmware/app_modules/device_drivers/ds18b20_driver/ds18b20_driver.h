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
 *  \brief    Public definitions and declarations for the Ds18b20 Driver module
 */

#pragma once

void ds18b20DriverInit();
/// Starts a conversion; the result is ready 750 ms later. False if no sensor answers.
bool ds18b20DriverStart();
bool ds18b20DriverRead(float &temperatureC);
