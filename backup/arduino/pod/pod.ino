/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (APD) Arduino Pod
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  ARDUINO_BACKUP
 *
 *  \brief    Arduino Pod source file
 */

// SmartKnob room pod: CO2 + temperature/humidity sensor and IR / 433 MHz blaster.
// Board: "ESP32C3 Dev Module", USB CDC On Boot enabled. See docs/SETUP.md.
#include <Preferences.h>
#include <SensirionI2cScd4x.h>
#include <SensirionI2cSht4x.h>
#include <WiFi.h>
#include <Wire.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <knob_esp.h>

#include "remote.h"

// Room-pod PCB pinout (hardware/room-pod).
constexpr int PinSda = 4;
constexpr int PinScl = 5;
constexpr int PinLedGreen = 0;
constexpr int PinLedRed = 1;
constexpr int PinButton = 9;

constexpr uint32_t TelemetryMs = 10000;
// The SHT40 sits next to a 3.3 V regulator; adjust after comparing with a thermometer.
constexpr float TemperatureOffsetC = 0.0f;

struct Received {
  uint8_t mac[6];
  uint8_t len;
  uint8_t data[knob::MaxFrame];
};

static QueueHandle_t inbox;
static knob::SequenceCounter sequence;
static uint64_t lastSeq = 0;

static bool paired = false;
static uint8_t knobMac[6];
static uint8_t secret[16];
static uint8_t channel = 1;
static volatile int sendResult = -1;  // -1 pending, 0 failed, 1 delivered
static int missed = 0;

static SensirionI2cScd4x scd;
static SensirionI2cSht4x sht;
static uint16_t co2 = 0;
static uint32_t co2At = 0;
static float temperature = NAN, humidity = NAN;
static uint32_t pairingUntil = 0;

static const uint8_t Broadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

static void onReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (len <= 0 || len > static_cast<int>(knob::MaxFrame)) return;
  Received r;
  memcpy(r.mac, info->src_addr, 6);
  r.len = len;
  memcpy(r.data, data, len);
  xQueueSend(inbox, &r, 0);
}

static void onSent(const esp_now_send_info_t *, esp_now_send_status_t status) {
  sendResult = status == ESP_NOW_SEND_SUCCESS;
}

static void addPeer(const uint8_t *mac) {
  if (esp_now_is_peer_exist(mac)) return;
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, mac, 6);
  peer.ifidx = WIFI_IF_STA;
  esp_now_add_peer(&peer);
}

static void setChannel(uint8_t next) {
  channel = next;
  esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
}

/// Sends to the knob and waits for the radio acknowledgement.
static bool transmit(knob::Msg type, const void *payload, size_t len) {
  uint8_t frame[knob::MaxFrame];
  const size_t n = knob::encodeFrame(type, sequence.next(), payload, len, secret, knob::hmacTag, frame,
                                     sizeof(frame));
  if (!n) return false;
  sendResult = -1;
  if (esp_now_send(knobMac, frame, n) != ESP_OK) return false;
  const uint32_t start = millis();
  while (sendResult < 0 && millis() - start < 200) delay(2);
  return sendResult == 1;
}

/// The knob follows its router's channel; search for it if it stops answering.
static bool deliver(knob::Msg type, const void *payload, size_t len) {
  for (int attempt = 0; attempt < 3; attempt++) {
    if (transmit(type, payload, len)) {
      missed = 0;
      return true;
    }
  }
  if (++missed < 2) return false;
  const uint8_t previous = channel;
  for (uint8_t ch = 1; ch <= 13; ch++) {
    setChannel(ch);
    if (transmit(type, payload, len)) {
      Preferences p;
      p.begin("pod", false);
      p.putUChar("channel", ch);
      p.end();
      missed = 0;
      return true;
    }
  }
  setChannel(previous);
  return false;
}

static void sendTelemetry() {
  knob::Telemetry t = {};
  if (co2At && millis() - co2At < 30000) {
    t.co2ppm = co2;
    t.flags |= knob::FlagCo2Valid;
  }
  if (!isnan(temperature)) {
    t.tempCx100 = static_cast<int16_t>(temperature * 100);
    t.rhx100 = static_cast<uint16_t>(humidity * 100);
    t.flags |= knob::FlagTempValid;
  }
  t.learnedMask = remoteLearnedMask();
  const bool ok = deliver(knob::Msg::Telemetry, &t, sizeof(t));
  digitalWrite(PinLedGreen, ok);
  delay(30);
  digitalWrite(PinLedGreen, LOW);
}

static void readSensors() {
  float t, h;
  if (sht.measureHighPrecision(t, h) == 0) {
    temperature = t + TemperatureOffsetC;
    humidity = h;
  } else {
    temperature = NAN;
  }
  bool ready = false;
  if (scd.getDataReadyStatus(ready) == 0 && ready) {
    uint16_t ppm;
    float scdT, scdH;
    if (scd.readMeasurement(ppm, scdT, scdH) == 0 && ppm > 0) {
      co2 = ppm;
      co2At = millis();
    }
  }
  digitalWrite(PinLedRed, co2At && co2 >= 1400);
}

static void startPairing() {
  Serial.println("pairing: searching for the knob");
  pairingUntil = millis() + 60000;
}

