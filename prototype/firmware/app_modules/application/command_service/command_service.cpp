/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (CMD) Command Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  APPLICATION
 *
 *  \brief    Command Service source file
 */

#include "command_service.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ble_service.h"
#include "cJSON.h"
#include "clock_service.h"
#include "esp_app_desc.h"
#include "esp_mac.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "fan_controller_service.h"
#include "fan_output.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "ota_service.h"
#include "room_sensors.h"
#include "web_service.h"
#include "wifi_service.h"

struct Command {
  char json[517];
};

static QueueHandle_t queue;

static const char *const ModeNames[] = {"manual", "auto", "schedule"};
static const char *const WifiNames[] = {"none", "connecting", "connected", "failed"};

// Bluetooth callbacks run on the radio task: queue commands for the main loop.
static void onCommand(const char *json, size_t length) {
  static Command command;
  if (length >= sizeof(command.json)) return;
  memcpy(command.json, json, length);
  command.json[length] = 0;
  xQueueSend(queue, &command, 0);
}

static void sendJson(cJSON *root, void (*send)(const char *)) {
  char *text = cJSON_PrintUnformatted(root);
  if (text) send(text);
  cJSON_free(text);
  cJSON_Delete(root);
}

// Firmware bytes are written straight away, so each write is acknowledged only once it is stored.
static bool onOtaData(const uint8_t *data, size_t length) {
  const char *problem = otaServiceWrite(data, length);
  if (problem) {
    cJSON *event = cJSON_CreateObject();
    cJSON_AddStringToObject(event, "event", "otaError");
    cJSON_AddStringToObject(event, "error", problem);
    sendJson(event, bleServiceEvent);
  }
  return !problem;
}

static void onDisconnect() { otaServiceAbort(); }

void commandServiceInit() {
  queue = xQueueCreate(8, sizeof(Command));
  otaServiceInit();
  wifiServiceInit();
  webServiceStart();
  bleServiceStart({onCommand, onOtaData, onDisconnect});
}

static void publishStatus() {
  const ControllerState c = controllerState();
  const RoomReading &r = roomSensors();
  const WifiInfo w = wifiServiceInfo();
  cJSON *s = cJSON_CreateObject();
  if (!isnan(r.temperature())) cJSON_AddNumberToObject(s, "t", static_cast<int>(r.temperature() * 10) / 10.0);
  if (!isnan(r.humidity)) cJSON_AddNumberToObject(s, "h", static_cast<int>(r.humidity));
  if (r.co2) cJSON_AddNumberToObject(s, "co2", r.co2);
  cJSON_AddStringToObject(s, "air", knob::airText(c.air));
  cJSON_AddBoolToObject(s, "open", c.openWindows);
  cJSON_AddNumberToObject(s, "speed", c.speed);
  cJSON_AddNumberToObject(s, "max", FanLevels);
  cJSON_AddStringToObject(s, "mode", ModeNames[static_cast<int>(c.mode)]);
  cJSON_AddNumberToObject(s, "target", c.target);
  cJSON_AddNumberToObject(s, "rule", c.rule);
  cJSON_AddBoolToObject(s, "override", c.override_);
  cJSON_AddBoolToObject(s, "offOutside", c.offOutsideRules);
  cJSON_AddStringToObject(s, "kind", fanOutputKind() == FanKind::IrRemote ? "ir" : "ordinary");
  cJSON_AddNumberToObject(s, "learned", fanOutputLearnedMask());
  cJSON *wifi = cJSON_AddObjectToObject(s, "wifi");
  cJSON_AddStringToObject(wifi, "state", WifiNames[static_cast<int>(w.state)]);
  cJSON_AddStringToObject(wifi, "ssid", w.ssid);
  cJSON_AddStringToObject(wifi, "ip", w.ip);
  cJSON_AddNumberToObject(wifi, "rssi", w.rssi);
  cJSON_AddStringToObject(wifi, "error", w.error);
  struct tm local;
  if (clockLocal(local)) {
    char time[20];
    strftime(time, sizeof(time), "%Y-%m-%d %H:%M", &local);
    cJSON_AddStringToObject(s, "time", time);
  }
  cJSON_AddNumberToObject(s, "up", static_cast<double>(esp_timer_get_time() / 1000000));
  sendJson(s, bleServiceStatus);
}

