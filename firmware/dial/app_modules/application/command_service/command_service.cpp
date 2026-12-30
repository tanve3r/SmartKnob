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
#include "esp_random.h"
#include "esp_timer.h"
#include "fan_controller_service.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "mqtt_service.h"
#include "ota_service.h"
#include "pod_store.h"
#include "room_pod.h"
#include "settings_store.h"
#include "web_service.h"
#include "wifi_service.h"

struct Command {
  char json[517];
};

static QueueHandle_t queue;
static char deviceName[24], idSuffix[7];
static char webPassword[24];
static MqttSettings mqtt;
static bool mqttRunning = false;
static int pendingLearn = -1;  // id of an app "learn" waiting for the pod
static const UpdateSink *bleSink = nullptr;  // where Bluetooth firmware bytes go
static volatile bool restartRequested = false;

static const char *const ModeNames[] = {"manual", "auto", "schedule"};
static const char *const KindNames[] = {"ordinary", "ir", "rf", "atomberg"};
static const char *const WifiNames[] = {"none", "connecting", "connected", "failed"};
static const char *const PodUpdateNames[] = {"idle", "sending", "restarting", "done", "failed"};

// ---------------------------------------------------------------- updates

static const char *finishKnobUpdate() {
  if (const char *problem = otaServiceEnd()) return problem;
  restartRequested = true;  // the main loop saves settings first
  return nullptr;
}

static const char *beginKnobUpdate(size_t size) {
  // Restarting the knob would break off a pod update.
  if (podStoreReceiving() || roomPodUpdating()) return "another update is running";
  return otaServiceBegin(size);
}

static const char *beginPodUpdate(size_t size) {
  if (otaServiceActive() || roomPodUpdating()) return "another update is running";
  if (!roomPod().online) return "the room pod is offline";
  const char *problem = podStoreBegin(size);
  if (!problem) roomPodUpdateReset();
  return problem;
}

static const UpdateSink knobSink = {beginKnobUpdate, otaServiceWrite, finishKnobUpdate, otaServiceAbort};
static const UpdateSink podSink = {beginPodUpdate, podStoreWrite, podStoreEnd, podStoreAbort};

// ---------------------------------------------------------------- Bluetooth callbacks

// These run on the radio task: queue commands for the main loop.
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
  const char *problem = bleSink ? bleSink->write(data, length) : "no update running";
  if (problem) {
    bleSink = nullptr;  // the failed upload has already been dropped
    cJSON *event = cJSON_CreateObject();
    cJSON_AddStringToObject(event, "event", "otaError");
    cJSON_AddStringToObject(event, "error", problem);
    sendJson(event, bleServiceEvent);
  }
  return !problem;
}

static void onDisconnect() {
  if (bleSink) bleSink->abort();
}

// ---------------------------------------------------------------- settings

static void loadString(const char *key, char *out, size_t size) {
  memset(out, 0, size);
  if (!settingsGetBlob(key, out, size)) out[0] = 0;
  out[size - 1] = 0;
}

static void loadWebPassword() {
  loadString("webpw", webPassword, sizeof(webPassword));
  if (strlen(webPassword) >= 8) return;
  static const char alphabet[] = "abcdefghjkmnpqrstuvwxyz23456789";
  memset(webPassword, 0, sizeof(webPassword));
  for (int i = 0; i < 10; i++) webPassword[i] = alphabet[esp_random() % (sizeof(alphabet) - 1)];
  settingsSetBlob("webpw", webPassword, sizeof(webPassword));
}

const char *commandServiceDeviceName() {
  if (!deviceName[0]) {
    uint8_t mac[6] = {};
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    snprintf(idSuffix, sizeof(idSuffix), "%02x%02x%02x", mac[3], mac[4], mac[5]);
    snprintf(deviceName, sizeof(deviceName), "SmartKnob-%s", idSuffix);
  }
  return deviceName;
}

const char *commandServiceWebPassword() { return webPassword; }

void commandServiceStartHotspot() { wifiServiceStartHotspot(commandServiceDeviceName(), webPassword); }

bool commandServicePasskey(uint32_t &code) { return bleServicePasskey(code); }