static void pairingStep() {
  static uint32_t stepAt = 0;
  if (millis() - stepAt < 400) return;
  stepAt = millis();
  setChannel(channel % 13 + 1);
  uint8_t frame[knob::MaxFrame];
  const size_t n = knob::encodeFrame(knob::Msg::PairRequest, sequence.next(), nullptr, 0, nullptr, knob::hmacTag,
                                     frame, sizeof(frame));
  esp_now_send(Broadcast, frame, n);
  digitalWrite(PinLedGreen, !digitalRead(PinLedGreen));
  digitalWrite(PinLedRed, digitalRead(PinLedGreen));
}

static void handle(const Received &r) {
  knob::Msg type;
  const uint8_t *payload;
  size_t len;

  // A pairing reply is only honoured while the user is holding a pairing session open.
  if (knob::peekType(r.data, r.len) == static_cast<uint8_t>(knob::Msg::PairAccept)) {
    uint64_t ignored = 0;
    if (!pairingUntil || !knob::decodeFrame(r.data, r.len, nullptr, knob::hmacTag, ignored, type, payload, len) ||
        len != sizeof(knob::PairAccept)) {
      return;
    }
    memcpy(knobMac, r.mac, 6);
    memcpy(secret, payload, sizeof(secret));
    paired = true;
    pairingUntil = 0;
    lastSeq = 0;
    addPeer(knobMac);
    Preferences p;
    p.begin("pod", false);
    p.putBytes("mac", knobMac, sizeof(knobMac));
    p.putBytes("secret", secret, sizeof(secret));
    p.putUChar("channel", channel);
    p.putBool("paired", true);
    p.end();
    Serial.println("paired");
    digitalWrite(PinLedGreen, LOW);
    digitalWrite(PinLedRed, LOW);
    return;
  }

  if (!paired || memcmp(r.mac, knobMac, 6) != 0) return;
  if (!knob::decodeFrame(r.data, r.len, secret, knob::hmacTag, lastSeq, type, payload, len)) return;
  if (len != sizeof(knob::KeyCommand)) return;
  knob::KeyCommand command;
  memcpy(&command, payload, sizeof(command));
  if (command.key >= knob::KeyCount) return;

  if (type == knob::Msg::Send) {
    remoteSend(command.key);
  } else if (type == knob::Msg::Learn) {
    digitalWrite(PinLedGreen, HIGH);
    digitalWrite(PinLedRed, HIGH);
    const bool ok = remoteLearn(command.key, static_cast<knob::Medium>(command.medium), 15000);
    digitalWrite(PinLedGreen, LOW);
    digitalWrite(PinLedRed, LOW);
    const knob::LearnResult result{command.key, static_cast<uint8_t>(ok), remoteLearnedMask()};
    deliver(knob::Msg::LearnResult, &result, sizeof(result));
  }
}

static void buttonTick() {
  static uint32_t pressedAt = 0;
  if (digitalRead(PinButton) == LOW) {
    if (!pressedAt) pressedAt = millis();
    else if (millis() - pressedAt > 3000 && !pairingUntil) startPairing();
  } else {
    pressedAt = 0;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PinLedGreen, OUTPUT);
  pinMode(PinLedRed, OUTPUT);
  pinMode(PinButton, INPUT_PULLUP);
  remoteBegin();

  Wire.begin(PinSda, PinScl, 100000);
  sht.begin(Wire, SHT40_I2C_ADDR_44);
  scd.begin(Wire, SCD41_I2C_ADDR_62);
  delay(30);
  scd.wakeUp();
  scd.stopPeriodicMeasurement();
  if (scd.startPeriodicMeasurement() != 0) Serial.println("SCD41 not responding");

  Preferences p;
  p.begin("pod", false);
  paired = p.getBool("paired", false);
  p.getBytes("mac", knobMac, sizeof(knobMac));
  p.getBytes("secret", secret, sizeof(secret));
  channel = p.getUChar("channel", 1);
  p.end();

  inbox = xQueueCreate(8, sizeof(Received));
  sequence.begin();
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_ps(WIFI_PS_NONE);
  setChannel(channel);
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    delay(3000);
    ESP.restart();
  }
  esp_now_register_recv_cb(onReceive);
  esp_now_register_send_cb(onSent);
  addPeer(Broadcast);
  if (paired) addPeer(knobMac);
  else Serial.println("not paired: hold BOOT for 3 s");
}

void loop() {
  static uint32_t sensedAt = 0, reportedAt = 0;
  Received r;
  while (xQueueReceive(inbox, &r, 0) == pdTRUE) handle(r);
  buttonTick();

  if (pairingUntil) {
    pairingStep();
    if (static_cast<int32_t>(millis() - pairingUntil) > 0) {
      pairingUntil = 0;
      if (paired) setChannel(channel);
    }
    delay(5);
    return;
  }

  if (millis() - sensedAt >= 5000) {
    sensedAt = millis();
    readSensors();
    Serial.printf("CO2 %u ppm, %.1f C, %.0f %%RH\n", co2, temperature, humidity);
  }
  if (paired && millis() - reportedAt >= TelemetryMs) {
    reportedAt = millis();
    sendTelemetry();
  }
  delay(5);
}
