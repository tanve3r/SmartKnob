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

// Wi-Fi, web page, MQTT (Home Assistant), OTA updates and Atomberg local control.
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <PubSubClient.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiUdp.h>

#include "app.h"
#include "web_page.h"

namespace {

WebServer server(80);
WiFiClient mqttSocket;
PubSubClient mqtt(mqttSocket);
WiFiUDP atomberg;
IPAddress atombergSeen;

bool hotspot = false;
bool servicesUp = false;
uint32_t wifiAttemptAt = 0;
uint32_t mqttAttemptAt = 0;
uint32_t publishedAt = 0;
String published;

String chipSuffix() {
  char out[7];
  snprintf(out, sizeof(out), "%06x", static_cast<unsigned>((ESP.getEfuseMac() >> 24) & 0xFFFFFF));
  return out;
}

String topic(const char *leaf) { return "smartknob/" + chipSuffix() + "/" + leaf; }

bool authorised() {
  if (server.authenticate("admin", settings.webPassword.c_str())) return true;
  server.requestAuthentication();
  return false;
}

void sendState() {
  if (!authorised()) return;
  JsonDocument doc;
  describeState(doc.to<JsonObject>());
  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

void receiveCommand() {
  if (!authorised()) return;
  // The custom header cannot be sent cross-site without a CORS preflight, which we never grant.
  if (!server.hasHeader("X-SmartKnob")) {
    server.send(403, "text/plain", "missing header");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain")) || !doc.is<JsonObject>()) {
    server.send(400, "text/plain", "bad JSON");
    return;
  }
  server.send(204);
  applyCommand(doc.as<JsonObjectConst>());
}

void startServices() {
  static const char *headers[] = {"X-SmartKnob"};
  server.collectHeaders(headers, 1);
  server.on("/", HTTP_GET, [] {
    if (authorised()) server.send_P(200, "text/html", WebPage);
  });
  server.on("/api", HTTP_GET, sendState);
  server.on("/api", HTTP_POST, receiveCommand);
  server.begin();
  ArduinoOTA.setHostname(deviceName().c_str());
  ArduinoOTA.setPassword(settings.webPassword.c_str());
  ArduinoOTA.begin();
  MDNS.addService("http", "tcp", 80);
  atomberg.begin(5625);
  servicesUp = true;
}

void announce(const char *component, const char *id, JsonDocument &doc) {
  const String unique = "smartknob_" + chipSuffix() + "_" + id;
  doc["unique_id"] = unique;
  doc["availability_topic"] = topic("available");
  JsonObject device = doc["device"].to<JsonObject>();
  device["identifiers"][0] = "smartknob_" + chipSuffix();
  device["name"] = deviceName();
  device["manufacturer"] = "DIY";
  String payload;
  serializeJson(doc, payload);
  mqtt.publish(("homeassistant/" + String(component) + "/" + unique + "/config").c_str(), payload.c_str(), true);
  doc.clear();
}

void announceSensor(const char *id, const char *name, const char *deviceClass, const char *unit,
                    const char *value) {
  JsonDocument doc;
  doc["name"] = name;
  doc["device_class"] = deviceClass;
  doc["unit_of_measurement"] = unit;
  doc["state_topic"] = topic("state");
  doc["value_template"] = value;
  announce("sensor", id, doc);
}

void discovery() {
  JsonDocument doc;
  doc["name"] = "Fan";
  doc["command_topic"] = topic("fan/set");
  doc["state_topic"] = topic("state");
  doc["state_value_template"] = "{{ 'ON' if value_json.level > 0 else 'OFF' }}";
  doc["percentage_command_topic"] = topic("level/set");
  doc["percentage_state_topic"] = topic("state");
  doc["percentage_value_template"] = "{{ value_json.level }}";
  doc["speed_range_min"] = 1;
  doc["speed_range_max"] = fanLevels();
  announce("fan", "fan", doc);

  doc["name"] = "Auto mode";
  doc["command_topic"] = topic("auto/set");
  doc["state_topic"] = topic("state");
  doc["value_template"] = "{{ 'ON' if value_json.auto else 'OFF' }}";
  announce("switch", "auto", doc);

  doc["name"] = "Target temperature";
  doc["command_topic"] = topic("target/set");
  doc["state_topic"] = topic("state");
  doc["value_template"] = "{{ value_json.target }}";
  doc["min"] = 18;
  doc["max"] = 35;
  doc["step"] = 0.5;
  doc["unit_of_measurement"] = "°C";
  announce("number", "target", doc);

  doc["name"] = "Open windows";
  doc["device_class"] = "problem";
  doc["state_topic"] = topic("state");
  doc["value_template"] = "{{ 'ON' if value_json.openWindows else 'OFF' }}";
  announce("binary_sensor", "windows", doc);

  announceSensor("temp", "Temperature", "temperature", "°C", "{{ value_json.temp }}");
  announceSensor("humidity", "Humidity", "humidity", "%", "{{ value_json.humidity }}");
  announceSensor("co2", "CO2", "carbon_dioxide", "ppm", "{{ value_json.co2 }}");
}

void onMqtt(char *name, byte *payload, unsigned int length) {
  String value;
  for (unsigned int i = 0; i < length && i < 16; i++) value += static_cast<char>(payload[i]);
  const String leaf = String(name).substring(topic("").length());
  JsonDocument doc;
  if (leaf == "fan/set") {
    if (value == "OFF") doc["level"] = 0;
    else if (fanLevel() == 0) doc["level"] = constrain(static_cast<int>(settings.lastSpeed), 1, fanLevels());
  } else if (leaf == "level/set") {
    doc["level"] = static_cast<int>(value.toInt());
  } else if (leaf == "auto/set") {
    doc["auto"] = value == "ON";
  } else if (leaf == "target/set") {
    doc["target"] = value.toFloat();
  }
  if (!doc.isNull()) applyCommand(doc.as<JsonObjectConst>());
  publishedAt = 0;
}

void mqttTick() {
  if (settings.mqttHost.isEmpty()) return;
  if (!mqtt.connected()) {
    if (millis() - mqttAttemptAt < 15000) return;
    mqttAttemptAt = millis();
    mqtt.setServer(settings.mqttHost.c_str(), settings.mqttPort);
    mqtt.setBufferSize(1024);
    mqtt.setSocketTimeout(2);
    mqtt.setCallback(onMqtt);
    const char *user = settings.mqttUser.isEmpty() ? nullptr : settings.mqttUser.c_str();
    const char *password = settings.mqttUser.isEmpty() ? nullptr : settings.mqttPass.c_str();
    if (!mqtt.connect(deviceName().c_str(), user, password, topic("available").c_str(), 0, true, "offline")) return;
    mqtt.publish(topic("available").c_str(), "online", true);
    for (const char *leaf : {"fan/set", "level/set", "auto/set", "target/set"}) mqtt.subscribe(topic(leaf).c_str());
    discovery();
    published = "";
  }
  mqtt.loop();

  // Re-announce if the number of speeds changes with the fan type.
  static int announcedLevels = 0;
  if (announcedLevels != fanLevels()) {
    announcedLevels = fanLevels();
    discovery();
  }

  if (millis() - publishedAt < 1000) return;
  JsonDocument doc;
  describeState(doc.to<JsonObject>());
  String state;
  serializeJson(doc, state);
  if (state != published || millis() - publishedAt > 30000) {
    mqtt.publish(topic("state").c_str(), state.c_str(), true);
    published = state;
    publishedAt = millis();
  }
}

void atombergListen() {
  if (atomberg.parsePacket() > 0) {
    atombergSeen = atomberg.remoteIP();
    while (atomberg.available()) atomberg.read();
  }
}

void atombergCommand(const IPAddress &ip, const char *json) {
  atomberg.beginPacket(ip, 5600);
  atomberg.print(json);
  atomberg.endPacket();
}

}  // namespace

String deviceName() { return "smartknob-" + chipSuffix(); }
bool netHotspot() { return hotspot; }

String netAddress() {
  if (WiFi.status() == WL_CONNECTED) return WiFi.localIP().toString();
  if (hotspot) return WiFi.softAPIP().toString();
  return "not connected";
}

void netBegin() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(deviceName().c_str());
  WiFi.setAutoReconnect(false);  // constant scanning would break the pod link
  startServices();
  netReconnect();
}