int commandServiceKnobUpdate() {
  if (!otaServiceActive() || !otaServiceExpected()) return -1;
  return static_cast<int>(otaServiceWritten() * 100ULL / otaServiceExpected());
}

void commandServiceInit() {
  commandServiceDeviceName();
  loadWebPassword();
  loadString("mhost", mqtt.host, sizeof(mqtt.host));
  loadString("muser", mqtt.user, sizeof(mqtt.user));
  loadString("mpass", mqtt.password, sizeof(mqtt.password));
  mqtt.port = settingsGet("mport", 1883);
  queue = xQueueCreate(8, sizeof(Command));
  otaServiceInit();
  podStoreInit();
  webServiceStart(webPassword, knobSink, podSink);
  bleServiceStart({onCommand, onOtaData, onDisconnect}, deviceName);
}

// ---------------------------------------------------------------- JSON helpers

static double number(const cJSON *object, const char *key, double fallback) {
  const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, key);
  return cJSON_IsNumber(item) ? item->valuedouble : fallback;
}

static const char *text(const cJSON *object, const char *key) {
  const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, key);
  return cJSON_IsString(item) ? item->valuestring : "";
}

static double rounded(float value) { return static_cast<int>(value * 10) / 10.0; }

static void saveMqtt(const cJSON *object) {
  snprintf(mqtt.host, sizeof(mqtt.host), "%s", text(object, "host"));
  snprintf(mqtt.user, sizeof(mqtt.user), "%s", text(object, "user"));
  snprintf(mqtt.password, sizeof(mqtt.password), "%s", text(object, "pass"));
  mqtt.port = static_cast<uint16_t>(number(object, "port", 1883));
  settingsSetBlob("mhost", mqtt.host, sizeof(mqtt.host));
  settingsSetBlob("muser", mqtt.user, sizeof(mqtt.user));
  settingsSetBlob("mpass", mqtt.password, sizeof(mqtt.password));
  settingsSet("mport", mqtt.port);
  mqttServiceStop();
  mqttRunning = false;
}

static knob::Medium medium() {
  return controllerState().fanType == knob::FanType::RfRemote ? knob::Medium::Rf433 : knob::Medium::Infrared;
}

static bool usesRemote() {
  const knob::FanType type = controllerState().fanType;
  return type == knob::FanType::IrRemote || type == knob::FanType::RfRemote;
}

// ---------------------------------------------------------------- web page and MQTT

// One command format for the web page and MQTT.
static void applyWebCommand(const cJSON *c) {
  const cJSON *item;
  if (cJSON_IsNumber(item = cJSON_GetObjectItem(c, "fanType"))) {
    controllerSetFanType(static_cast<knob::FanType>(item->valueint));
  }
  if (cJSON_IsNumber(item = cJSON_GetObjectItem(c, "remoteLevels"))) controllerSetRemoteLevels(item->valueint);
  if (cJSON_IsNumber(item = cJSON_GetObjectItem(c, "target"))) controllerSetTarget(item->valuedouble);
  if (cJSON_IsBool(item = cJSON_GetObjectItem(c, "auto"))) {
    controllerSetMode(cJSON_IsTrue(item) ? FanMode::Auto : FanMode::Manual);
  }
  if (cJSON_IsNumber(item = cJSON_GetObjectItem(c, "level"))) controllerSetLevel(item->valueint);
  if (cJSON_IsTrue(cJSON_GetObjectItem(c, "snooze"))) controllerSnooze();
  if (cJSON_IsString(item = cJSON_GetObjectItem(c, "atombergIp"))) controllerSetAtombergIp(item->valuestring);
  if (cJSON_IsNumber(item = cJSON_GetObjectItem(c, "learn")) && usesRemote()) roomPodLearn(item->valueint, medium());
  if (cJSON_IsTrue(cJSON_GetObjectItem(c, "pair"))) roomPodStartPairing();
  if (cJSON_IsObject(item = cJSON_GetObjectItem(c, "wifi"))) {
    wifiServiceConnect(text(item, "ssid"), text(item, "pass"));
  }
  if (cJSON_IsObject(item = cJSON_GetObjectItem(c, "mqtt"))) saveMqtt(item);
}

