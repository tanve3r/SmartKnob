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
 *  \brief    Fan Controller Service source file
 */

#include "fan_controller_service.h"

#include <string.h>

#include "clock_service.h"
#include "esp_timer.h"
#include "indicator_driver.h"
#include "room_sensors.h"
#include "settings_store.h"

static knob::AutoController autoController;
static knob::AirMonitor air;
static knob::Rule rules[knob::MaxRules];
static int ruleCount = 0;

static FanMode mode = FanMode::Manual;
static int speed = 0;
static float target = 27.0f;
static bool offOutside = true;
static constexpr int Unchecked = -2;  // re-apply the schedule even if no rule is active
static int currentRule = Unchecked;
static bool override_ = false;
static bool paused = false;
static uint32_t co2Seen = 0;

static uint32_t nowMs() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }

static int clampSpeed(int s) { return s < 0 ? 0 : (s > FanLevels ? FanLevels : s); }

void controllerInit() {
  mode = static_cast<FanMode>(settingsGet("mode", 0));
  speed = clampSpeed(settingsGet("speed", 0));
  target = settingsGet("target", 270) / 10.0f;
  offOutside = settingsGet("offout", 1);
  ruleCount = settingsGet("nrules", 0);
  if (ruleCount > knob::MaxRules || !settingsGetBlob("rules", rules, sizeof(rules))) ruleCount = 0;
  autoController.reset(speed);
}

static void setSpeedInternal(int next) {
  next = clampSpeed(next);
  if (next == speed) return;
  speed = next;
  if (mode == FanMode::Manual) settingsSet("speed", speed);
}

void controllerSetSpeed(int next) {
  if (mode == FanMode::Auto) controllerSetMode(FanMode::Manual);
  if (mode == FanMode::Schedule) override_ = true;
  setSpeedInternal(next);
  autoController.reset(speed);
}

void controllerSetFanKind(FanKind kind) {
  if (kind == fanOutputKind()) return;
  fanOutputSetKind(kind);
  speed = 0;
  settingsSet("speed", 0);
  autoController.reset(0);
  if (mode == FanMode::Schedule) override_ = true;
}

void controllerSetMode(FanMode next) {
  if (next > FanMode::Schedule || next == mode) return;
  mode = next;
  override_ = false;
  currentRule = Unchecked;
  autoController.reset(speed);
  settingsSet("mode", static_cast<uint32_t>(mode));
  if (mode == FanMode::Manual) settingsSet("speed", speed);
}

void controllerSetTarget(float celsius) {
  target = celsius < 18 ? 18 : (celsius > 35 ? 35 : celsius);
  settingsSet("target", static_cast<uint32_t>(target * 10 + 0.5f));
}

void controllerSetOffOutsideRules(bool off) {
  offOutside = off;
  currentRule = Unchecked;
  settingsSet("offout", off);
}

int controllerRules(knob::Rule *out) {
  memcpy(out, rules, sizeof(rules));
  return ruleCount;
}

bool controllerSetRules(const knob::Rule *next, int count) {
  if (count < 0 || count > knob::MaxRules) return false;
  memset(rules, 0, sizeof(rules));
  memcpy(rules, next, count * sizeof(knob::Rule));
  ruleCount = count;
  currentRule = Unchecked;
  override_ = false;
  settingsSetBlob("rules", rules, sizeof(rules));
  settingsSet("nrules", ruleCount);
  return true;
}

void controllerSnooze() { air.snooze(nowMs()); }
void controllerPause(bool on) { paused = on; }

static void automate(uint32_t now) {
  const float room = roomSensors().temperature();
  if (mode == FanMode::Auto) {
    if (!isnan(room)) setSpeedInternal(autoController.update(room, target, FanLevels, now));
    return;
  }
  if (mode != FanMode::Schedule) return;
  struct tm local;
  if (!clockLocal(local)) return;  // keep the current speed until the clock is set
  const int rule = knob::activeRule(rules, ruleCount, local.tm_wday, local.tm_hour * 60 + local.tm_min);
  if (rule != currentRule) {
    currentRule = rule;
    override_ = false;  // a new window takes over again
    autoController.reset(speed);
    if (rule < 0 && offOutside) setSpeedInternal(0);
  }
  if (rule < 0 || override_) return;
  const knob::Rule &r = rules[rule];
  if (r.action == knob::RuleAction::Off) setSpeedInternal(0);
  else if (r.action == knob::RuleAction::FixedSpeed) setSpeedInternal(r.speed);
  else if (!isnan(room)) setSpeedInternal(autoController.update(room, r.targetCx10 / 10.0f, FanLevels, now));
}

void controllerTick() {
  const uint32_t now = nowMs();
  const RoomReading &room = roomSensors();
  if (room.co2Count != co2Seen) {
    co2Seen = room.co2Count;
    air.addReading(room.co2, now);
  }
  if (air.beepDue(now)) indicatorDriverBeep(3);
  if (paused) return;

  automate(now);
  fanOutputSet(speed);

  const knob::Air state = air.state(now);
  indicatorDriverLed(Led::Green, state == knob::Air::Good);
  indicatorDriverLed(Led::Orange, state == knob::Air::Stuffy);
  indicatorDriverLed(Led::Red, state == knob::Air::Poor || state == knob::Air::Dangerous);
  indicatorDriverLed(Led::White, (now / 1000) % 2);
}

ControllerState controllerState() {
  const uint32_t now = nowMs();
  struct tm local;
  return {mode,         speed, target, mode == FanMode::Schedule && currentRule >= 0 ? currentRule : -1,
          override_,    offOutside,    clockLocal(local),
          air.state(now), air.openWindows(now), air.openWindows(now) && !air.snoozed(now)};
}
