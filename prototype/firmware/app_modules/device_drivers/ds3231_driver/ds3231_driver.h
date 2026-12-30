/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (DS3) DS3231 Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Public definitions and declarations for the DS3231 Driver module
 */

#pragma once
#include <time.h>

/// Clock kept in UTC. False if the module does not answer or holds no valid date.
bool ds3231DriverGet(struct tm &out);
bool ds3231DriverSet(const struct tm &value);