// Never include passwords here.
static cJSON *webState() {
  const ControllerState c = controllerState();
  const RoomPod &pod = roomPod();
  cJSON *s = cJSON_CreateObject();
  cJSON_AddNumberToObject(s, "level", c.level);
  cJSON_AddNumberToObject(s, "levels", c.levels);
  cJSON_AddBoolToObject(s, "auto", c.mode == FanMode::Auto);
  cJSON_AddNumberToObject(s, "target", c.target);
  cJSON_AddNumberToObject(s, "fanType", static_cast<int>(c.fanType));
  cJSON_AddBoolToObject(s, "podOnline", pod.online);
  if (pod.online) {
    if (!isnan(pod.tempC)) cJSON_AddNumberToObject(s, "temp", rounded(pod.tempC));
    if (!isnan(pod.humidity)) cJSON_AddNumberToObject(s, "humidity", static_cast<int>(pod.humidity + 0.5f));
  }
  if (c.air != knob::Air::NoData) cJSON_AddNumberToObject(s, "co2", c.co2);
  cJSON_AddStringToObject(s, "air", knob::airText(c.air));
  cJSON_AddBoolToObject(s, "openWindows", c.openWindows);
  cJSON_AddNumberToObject(s, "learned", pod.learnedMask);
  return s;
}

static void mqttCommand(const char *leaf, const char *value) {
  cJSON *command = cJSON_CreateObject();
  if (!strcmp(leaf, "fan/set")) {
    const ControllerState c = controllerState();
    if (!strcmp(value, "OFF")) cJSON_AddNumberToObject(command, "level", 0);
    else if (c.level == 0) cJSON_AddNumberToObject(command, "level", settingsGet("last", 1));
  } else if (!strcmp(leaf, "level/set")) {
    cJSON_AddNumberToObject(command, "level", atoi(value));
  } else if (!strcmp(leaf, "auto/set")) {
    cJSON_AddBoolToObject(command, "auto", !strcmp(value, "ON"));
  } else if (!strcmp(leaf, "target/set")) {
    cJSON_AddNumberToObject(command, "target", atof(value));
  }
  applyWebCommand(command);
  cJSON_Delete(command);
}

static void serveWebAndMqtt() {
  static char body[512];
  while (webServiceTakeCommand(body, sizeof(body))) {
    cJSON *command = cJSON_Parse(body);
    if (cJSON_IsObject(command)) applyWebCommand(command);
    cJSON_Delete(command);
  }
  char leaf[16], value[16];
  while (mqttServiceTakeCommand(leaf, sizeof(leaf), value, sizeof(value))) mqttCommand(leaf, value);

  const bool online = wifiServiceInfo().state == WifiState::Connected;
  if (online != mqttRunning) {
    mqttRunning = online;
    if (online) mqttServiceStart(mqtt, idSuffix, deviceName);
    else mqttServiceStop();
  }

  static int64_t preparedAt = 0;
  if (esp_timer_get_time() - preparedAt < 500000) return;
  preparedAt = esp_timer_get_time();
  cJSON *state = webState();
  char *json = cJSON_PrintUnformatted(state);
  if (json) {
    webServiceSetState(json);
    mqttServiceTick(json, controllerState().levels);
  }
  cJSON_free(json);
  cJSON_Delete(state);
}

// ---------------------------------------------------------------- SmartKnob Studio

