/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (AKN) Arduino Knob
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  ARDUINO_BACKUP
 *
 *  \brief    Arduino Knob source file
 */

// Fan control: turns a requested speed into relay, remote or network actions.
#include "app.h"

PodData pod;
knob::AirMonitor air;

static knob::CapacitorSequencer relays;
static knob::AutoController autoController;

// Remote and Wi-Fi fans get one command after the knob stops turning.
static int sentLevel = 0;
static uint32_t levelChangedAt = 0;
static constexpr uint32_t SettleMs = 600;

static knob::KeySequence keys;
static int nextKey = 0;
static uint32_t keyAt = 0;

static bool isRemote() {
  return settings.fanType == knob::FanType::IrRemote || settings.fanType == knob::FanType::RfRemote;
}

int fanLevels() { return knob::levelsFor(settings.fanType, settings.remoteLevels); }
int fanLevel() { return settings.level; }
bool podOnline() { return pod.everSeen && millis() - pod.seenAt < knob::AirMonitor::StaleMs; }

const char *fanTypeName(knob::FanType type) {
  switch (type) {
    case knob::FanType::Capacitor: return "Normal fan";
    case knob::FanType::IrRemote: return "IR remote";
    case knob::FanType::RfRemote: return "433 MHz remote";
    case knob::FanType::AtombergWifi: return "Atomberg Wi-Fi";
  }
  return "?";
}

static void changeLevel(int level) {
  level = constrain(level, 0, fanLevels());
  if (level == settings.level) return;
  settings.level = level;
  levelChangedAt = millis();
  settingsChanged();
}

void setFanLevel(int level) {
  if (settings.autoMode) setAutoMode(false);
  changeLevel(level);
}

void setAutoMode(bool on) {
  if (on == settings.autoMode) return;
  settings.autoMode = on;
  autoController.reset(settings.level);
  settingsChanged();
}

void setTarget(float celsius) {
  settings.targetC = constrain(celsius, 18.0f, 35.0f);
  settingsChanged();
}

void setFanType(knob::FanType type) {
  if (type > knob::FanType::AtombergWifi) return;
  setAutoMode(false);
  settings.fanType = type;
  settings.level = 0;
  settings.lastSpeed = 1;
  sentLevel = 0;
  keys.count = 0;
  settingsChanged();
}

void controlBegin() {
  settings.level = constrain(settings.level, 0, fanLevels());
  // Remote fans remember their own speed: do not press buttons just because we rebooted.
  sentLevel = settings.level;
  autoController.reset(settings.level);
}

static void deliver(int level) {
  if (settings.fanType == knob::FanType::AtombergWifi) {
    atombergSend(level);
  } else {
    keys = knob::planRemote(sentLevel > 0, settings.lastSpeed, level, pod.learnedMask);
    nextKey = 0;
  }
}

void controlTick() {
  const uint32_t now = millis();

  if (settings.autoMode && podOnline() && !isnan(pod.tempC)) {
    changeLevel(autoController.update(pod.tempC, settings.targetC, fanLevels(), now));
  }

  if (settings.fanType == knob::FanType::Capacitor) {
    relays.setLevel(settings.level);
  } else {
    // Electronic (BLDC) fans must always get full mains; speed goes over remote or Wi-Fi.
    relays.setLevel(knob::CapacitorSequencer::MaxLevel);
    if (settings.level != sentLevel && now - levelChangedAt >= SettleMs && nextKey >= keys.count) {
      deliver(settings.level);
      sentLevel = settings.level;
    }
  }
  if (settings.level > 0 && sentLevel == settings.level) settings.lastSpeed = settings.level;
  if (settings.fanType == knob::FanType::Capacitor) sentLevel = settings.level;

  if (nextKey < keys.count && now - keyAt >= 400) {
    podSendKey(keys.key[nextKey++]);
    keyAt = now;
  }

  const uint8_t mask = relays.update(now);
  digitalWrite(PinRelayCapA, (mask & knob::RelayCapA) ? HIGH : LOW);
  digitalWrite(PinRelayCapB, (mask & knob::RelayCapB) ? HIGH : LOW);
  digitalWrite(PinRelayBypass, (mask & knob::RelayBypass) ? HIGH : LOW);
}

// One command format for the web page, Bluetooth and MQTT.
void applyCommand(JsonObjectConst c) {
  if (c["fanType"].is<int>()) setFanType(static_cast<knob::FanType>(c["fanType"].as<int>()));
  if (c["remoteLevels"].is<int>()) {
    settings.remoteLevels = constrain(c["remoteLevels"].as<int>(), 1, 6);
    changeLevel(min<int>(settings.level, fanLevels()));
    settingsChanged();
  }
  if (c["target"].is<float>()) setTarget(c["target"]);
  if (c["auto"].is<bool>()) setAutoMode(c["auto"]);
  if (c["level"].is<int>()) setFanLevel(c["level"]);
  if (c["snooze"].is<bool>() && c["snooze"]) air.snooze(millis());
  if (c["atombergIp"].is<const char *>()) {
    settings.atombergIp = c["atombergIp"].as<String>();
    settingsChanged();
  }
  if (c["learn"].is<int>() && isRemote()) podLearn(c["learn"]);
  if (c["pair"].is<bool>() && c["pair"]) podStartPairing();

  JsonObjectConst wifi = c["wifi"];
  if (!wifi.isNull() && wifi["ssid"].is<const char *>()) {
    settings.ssid = wifi["ssid"].as<String>();
    settings.wifiPass = wifi["pass"] | "";
    settingsChanged();
    netReconnect();
  }
  JsonObjectConst mqtt = c["mqtt"];
  if (!mqtt.isNull() && mqtt["host"].is<const char *>()) {
    settings.mqttHost = mqtt["host"].as<String>();
    settings.mqttPort = mqtt["port"] | 1883;
    settings.mqttUser = mqtt["user"] | "";
    settings.mqttPass = mqtt["pass"] | "";
    settingsChanged();
    netReconnect();
  }
}

// Never include passwords here: the state is readable over Bluetooth without pairing.
void describeState(JsonObject out) {
  const uint32_t now = millis();
  out["level"] = settings.level;
  out["levels"] = fanLevels();
  out["auto"] = settings.autoMode;
  out["target"] = settings.targetC;
  out["fanType"] = static_cast<int>(settings.fanType);
  out["podOnline"] = podOnline();
  if (podOnline()) {
    if (!isnan(pod.tempC)) out["temp"] = roundf(pod.tempC * 10) / 10.0f;
    if (!isnan(pod.humidity)) out["humidity"] = roundf(pod.humidity);
  }
  if (air.state(now) != knob::Air::NoData) out["co2"] = air.co2();
  out["air"] = knob::airText(air.state(now));
  out["openWindows"] = air.openWindows(now);
  out["learned"] = pod.learnedMask;
}
