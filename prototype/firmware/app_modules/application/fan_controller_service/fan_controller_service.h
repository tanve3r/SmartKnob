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
#include "fan_output.h"
#include "knobcore.h"

enum class FanMode : uint8_t { Manual, Auto, Schedule };

struct ControllerState {
  FanMode mode;
  int speed;
  float target;
  int rule;        // active schedule rule, or -1
  bool override_;  // the user changed the speed during a rule
  bool offOutsideRules;
  bool timeKnown;
  knob::Air air;
  bool openWindows;
  bool alarm;  // open-window alarm not yet silenced
};

void controllerInit();
void controllerTick();
ControllerState controllerState();

void controllerSetSpeed(int speed);  // in auto mode this switches to manual
void controllerSetFanKind(FanKind kind);  // stops the fan first
void controllerSetMode(FanMode mode);
void controllerSetTarget(float celsius);
void controllerSetOffOutsideRules(bool off);
int controllerRules(knob::Rule *out);  // out holds knob::MaxRules
bool controllerSetRules(const knob::Rule *rules, int count);
void controllerSnooze();
/// While a hardware test screen is open the controller leaves fan and LEDs alone.
void controllerPause(bool paused);
