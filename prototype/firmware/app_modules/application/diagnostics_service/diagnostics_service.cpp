/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (DIA) Diagnostics Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  APPLICATION
 *
 *  \brief    Diagnostics Service source file
 */

#include "diagnostics_service.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "ble_service.h"
#include "clock_service.h"
#include "ds3231_driver.h"
#include "esp_timer.h"
#include "fan_controller_service.h"
#include "fan_output.h"
#include "i2c_bus.h"
#include "indicator_driver.h"
#include "knobcore.h"
#include "ota_service.h"
#include "room_sensors.h"
#include "screen.h"
#include "triac_driver.h"
#include "wifi_service.h"

static int64_t nowUs() { return esp_timer_get_time(); }

void diagI2cScan(const Input &) {
  static int64_t at = 0;
  static char found[64];
  if (nowUs() - at > 2000000) {
    at = nowUs();
    int used = 0;
    found[0] = 0;
    for (uint8_t a = 8; a < 120 && used < 56; a++) {
      if (i2cBusProbe(a)) used += snprintf(found + used, sizeof(found) - used, "%02x ", a);
    }
  }
  const char *lines[] = {found[0] ? found : "nothing found", "3c OLED  76/77 BME", "68 RTC   57 EEPROM",
                         "62 CO2"};
  screenShow("I2C devices", lines, 4);
}

void diagSensors(const Input &) {
  const RoomReading &r = roomSensors();
  char bme[24], probe[24], co2[24], clock[24];
  if (r.haveBme) snprintf(bme, sizeof(bme), "BME %.1fC %.0f%% %.0f", r.bmeC, r.humidity, r.pressure);
  else snprintf(bme, sizeof(bme), "BME280 none");
  snprintf(probe, sizeof(probe), "DS18B20 %.1f C", r.probeC);
  if (r.haveScd) snprintf(co2, sizeof(co2), "CO2 %u ppm", r.co2);
  else snprintf(co2, sizeof(co2), "SCD41 none");
  struct tm parts, local;
  if (!ds3231DriverGet(parts)) snprintf(clock, sizeof(clock), "RTC none");
  else if (clockLocal(local)) strftime(clock, sizeof(clock), "%d-%m %H:%M:%S", &local);
  else snprintf(clock, sizeof(clock), "RTC not set");
  const char *lines[] = {bme, probe, co2, clock};
  screenShow("Sensors", lines, 4);
}

void diagIndicators(const Input &in) {
  static int which = 0;
  which = (which + in.turn + 400) % 4;
  static const char *names[] = {"green GPIO10", "orange GPIO11", "red GPIO12", "white GPIO13"};
  for (int i = 0; i < 4; i++) indicatorDriverLed(static_cast<Led>(i), i == which);
  if (in.select) indicatorDriverBeep(1);
  const char *lines[] = {names[which], "turn = next LED", "press = beep"};
  screenShow("LEDs and buzzer", lines, 3);
}

void diagKnob(const Input &in) {
  static int turns = 0, presses = 0;
  turns += in.turn;
  presses += in.select;
  char a[24], b[24];
  snprintf(a, sizeof(a), "turns %d", turns);
  snprintf(b, sizeof(b), "presses %d", presses);
  const char *lines[] = {a, b, "BTN = back"};
  screenShow("Knob and buttons", lines, 3);
}

// Learn the fan's IR remote; learned keys are used by smart mode for BLDC fans.
void diagRemote(const Input &in) {
  static int key = 0;
  static const char *message = "press = learn";
  if (in.turn) {
    key = ((key + in.turn) % knob::KeyCount + knob::KeyCount) % knob::KeyCount;
    message = (fanOutputLearnedMask() & (1u << key)) ? "press = send" : "press = learn";
  }
  if (in.select) {
    if (fanOutputLearnedMask() & (1u << key)) {
      message = fanOutputSendKey(key) ? "sent (turn, press)" : "send failed";
    } else {
      const char *wait[] = {knob::keyName(key), "point remote at RX", "and press that key"};
      screenShow("Learning...", wait, 3);
      message = fanOutputLearn(key, 15000) ? "learned!" : "nothing received";
    }
  }
  char name[32];
  snprintf(name, sizeof(name), "%s%s", knob::keyName(key),
           (fanOutputLearnedMask() & (1u << key)) ? " (learned)" : "");
  const char *lines[] = {name, message, "turn = next key"};
  screenShow("IR remote", lines, 3);
}

void diagFanSteps(const Input &in) {
  if (in.turn) fanOutputSet(fanOutputLevel() + in.turn);
  char a[24], b[24];
  snprintf(a, sizeof(a), "speed %d of %d", fanOutputLevel(), FanLevels);
  const uint8_t mask = fanOutputRelays();
  snprintf(b, sizeof(b), "relays %s%s%s", mask & 1 ? "1 " : "", mask & 2 ? "2 " : "", mask & 4 ? "3" : "");
  const char *lines[] = {a, b, fanOutputKind() == FanKind::IrRemote ? "sends IR keys" : "relays + TRIAC"};
  screenShow("Fan speed", lines, 3);
}

void diagTriac(const Input &in) {
  static int64_t at = 0;
  static uint32_t last = 0, perSecond = 0;
  if (in.turn) triacDriverSet(triacDriverPercent() + in.turn * 5);
  if (nowUs() - at >= 1000000) {
    perSecond = (triacDriverZeroCrossCount() - last) * 1000000LL / (nowUs() - at);
    last = triacDriverZeroCrossCount();
    at = nowUs();
  }
  char a[24], b[24];
  snprintf(a, sizeof(a), "power %d %%", triacDriverPercent());
  snprintf(b, sizeof(b), "zero cross %lu/s", static_cast<unsigned long>(perSecond));
  const char *lines[] = {a, b, perSecond > 80 && perSecond < 130 ? "mains detected" : "no mains board"};
  screenShow("TRIAC (mains board)", lines, 3);
}

void diagRadio(const Input &) {
  static const char *const states[] = {"not set up", "connecting...", "connected", "failed"};
  const WifiInfo wifi = wifiServiceInfo();
  char a[40], b[24];
  snprintf(a, sizeof(a), "Wi-Fi %s", states[static_cast<int>(wifi.state)]);
  snprintf(b, sizeof(b), "%s", wifi.ip[0] ? wifi.ip : (wifi.error[0] ? wifi.error : "set up from the app"));
  const char *lines[] = {bleServiceConnected() ? "BLE: app connected" : "BLE: SmartKnob-POC", a, b,
                         otaServiceVersion()};
  screenShow("Wi-Fi and Bluetooth", lines, 4);
}

void diagFanKind(const Input &in) {
  if (in.turn || in.select) {
    controllerSetFanKind(fanOutputKind() == FanKind::Ordinary ? FanKind::IrRemote : FanKind::Ordinary);
  }
  const char *lines[] = {fanOutputKind() == FanKind::IrRemote ? "> IR remote (BLDC)" : "> Ordinary fan",
                         "press = change", "BTN = back"};
  screenShow("Fan type", lines, 3);
}
