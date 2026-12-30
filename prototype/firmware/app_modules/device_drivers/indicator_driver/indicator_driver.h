/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (IND) Indicator Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Public definitions and declarations for the Indicator Driver module
 */

#pragma once

enum class Led { Green, Orange, Red, White };

void indicatorDriverInit();
void indicatorDriverLed(Led led, bool on);
void indicatorDriverBeep(int times);
void indicatorDriverAllOff();
