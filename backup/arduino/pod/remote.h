/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (APD) Arduino Pod
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  ARDUINO_BACKUP
 *
 *  \brief    Public definitions and declarations for the Arduino Pod module
 */

#pragma once
// Learn and replay IR and 433 MHz OOK remote keys as raw pulse timings.
#include <knobcore.h>

void remoteBegin();
/// Waits for a key press on the original remote and stores it. Returns false on timeout.
bool remoteLearn(uint8_t key, knob::Medium medium, uint32_t timeoutMs);
bool remoteSend(uint8_t key);
uint16_t remoteLearnedMask();
