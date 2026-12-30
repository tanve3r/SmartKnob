/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (FOA) Fan Output
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_ABSTRACTION
 *
 *  \brief    Public definitions and declarations for the Fan Output module
 */

#pragma once
// Turns a requested speed into relay, remote-key or network actions.
#include "knobcore.h"

/// `level` is what the fan was last set to; remote fans are not sent keys just because we restarted.
void fanOutputInit(knob::FanType type, int level, int lastSpeed);
void fanOutputSetType(knob::FanType type);  // the speed restarts from off
void fanOutputSetAtombergIp(const char *ip);
void fanOutputSet(int level);
void fanOutputTick();
/// True while a remote or Wi-Fi fan cannot be reached; the change is sent once it can.
bool fanOutputWaiting();
/// The speed a remote fan resumes at when switched on.
int fanOutputLastSpeed();
