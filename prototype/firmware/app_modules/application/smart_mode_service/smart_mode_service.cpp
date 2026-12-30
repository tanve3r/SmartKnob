/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (SMS) Smart Mode Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  APPLICATION
 *
 *  \brief    Smart Mode Service source file
 */

#include "smart_mode_service.h"

#include <stdio.h>

#include "fan_controller_service.h"
#include "knobcore.h"
#include "room_sensors.h"
#include "screen.h"

// Turn changes the target (auto) or the speed; press changes mode, or silences the air alarm.
void smartModeStep(const Input &in) {
  ControllerState c = controllerState();
  if (in.turn) {
    if (c.mode == FanMode::Auto) controllerSetTarget(c.target + 0.5f * in.turn);
    else controllerSetSpeed(c.speed + in.turn);
  }
  if (in.select) {
    if (c.alarm) controllerSnooze();
    else controllerSetMode(static_cast<FanMode>((static_cast<int>(c.mode) + 1) % 3));
  }
  c = controllerState();

  static const char *const modes[] = {"manual", "auto", "schedule"};
  const RoomReading &room = roomSensors();
  char l0[24], l1[24], l2[24];
  snprintf(l0, sizeof(l0), "room %.1f set %.1f", room.temperature(), c.target);
  snprintf(l1, sizeof(l1), "speed %d/%d %s", c.speed, FanLevels,
           c.mode == FanMode::Schedule && !c.timeKnown ? "no clock" : modes[static_cast<int>(c.mode)]);
  if (room.co2) snprintf(l2, sizeof(l2), "CO2 %u %s", room.co2, knob::airText(c.air));
  else snprintf(l2, sizeof(l2), "CO2 sensor missing");
  const char *lines[] = {l0, l1, l2,
                         c.openWindows ? "OPEN THE WINDOWS!"
                                       : (c.mode == FanMode::Auto ? "turn=temp press=mode" : "turn=fan press=mode")};
  screenShow("Smart mode", lines, 4);
}
