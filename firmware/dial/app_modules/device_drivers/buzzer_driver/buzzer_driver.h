/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (BUZ) Buzzer Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Public definitions and declarations for the Buzzer Driver module
 */

#pragma once

void buzzerDriverInit();
/// Sounds `times` short beeps without blocking.
void buzzerDriverBeep(int hz, int times);
