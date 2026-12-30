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
 *  \brief    Public definitions and declarations for the Arduino Knob module
 */

#pragma once
// SmartKnob firmware for the M5Stack Dial: shared state and module interfaces.
#include <Arduino.h>
#include <ArduinoJson.h>
#include <knobcore.h>

// Dial PORT.A / PORT.B pins wired to the fan-driver board (J4, J5).
constexpr int PinRelayCapA = 13;
constexpr int PinRelayCapB = 15;
constexpr int PinRelayBypass = 1;

struct Settings {
  String ssid, wifiPass;
  String mqttHost, mqttUser, mqttPass;
  uint16_t mqttPort = 1883;
  knob::FanType fanType = knob::FanType::Capacitor;
  uint8_t remoteLevels = 5;
  float targetC = 27.0f;
  bool autoMode = false;
  uint8_t level = 0;
  uint8_t lastSpeed = 1;
  String atombergIp;
  bool paired = false;
  uint8_t podMac[6] = {0};
  uint8_t secret[16] = {0};
  String webPassword;  // web page, hotspot and OTA updates
};

struct PodData {
  bool everSeen = false;
  uint32_t seenAt = 0;
  float tempC = NAN;
  float humidity = NAN;
  uint16_t learnedMask = 0;
};

extern Settings settings;
extern PodData pod;
extern knob::AirMonitor air;

// settings.cpp
void settingsLoad();
void settingsChanged();  // saved a few seconds later, to spare the flash
void settingsTick();

// control.cpp
void controlBegin();
void controlTick();
int fanLevels();
int fanLevel();
void setFanLevel(int level);  // a manual change: leaves auto mode
void setAutoMode(bool on);
void setTarget(float celsius);
void setFanType(knob::FanType type);
bool podOnline();
const char *fanTypeName(knob::FanType type);
void applyCommand(JsonObjectConst command);
void describeState(JsonObject out);

// podlink.cpp
void podBegin();
void podTick();
void podStartPairing();
bool podPairing();
void podSendKey(uint8_t key);
void podLearn(uint8_t key);
// -1 while waiting, 0 failed, 1 learned
int podLearnStatus();

// net.cpp
void netBegin();
void netTick();
void netReconnect();
void netStartHotspot();
bool netHotspot();
String netAddress();
String deviceName();
void atombergSend(int level);

// ble.cpp
void bleBegin();
void bleTick();
bool blePasskey(uint32_t &passkey);  // true while a phone is pairing

// ui.cpp
void uiBegin();
void uiTick();
