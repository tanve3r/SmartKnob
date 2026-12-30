/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (FCS) Fan Controller Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  APPLICATION
 *
 *  \brief    Public definitions and declarations for the Fan Controller Service module
 */

#pragma once
// The product behaviour: manual, automatic (temperature) or scheduled speed, plus CO2 alarms.
// Runs all the time, whichever screen is open.
#include <stdint.h>

#include "knobcore.h"

enum class FanMode : uint8_t { Manual, Auto, Schedule };

struct ControllerState {
  FanMode mode;
  knob::FanType fanType;
  int level, levels, remoteLevels;
  float target;
  int rule;        // active schedule rule, or -1
  bool override_;  // the user changed the speed during a rule
  bool offOutsideRules;
  knob::Air air;
  uint16_t co2;
  bool openWindows;
  bool alarm;  // open-window alarm not yet silenced
  const char *atombergIp;
  bool waiting;  // the fan cannot be reached yet; the change will follow
};

void controllerInit();
void controllerTick();
ControllerState controllerState();

void controllerSetLevel(int level);  // in auto mode this switches to manual
void controllerSetMode(FanMode mode);
void controllerSetTarget(float celsius);
void controllerSetFanType(knob::FanType type);  // stops the fan first
void controllerSetRemoteLevels(int levels);
void controllerSetAtombergIp(const char *ip);
void controllerSetOffOutsideRules(bool off);
int controllerRules(knob::Rule *out);  // out holds knob::MaxRules
bool controllerSetRules(const knob::Rule *rules, int count);
void controllerSnooze();
/// Writes pending changes now, before a restart.
void controllerFlush();