static void addInfo(cJSON *reply) {
  const esp_app_desc_t *app = esp_app_get_description();
  uint8_t mac[6] = {};
  esp_read_mac(mac, ESP_MAC_BT);
  char id[18];
  snprintf(id, sizeof(id), "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  cJSON *info = cJSON_AddObjectToObject(reply, "info");
  cJSON_AddStringToObject(info, "project", app->project_name);
  cJSON_AddStringToObject(info, "version", app->version);
  cJSON_AddStringToObject(info, "built", app->date);
  cJSON_AddStringToObject(info, "idf", app->idf_ver);
  cJSON_AddStringToObject(info, "mac", id);
}

// A rule is [enabled, days, start, end, action, speed, target x10]; arrays keep 8 rules in one write.
static void addRules(cJSON *reply) {
  knob::Rule rules[knob::MaxRules];
  const int count = controllerRules(rules);
  cJSON *list = cJSON_AddArrayToObject(reply, "rules");
  for (int i = 0; i < count; i++) {
    const knob::Rule &r = rules[i];
    const int values[] = {r.enabled,          r.days,  r.startMinute, r.endMinute,
                          static_cast<int>(r.action), r.speed, r.targetCx10};
    cJSON_AddItemToArray(list, cJSON_CreateIntArray(values, 7));
  }
}

static double number(const cJSON *object, const char *key, double fallback) {
  const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, key);
  return cJSON_IsNumber(item) ? item->valuedouble : fallback;
}

static const char *text(const cJSON *object, const char *key) {
  const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, key);
  return cJSON_IsString(item) ? item->valuestring : "";
}

static const char *setRules(const cJSON *command) {
  const cJSON *list = cJSON_GetObjectItemCaseSensitive(command, "rules");
  if (!cJSON_IsArray(list) || cJSON_GetArraySize(list) > knob::MaxRules) return "bad rules";
  knob::Rule rules[knob::MaxRules] = {};
  int count = 0;
  const cJSON *item = nullptr;
  cJSON_ArrayForEach(item, list) {
    int v[7];
    for (int i = 0; i < 7; i++) {
      const cJSON *value = cJSON_GetArrayItem(item, i);
      if (!cJSON_IsNumber(value)) return "bad rules";
      v[i] = value->valueint;
    }
    if (v[2] < 0 || v[2] >= 1440 || v[3] < 0 || v[3] >= 1440) return "bad time";
    if (v[4] < 0 || v[4] > 2 || v[5] < 0 || v[5] > FanLevels || v[6] < 180 || v[6] > 350) return "bad rules";
    knob::Rule &r = rules[count++];
    r.enabled = v[0] != 0;
    r.days = v[1] & 0x7F;
    r.startMinute = v[2];
    r.endMinute = v[3];
    r.action = static_cast<knob::RuleAction>(v[4]);
    r.speed = v[5];
    r.targetCx10 = v[6];
  }
  return controllerSetRules(rules, count) ? nullptr : "too many rules";
}

static void addNetworks(cJSON *reply) {
  static WifiNetwork networks[20];
  const int count = wifiServiceScan(networks, 20);
  cJSON *list = cJSON_AddArrayToObject(reply, "networks");
  for (int i = 0; i < count; i++) {
    cJSON *item = cJSON_CreateObject();
    cJSON_AddStringToObject(item, "ssid", networks[i].ssid);
    cJSON_AddNumberToObject(item, "rssi", networks[i].rssi);
    cJSON_AddBoolToObject(item, "secure", networks[i].secure);
    cJSON_AddItemToArray(list, item);
  }
}

