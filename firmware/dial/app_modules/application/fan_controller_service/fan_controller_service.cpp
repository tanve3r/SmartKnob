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

#include <stdio.h>
#include <string.h>

#include "buzzer_driver.h"
#include "clock_service.h"
#include "esp_timer.h"
#include "fan_output.h"
#include "room_pod.h"
#include "settings_store.h"

static knob::AutoController autoController;
static knob::AirMonitor air;
static knob::Rule rules[knob::MaxRules];
static int ruleCount = 0;

static FanMode mode = FanMode::Manual;
static knob::FanType fanType = knob::FanType::Capacitor;
static int level = 0;
static int remoteLevels = 5;
static float target = 27.0f;
static bool offOutside = true;
static char atombergIp[16] = "";
static constexpr int Unchecked = -2;  // re-apply the schedule even if no rule is active
static int currentRule = Unchecked;
static bool override_ = false;
static uint32_t co2Seen = 0;

// Turning the ring changes values quickly, so they are written a few seconds later.
static bool dirty = false;
static uint32_t dirtyAt = 0;

static uint32_t nowMs() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }
static int levels() { return knob::levelsFor(fanType, remoteLevels); }
static int clampLevel(int value) { return value < 0 ? 0 : (value > levels() ? levels() : value); }

static void changed() {
  dirty = true;
  dirtyAt = nowMs();
}

void controllerFlush() {
  if (!dirty) return;
  dirty = false;
  settingsSet("mode", static_cast<uint32_t>(mode));
  settingsSet("speed", level);
  settingsSet("target", static_cast<uint32_t>(target * 10 + 0.5f));
  settingsSet("last", fanOutputLastSpeed());
}

void controllerInit() {
  mode = static_cast<FanMode>(settingsGet("mode", 0));
  fanType = static_cast<knob::FanType>(settingsGet("fan", 0));
  if (fanType > knob::FanType::AtombergWifi) fanType = knob::FanType::Capacitor;
  remoteLevels = settingsGet("rlevels", 5);
  level = clampLevel(settingsGet("speed", 0));
  target = settingsGet("target", 270) / 10.0f;
  offOutside = settingsGet("offout", 1);
  ruleCount = settingsGet("nrules", 0);
  if (ruleCount > knob::MaxRules || !settingsGetBlob("rules", rules, sizeof(rules))) ruleCount = 0;
  if (!settingsGetBlob("atom", atombergIp, sizeof(atombergIp))) atombergIp[0] = 0;
  autoController.reset(level);
  fanOutputInit(fanType, level, settingsGet("last", 1));
  fanOutputSetAtombergIp(atombergIp);
}

static void changeLevel(int next) {
  next = clampLevel(next);
  if (next == level) return;
  level = next;
  changed();
}

void controllerSetLevel(int next) {
  if (mode == FanMode::Auto) controllerSetMode(FanMode::Manual);
  if (mode == FanMode::Schedule) override_ = true;
  changeLevel(next);
  autoController.reset(level);
}

void controllerSetMode(FanMode next) {
  if (next > FanMode::Schedule || next == mode) return;
  mode = next;
  override_ = false;
  currentRule = Unchecked;
  autoController.reset(level);
  changed();
}

void controllerSetTarget(float celsius) {
  target = celsius < 18 ? 18 : (celsius > 35 ? 35 : celsius);
  changed();
}

void controllerSetFanType(knob::FanType type) {
  if (type == fanType || type > knob::FanType::AtombergWifi) return;
  fanType = type;
  level = 0;
  if (mode == FanMode::Auto) mode = FanMode::Manual;
  if (mode == FanMode::Schedule) override_ = true;
  autoController.reset(0);
  fanOutputSetType(type);
  settingsSet("fan", static_cast<uint32_t>(type));
  changed();
}

void controllerSetRemoteLevels(int count) {
  remoteLevels = count < 1 ? 1 : (count > 6 ? 6 : count);
  changeLevel(level);
  settingsSet("rlevels", remoteLevels);
}

void controllerSetAtombergIp(const char *ip) {
  memset(atombergIp, 0, sizeof(atombergIp));
  snprintf(atombergIp, sizeof(atombergIp), "%s", ip);
  fanOutputSetAtombergIp(atombergIp);
  settingsSetBlob("atom", atombergIp, sizeof(atombergIp));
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

static void automate(uint32_t now) {
  const float room = roomPod().online ? roomPod().tempC : NAN;
  if (mode == FanMode::Auto) {
    if (!isnan(room)) changeLevel(autoController.update(room, target, levels(), now));
    return;
  }
  if (mode != FanMode::Schedule) return;
  struct tm local;
  if (!clockLocal(local)) return;  // keep the current speed until the clock is set
  const int rule = knob::activeRule(rules, ruleCount, local.tm_wday, local.tm_hour * 60 + local.tm_min);
  if (rule != currentRule) {
    currentRule = rule;
    override_ = false;  // a new window takes over again
    autoController.reset(level);
    if (rule < 0 && offOutside) changeLevel(0);
  }
  if (rule < 0 || override_) return;
  const knob::Rule &r = rules[rule];
  if (r.action == knob::RuleAction::Off) changeLevel(0);
  else if (r.action == knob::RuleAction::FixedSpeed) changeLevel(r.speed);
  else if (!isnan(room)) changeLevel(autoController.update(room, r.targetCx10 / 10.0f, levels(), now));
}

void controllerTick() {
  const uint32_t now = nowMs();
  const RoomPod &pod = roomPod();
  if (pod.co2Count != co2Seen) {
    co2Seen = pod.co2Count;
    air.addReading(pod.co2, now);
  }
  if (air.beepDue(now)) buzzerDriverBeep(air.state(now) == knob::Air::Dangerous ? 3000 : 2200, 3);

  automate(now);
  fanOutputSet(level);
  if (dirty && now - dirtyAt > 3000) controllerFlush();
}

ControllerState controllerState() {
  const uint32_t now = nowMs();
  return {mode,
          fanType,
          level,
          levels(),
          remoteLevels,
          target,
          mode == FanMode::Schedule && currentRule >= 0 ? currentRule : -1,
          override_,
          offOutside,
          air.state(now),
          air.co2(),
          air.openWindows(now),
          air.openWindows(now) && !air.snoozed(now),
          atombergIp,
          fanOutputWaiting()};
}
