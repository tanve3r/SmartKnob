/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (SCD) SCD41 Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  SHARED
 *
 *  \brief    Public definitions and declarations for the SCD41 Driver module
 */

#pragma once
#include <stdint.h>

/// Starts periodic measurement (one reading every 5 s). False if no SCD41 answers.
bool scd41DriverInit();
/// True when a new CO2 reading was fetched.
bool scd41DriverRead(uint16_t &co2ppm);
