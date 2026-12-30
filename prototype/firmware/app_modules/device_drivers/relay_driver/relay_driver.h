/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (RLY) Relay Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Public definitions and declarations for the Relay Driver module
 */

#pragma once
#include <stdint.h>

void relayDriverInit();
void relayDriverWrite(uint8_t mask);  // bit 0 = module input IN1
