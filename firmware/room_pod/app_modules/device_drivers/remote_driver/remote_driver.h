/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (REM) Remote Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Public definitions and declarations for the Remote Driver module
 */

#pragma once
// Learns and replays fan-remote keys, over infrared or 433 MHz fixed-code radio.
#include <stdint.h>

#include "knobcore.h"

void remoteDriverInit();
/// Blocks until the key is pressed on the original remote, or times out.
bool remoteDriverLearn(uint8_t key, knob::Medium medium, uint32_t timeoutMs);
bool remoteDriverSend(uint8_t key);
uint16_t remoteDriverLearnedMask();