void netReconnect() {
  mqtt.disconnect();
  mqttAttemptAt = millis() - 14000;
  if (settings.ssid.isEmpty()) return;
  WiFi.disconnect();
  WiFi.begin(settings.ssid.c_str(), settings.wifiPass.c_str());
  wifiAttemptAt = millis();
}

void netStartHotspot() {
  hotspot = true;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(deviceName().c_str(), settings.webPassword.c_str());
}

void netTick() {
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (!connected && !settings.ssid.isEmpty() && millis() - wifiAttemptAt > 60000) netReconnect();
  if (!servicesUp || !(connected || hotspot)) return;
  server.handleClient();
  if (connected) {
    ArduinoOTA.handle();
    atombergListen();
    mqttTick();
  }
}

void atombergSend(int level) {
  if (WiFi.status() != WL_CONNECTED) return;
  IPAddress ip;
  if (!ip.fromString(settings.atombergIp)) ip = atombergSeen;
  if (static_cast<uint32_t>(ip) == 0) return;
  if (level <= 0) {
    atombergCommand(ip, "{\"power\":false}");
    return;
  }
  char json[24];
  atombergCommand(ip, "{\"power\":true}");
  delay(150);
  snprintf(json, sizeof(json), "{\"speed\":%d}", constrain(level, 1, 6));
  atombergCommand(ip, json);
}
