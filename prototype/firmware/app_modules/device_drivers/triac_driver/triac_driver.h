/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (TRI) TRIAC Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Public definitions and declarations for the TRIAC Driver module
 */

#pragma once
#include <stdint.h>

/// Phase-angle control of the mains board TRIAC (50 Hz). Call after inputDriverInit().
void triacDriverInit();
void triacDriverSet(int percent);
int triacDriverPercent();
uint32_t triacDriverZeroCrossCount();
