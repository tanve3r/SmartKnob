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
 *  \brief    Public definitions and declarations for the RTC Driver module
 */

#pragma once
// The Dial's built-in RTC8563 clock chip.
#include <time.h>

void rtcDriverInit();  // after the screen, which sets up the internal I2C bus
/// False if the chip is missing or lost power since it was last set.
bool rtcDriverGet(struct tm &out);
bool rtcDriverSet(const struct tm &value);
