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
 *  \brief    Public definitions and declarations for the OLED Driver module
 */

#pragma once

/// SSD1306 128x64 as 8 text rows of 21 characters.
bool oledDriverInit();
void oledDriverClear();
void oledDriverText(int row, const char *text);
void oledDriverFlush();
