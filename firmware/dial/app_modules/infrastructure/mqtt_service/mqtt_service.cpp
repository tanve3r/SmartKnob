/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (MQT) MQTT Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  INFRASTRUCTURE
 *
 *  \brief    MQTT Service source file
 */

#include "mqtt_service.h"

#include <stdio.h>
#include <string.h>

#include <initializer_list>
#include "cJSON.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "mqtt_client.h"

struct Message {
  char leaf[16];
  char value[16];
};

static esp_mqtt_client_handle_t client;
static QueueHandle_t inbox;
static volatile bool connected = false, fresh = false;
static MqttSettings config;
static char base[32], deviceId[24], deviceName[32], availability[48];

static void topic(char *out, size_t size, const char *leaf) { snprintf(out, size, "%s/%s", base, leaf); }

static void onEvent(void *, esp_event_base_t, int32_t id, void *data) {
  const auto *event = static_cast<esp_mqtt_event_handle_t>(data);
  if (id == MQTT_EVENT_CONNECTED) {
    fresh = true;
    connected = true;
  } else if (id == MQTT_EVENT_DISCONNECTED) {
    connected = false;
  } else if (id == MQTT_EVENT_DATA) {
    const size_t prefix = strlen(base) + 1;
    if (event->topic_len <= static_cast<int>(prefix) || event->data_len >= static_cast<int>(sizeof(Message::value))) {
      return;
    }
    Message message = {};
    snprintf(message.leaf, sizeof(message.leaf), "%.*s", static_cast<int>(event->topic_len - prefix),
             event->topic + prefix);
    memcpy(message.value, event->data, event->data_len);
    xQueueSend(inbox, &message, 0);
  }
}

void mqttServiceStop() {
  if (!client) return;
  esp_mqtt_client_stop(client);
  esp_mqtt_client_destroy(client);
  client = nullptr;
  connected = false;
}

void mqttServiceStart(const MqttSettings &settings, const char *id, const char *name) {
  if (!inbox) inbox = xQueueCreate(8, sizeof(Message));
  mqttServiceStop();
  config = settings;
  if (!config.host[0]) return;
  snprintf(deviceId, sizeof(deviceId), "smartknob_%s", id);
  snprintf(base, sizeof(base), "smartknob/%s", id);
  snprintf(deviceName, sizeof(deviceName), "%s", name);
  topic(availability, sizeof(availability), "available");

  esp_mqtt_client_config_t options = {};
  options.broker.address.hostname = config.host;
  options.broker.address.port = config.port;
  options.broker.address.transport = MQTT_TRANSPORT_OVER_TCP;
  options.credentials.client_id = deviceName;
  if (config.user[0]) {
    options.credentials.username = config.user;
    options.credentials.authentication.password = config.password;
  }
  options.session.last_will.topic = availability;
  options.session.last_will.msg = "offline";
  options.session.last_will.retain = 1;
  options.network.reconnect_timeout_ms = 15000;
  options.buffer.size = 1024;
  client = esp_mqtt_client_init(&options);
  if (!client) return;
  esp_mqtt_client_register_event(client, MQTT_EVENT_ANY, onEvent, nullptr);
  esp_mqtt_client_start(client);
}

static void publish(const char *to, const char *payload, bool retain) {
  esp_mqtt_client_enqueue(client, to, payload, 0, 0, retain, true);
}

// Adds the fields every entity shares, publishes the discovery document and frees it.
static void announce(const char *component, const char *id, cJSON *doc) {
  char unique[40], value[64];
  snprintf(unique, sizeof(unique), "%s_%s", deviceId, id);
  cJSON_AddStringToObject(doc, "unique_id", unique);
  cJSON_AddStringToObject(doc, "availability_topic", availability);
  topic(value, sizeof(value), "state");
  cJSON_AddStringToObject(doc, "state_topic", value);
  cJSON *device = cJSON_AddObjectToObject(doc, "device");
  cJSON *identifiers = cJSON_AddArrayToObject(device, "identifiers");
  cJSON_AddItemToArray(identifiers, cJSON_CreateString(deviceId));
  cJSON_AddStringToObject(device, "name", deviceName);
  cJSON_AddStringToObject(device, "manufacturer", "DIY");
  char *payload = cJSON_PrintUnformatted(doc);
  char path[96];
  snprintf(path, sizeof(path), "homeassistant/%s/%s/config", component, unique);
  if (payload) publish(path, payload, true);
  cJSON_free(payload);
  cJSON_Delete(doc);
}

