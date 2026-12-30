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

void relayDriverInit();  // all off
/// Bits are knob::RelayCapA, RelayCapB and RelayBypass.
void relayDriverSet(uint8_t mask);