static void publishStatus() {
  const ControllerState c = controllerState();
  const RoomPod &pod = roomPod();
  const WifiInfo w = wifiServiceInfo();
  cJSON *s = cJSON_CreateObject();
  if (pod.online && !isnan(pod.tempC)) cJSON_AddNumberToObject(s, "t", rounded(pod.tempC));
  if (pod.online && !isnan(pod.humidity)) cJSON_AddNumberToObject(s, "h", static_cast<int>(pod.humidity + 0.5f));
  if (c.air != knob::Air::NoData) cJSON_AddNumberToObject(s, "co2", c.co2);
  cJSON_AddStringToObject(s, "air", knob::airText(c.air));
  cJSON_AddBoolToObject(s, "open", c.openWindows);
  cJSON_AddNumberToObject(s, "speed", c.level);
  cJSON_AddNumberToObject(s, "max", c.levels);
  cJSON_AddStringToObject(s, "mode", ModeNames[static_cast<int>(c.mode)]);
  cJSON_AddNumberToObject(s, "target", c.target);
  cJSON_AddNumberToObject(s, "rule", c.rule);
  cJSON_AddBoolToObject(s, "override", c.override_);
  cJSON_AddBoolToObject(s, "offOutside", c.offOutsideRules);
  cJSON_AddStringToObject(s, "kind", KindNames[static_cast<int>(c.fanType)]);
  cJSON_AddNumberToObject(s, "learned", pod.learnedMask);
  cJSON_AddNumberToObject(s, "remoteLevels", c.remoteLevels);
  cJSON_AddStringToObject(s, "atombergIp", c.atombergIp);

  cJSON *p = cJSON_AddObjectToObject(s, "pod");
  cJSON_AddBoolToObject(p, "paired", pod.paired);
  cJSON_AddBoolToObject(p, "pairing", roomPodPairing());
  cJSON_AddBoolToObject(p, "online", pod.online);
  cJSON_AddStringToObject(p, "version", pod.version);
  const PodUpdateState u = roomPodUpdate();
  cJSON *ota = cJSON_AddObjectToObject(p, "ota");
  cJSON_AddStringToObject(ota, "state", PodUpdateNames[static_cast<int>(u.state)]);
  cJSON_AddNumberToObject(ota, "sent", u.sent);
  cJSON_AddNumberToObject(ota, "size", u.size);
  cJSON_AddStringToObject(ota, "error", u.error);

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
    if (v[4] < 0 || v[4] > 2 || v[5] < 0 || v[5] > 6 || v[6] < 180 || v[6] > 350) return "bad rules";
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

static const char *addNetworks(cJSON *reply) {
  if (roomPodUpdating()) return "wait for the pod update to finish";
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
  return nullptr;
}

static void applySet(const cJSON *command) {
  const char *kind = text(command, "kind");
  for (int i = 0; i < 4; i++) {
    if (!strcmp(kind, KindNames[i])) controllerSetFanType(static_cast<knob::FanType>(i));
  }
  const char *mode = text(command, "mode");
  for (int i = 0; i < 3; i++) {
    if (!strcmp(mode, ModeNames[i])) controllerSetMode(static_cast<FanMode>(i));
  }
  if (cJSON_HasObjectItem(command, "remoteLevels")) {
    controllerSetRemoteLevels(static_cast<int>(number(command, "remoteLevels", 5)));
  }
  if (cJSON_HasObjectItem(command, "speed")) controllerSetLevel(static_cast<int>(number(command, "speed", 0)));
  if (cJSON_HasObjectItem(command, "target")) controllerSetTarget(number(command, "target", 27));
  const cJSON *off = cJSON_GetObjectItemCaseSensitive(command, "offOutside");
  if (cJSON_IsBool(off)) controllerSetOffOutsideRules(cJSON_IsTrue(off));
  const cJSON *ip = cJSON_GetObjectItemCaseSensitive(command, "atombergIp");
  if (cJSON_IsString(ip)) controllerSetAtombergIp(ip->valuestring);
}

// Returns an error message, or nullptr after filling in any reply data.
static const char *run(const cJSON *command, cJSON *reply, bool &deferred) {
  const char *name = text(command, "cmd");
  if (!strcmp(name, "hello")) {
    clockSet(static_cast<int64_t>(number(command, "time", 0)), static_cast<int>(number(command, "tz", 330)));
    addInfo(reply);
  } else if (!strcmp(name, "set")) {
    applySet(command);
  } else if (!strcmp(name, "snooze")) {
    controllerSnooze();
  } else if (!strcmp(name, "getRules")) {
    addRules(reply);
  } else if (!strcmp(name, "setRules")) {
    if (const char *problem = setRules(command)) return problem;
    addRules(reply);
  } else if (!strcmp(name, "wifiScan")) {
    return addNetworks(reply);
  } else if (!strcmp(name, "wifiConnect")) {
    if (!wifiServiceConnect(text(command, "ssid"), text(command, "password"))) return "bad network name";
  } else if (!strcmp(name, "wifiForget")) {
    wifiServiceForget();
  } else if (!strcmp(name, "pairPod")) {
    roomPodStartPairing();
  } else if (!strcmp(name, "learn") || !strcmp(name, "sendKey")) {
    const int key = static_cast<int>(number(command, "key", -1));
    if (key < 0 || key >= knob::KeyCount) return "unknown key";
    if (!usesRemote()) return "choose a remote fan type first";
    if (!roomPod().online) return "the room pod is offline";
    if (!strcmp(name, "learn")) {
      if (pendingLearn >= 0) return "already learning";
      roomPodLearn(key, medium());
      pendingLearn = static_cast<int>(number(command, "id", 0));
      deferred = true;
    } else {
      if (!(roomPod().learnedMask & (1u << key))) return "key not learned";
      if (!roomPodSendKey(key, medium())) return "the room pod did not answer";
    }
  } else if (!strcmp(name, "otaBegin")) {
    const UpdateSink *sink = strcmp(text(command, "target"), "pod") == 0 ? &podSink : &knobSink;
    if (const char *problem = sink->begin(static_cast<size_t>(number(command, "size", 0)))) return problem;
    bleSink = sink;
  } else if (!strcmp(name, "otaEnd")) {
    if (!bleSink) return "no update running";
    const UpdateSink *sink = bleSink;
    bleSink = nullptr;
    return sink->end();
  } else if (!strcmp(name, "otaAbort")) {
    if (bleSink) bleSink->abort();
    bleSink = nullptr;
  } else if (!strcmp(name, "otaToken")) {
    const WifiInfo w = wifiServiceInfo();
    if (w.state != WifiState::Connected) return "Wi-Fi not connected";
    char url[32];
    snprintf(url, sizeof(url), "http://%s/ota", w.ip);
    cJSON_AddStringToObject(reply, "url", url);
    cJSON_AddStringToObject(reply, "token", webServiceOtaToken());
  } else if (!strcmp(name, "reboot")) {
    restartRequested = true;
  } else {
    return "unknown command";
  }
  return nullptr;
}

static void finishReply(cJSON *reply, const char *problem) {
  cJSON_AddBoolToObject(reply, "ok", !problem);
  if (problem) cJSON_AddStringToObject(reply, "error", problem);
  sendJson(reply, bleServiceEvent);
}

static void answerLearn() {
  if (pendingLearn < 0 || roomPodLearnStatus() < 0) return;
  cJSON *reply = cJSON_CreateObject();
  cJSON_AddNumberToObject(reply, "id", pendingLearn);
  cJSON_AddNumberToObject(reply, "learned", roomPod().learnedMask);
  finishReply(reply, roomPodLearnStatus() ? nullptr : "nothing received");
  pendingLearn = -1;
}

void commandServiceTick() {
  static Command command;
  static int64_t published = 0;
  while (xQueueReceive(queue, &command, 0) == pdTRUE) {
    cJSON *request = cJSON_Parse(command.json);
    if (!request) continue;
    cJSON *reply = cJSON_CreateObject();
    cJSON_AddNumberToObject(reply, "id", number(request, "id", 0));
    bool deferred = false;
    const char *problem = run(request, reply, deferred);
    cJSON_Delete(request);
    if (deferred) cJSON_Delete(reply);
    else finishReply(reply, problem);
    published = 0;  // show the effect straight away
  }
  answerLearn();
  serveWebAndMqtt();

  if (bleServiceConnected() && !otaServiceActive() && !podStoreReceiving() &&
      esp_timer_get_time() - published >= 1000000) {
    published = esp_timer_get_time();
    publishStatus();
  }
  if (wifiServiceInfo().state == WifiState::Connected) clockStartSync();
  if (restartRequested) {
    restartRequested = false;
    controllerFlush();
    otaServiceRestartSoon();
  }
}