static void addTopic(cJSON *doc, const char *key, const char *leaf) {
  char value[64];
  topic(value, sizeof(value), leaf);
  cJSON_AddStringToObject(doc, key, value);
}

static void sensor(const char *id, const char *name, const char *deviceClass, const char *unit, const char *value) {
  cJSON *doc = cJSON_CreateObject();
  cJSON_AddStringToObject(doc, "name", name);
  cJSON_AddStringToObject(doc, "device_class", deviceClass);
  cJSON_AddStringToObject(doc, "unit_of_measurement", unit);
  cJSON_AddStringToObject(doc, "value_template", value);
  announce("sensor", id, doc);
}

static void discovery(int levels) {
  cJSON *fan = cJSON_CreateObject();
  cJSON_AddStringToObject(fan, "name", "Fan");
  addTopic(fan, "command_topic", "fan/set");
  cJSON_AddStringToObject(fan, "state_value_template", "{{ 'ON' if value_json.level > 0 else 'OFF' }}");
  addTopic(fan, "percentage_command_topic", "level/set");
  addTopic(fan, "percentage_state_topic", "state");
  cJSON_AddStringToObject(fan, "percentage_value_template", "{{ value_json.level }}");
  cJSON_AddNumberToObject(fan, "speed_range_min", 1);
  cJSON_AddNumberToObject(fan, "speed_range_max", levels);
  announce("fan", "fan", fan);

  cJSON *automatic = cJSON_CreateObject();
  cJSON_AddStringToObject(automatic, "name", "Auto mode");
  addTopic(automatic, "command_topic", "auto/set");
  cJSON_AddStringToObject(automatic, "value_template", "{{ 'ON' if value_json.auto else 'OFF' }}");
  announce("switch", "auto", automatic);

  cJSON *target = cJSON_CreateObject();
  cJSON_AddStringToObject(target, "name", "Target temperature");
  addTopic(target, "command_topic", "target/set");
  cJSON_AddStringToObject(target, "value_template", "{{ value_json.target }}");
  cJSON_AddNumberToObject(target, "min", 18);
  cJSON_AddNumberToObject(target, "max", 35);
  cJSON_AddNumberToObject(target, "step", 0.5);
  cJSON_AddStringToObject(target, "unit_of_measurement", "°C");
  announce("number", "target", target);

  cJSON *windows = cJSON_CreateObject();
  cJSON_AddStringToObject(windows, "name", "Open windows");
  cJSON_AddStringToObject(windows, "device_class", "problem");
  cJSON_AddStringToObject(windows, "value_template", "{{ 'ON' if value_json.openWindows else 'OFF' }}");
  announce("binary_sensor", "windows", windows);

  sensor("temp", "Temperature", "temperature", "°C", "{{ value_json.temp }}");
  sensor("humidity", "Humidity", "humidity", "%", "{{ value_json.humidity }}");
  sensor("co2", "CO2", "carbon_dioxide", "ppm", "{{ value_json.co2 }}");
}

void mqttServiceTick(const char *stateJson, int levels) {
  static char published[768];
  static int64_t publishedAt = 0;
  static int announcedLevels = 0;
  if (!client || !connected) return;
  if (fresh) {
    fresh = false;
    publish(availability, "online", true);
    for (const char *leaf : {"fan/set", "level/set", "auto/set", "target/set"}) {
      char path[64];
      topic(path, sizeof(path), leaf);
      esp_mqtt_client_subscribe(client, path, 0);
    }
    announcedLevels = 0;
    published[0] = 0;
  }
  if (announcedLevels != levels) {
    announcedLevels = levels;
    discovery(levels);
  }
  const int64_t now = esp_timer_get_time();
  if (now - publishedAt < 1000000) return;
  if (strcmp(stateJson, published) == 0 && now - publishedAt < 30000000) return;
  char path[64];
  topic(path, sizeof(path), "state");
  publish(path, stateJson, true);
  snprintf(published, sizeof(published), "%s", stateJson);
  publishedAt = now;
}

bool mqttServiceTakeCommand(char *leaf, size_t leafSize, char *value, size_t valueSize) {
  Message message;
  if (!inbox || xQueueReceive(inbox, &message, 0) != pdTRUE) return false;
  snprintf(leaf, leafSize, "%s", message.leaf);
  snprintf(value, valueSize, "%s", message.value);
  return true;
}
