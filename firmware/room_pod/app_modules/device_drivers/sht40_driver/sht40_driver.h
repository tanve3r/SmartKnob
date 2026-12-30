/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (SHT) SHT40 Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Public definitions and declarations for the SHT40 Driver module
 */

#pragma once

/// Returns false if no SHT40 answers at 0x44.
bool sht40DriverInit();
bool sht40DriverRead(float &celsius, float &humidity);
