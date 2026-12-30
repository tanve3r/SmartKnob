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

#include <Preferences.h>

#include "app.h"

Settings settings;

static bool dirty = false;
static uint32_t dirtyAt = 0;

static String randomPassword() {
  static const char alphabet[] = "abcdefghjkmnpqrstuvwxyz23456789";
  String out;
  for (int i = 0; i < 10; i++) out += alphabet[esp_random() % (sizeof(alphabet) - 1)];
  return out;
}

static void save() {
  Preferences p;
  p.begin("knob", false);
  p.putString("ssid", settings.ssid);
  p.putString("wpass", settings.wifiPass);
  p.putString("mhost", settings.mqttHost);
  p.putString("muser", settings.mqttUser);
  p.putString("mpass", settings.mqttPass);
  p.putUShort("mport", settings.mqttPort);
  p.putUChar("fan", static_cast<uint8_t>(settings.fanType));
  p.putUChar("rlevels", settings.remoteLevels);
  p.putFloat("target", settings.targetC);
  p.putBool("auto", settings.autoMode);
  p.putUChar("level", settings.level);
  p.putUChar("last", settings.lastSpeed);
  p.putString("atom", settings.atombergIp);
  p.putBool("paired", settings.paired);
  p.putBytes("podmac", settings.podMac, sizeof(settings.podMac));
  p.putBytes("secret", settings.secret, sizeof(settings.secret));
  p.putString("webpw", settings.webPassword);
  p.end();
}

void settingsLoad() {
  Preferences p;
  p.begin("knob", false);
  settings.ssid = p.getString("ssid", "");
  settings.wifiPass = p.getString("wpass", "");
  settings.mqttHost = p.getString("mhost", "");
  settings.mqttUser = p.getString("muser", "");
  settings.mqttPass = p.getString("mpass", "");
  settings.mqttPort = p.getUShort("mport", 1883);
  settings.fanType = static_cast<knob::FanType>(p.getUChar("fan", 0));
  settings.remoteLevels = p.getUChar("rlevels", 5);
  settings.targetC = p.getFloat("target", 27.0f);
  settings.autoMode = p.getBool("auto", false);
  settings.level = p.getUChar("level", 0);
  settings.lastSpeed = p.getUChar("last", 1);
  settings.atombergIp = p.getString("atom", "");
  settings.paired = p.getBool("paired", false);
  p.getBytes("podmac", settings.podMac, sizeof(settings.podMac));
  p.getBytes("secret", settings.secret, sizeof(settings.secret));
  settings.webPassword = p.getString("webpw", "");
  p.end();
  if (settings.webPassword.length() < 8) {
    settings.webPassword = randomPassword();
    save();
  }
}

void settingsChanged() {
  dirty = true;
  dirtyAt = millis();
}

void settingsTick() {
  if (dirty && millis() - dirtyAt > 3000) {
    dirty = false;
    save();
  }
}