// Returns an error message, or nullptr after filling in any reply data.
static const char *run(const cJSON *command, cJSON *reply) {
  const char *name = text(command, "cmd");
  if (!strcmp(name, "hello")) {
    clockSet(static_cast<int64_t>(number(command, "time", 0)), static_cast<int>(number(command, "tz", 330)));
    addInfo(reply);
  } else if (!strcmp(name, "set")) {
    const cJSON *kind = cJSON_GetObjectItemCaseSensitive(command, "kind");
    if (cJSON_IsString(kind)) {
      controllerSetFanKind(!strcmp(kind->valuestring, "ir") ? FanKind::IrRemote : FanKind::Ordinary);
    }
    const char *mode = text(command, "mode");
    for (int i = 0; i < 3; i++) {
      if (!strcmp(mode, ModeNames[i])) controllerSetMode(static_cast<FanMode>(i));
    }
    if (cJSON_HasObjectItem(command, "speed")) controllerSetSpeed(static_cast<int>(number(command, "speed", 0)));
    if (cJSON_HasObjectItem(command, "target")) controllerSetTarget(number(command, "target", 27));
    const cJSON *off = cJSON_GetObjectItemCaseSensitive(command, "offOutside");
    if (cJSON_IsBool(off)) controllerSetOffOutsideRules(cJSON_IsTrue(off));
  } else if (!strcmp(name, "snooze")) {
    controllerSnooze();
  } else if (!strcmp(name, "getRules")) {
    addRules(reply);
  } else if (!strcmp(name, "setRules")) {
    if (const char *problem = setRules(command)) return problem;
    addRules(reply);
  } else if (!strcmp(name, "wifiScan")) {
    addNetworks(reply);
  } else if (!strcmp(name, "wifiConnect")) {
    if (!wifiServiceConnect(text(command, "ssid"), text(command, "password"))) return "bad network name";
  } else if (!strcmp(name, "wifiForget")) {
    wifiServiceForget();
  } else if (!strcmp(name, "learn") || !strcmp(name, "sendKey")) {
    const int key = static_cast<int>(number(command, "key", -1));
    if (key < 0 || key >= knob::KeyCount) return "unknown key";
    if (!strcmp(name, "learn")) {
      if (!fanOutputLearn(key, 15000)) return "nothing received";
      cJSON_AddNumberToObject(reply, "learned", fanOutputLearnedMask());
    } else if (!fanOutputSendKey(key)) {
      return "key not learned";
    }
  } else if (!strcmp(name, "otaBegin")) {
    if (const char *problem = otaServiceBegin(static_cast<size_t>(number(command, "size", 0)))) return problem;
  } else if (!strcmp(name, "otaEnd")) {
    if (const char *problem = otaServiceEnd()) return problem;
    otaServiceRestartSoon();
  } else if (!strcmp(name, "otaAbort")) {
    otaServiceAbort();
  } else if (!strcmp(name, "otaToken")) {
    const WifiInfo w = wifiServiceInfo();
    if (w.state != WifiState::Connected) return "Wi-Fi not connected";
    char url[32];
    snprintf(url, sizeof(url), "http://%s/ota", w.ip);
    cJSON_AddStringToObject(reply, "url", url);
    cJSON_AddStringToObject(reply, "token", webServiceOtaToken());
  } else if (!strcmp(name, "reboot")) {
    otaServiceRestartSoon();
  } else {
    return "unknown command";
  }
  return nullptr;
}

void commandServiceTick() {
  static Command command;
  static int64_t published = 0;
  while (xQueueReceive(queue, &command, 0) == pdTRUE) {
    cJSON *request = cJSON_Parse(command.json);
    if (!request) continue;
    cJSON *reply = cJSON_CreateObject();
    cJSON_AddNumberToObject(reply, "id", number(request, "id", 0));
    const char *problem = run(request, reply);
    cJSON_AddBoolToObject(reply, "ok", !problem);
    if (problem) cJSON_AddStringToObject(reply, "error", problem);
    cJSON_Delete(request);
    sendJson(reply, bleServiceEvent);
    published = 0;  // show the effect straight away
  }

  if (bleServiceConnected() && !otaServiceActive() && esp_timer_get_time() - published >= 1000000) {
    published = esp_timer_get_time();
    publishStatus();
  }
  if (wifiServiceInfo().state == WifiState::Connected) clockStartSync();
  wifiServiceTick();
  otaServiceTick();
}
