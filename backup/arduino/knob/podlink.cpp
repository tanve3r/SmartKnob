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

// ESP-NOW link to the room pod (sensors and IR/RF blaster).
#include <WiFi.h>
#include <esp_now.h>
#include <knob_esp.h>

#include "app.h"

namespace {

struct Received {
  uint8_t mac[6];
  uint8_t len;
  uint8_t data[knob::MaxFrame];
};

QueueHandle_t inbox;
knob::SequenceCounter sequence;
uint64_t lastSeq = 0;
uint32_t pairingUntil = 0;
knob::PairAccept pairingKey;
int learnStatus = -1;
uint32_t learnDeadline = 0;

const uint8_t Broadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

void onReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (len <= 0 || len > static_cast<int>(knob::MaxFrame)) return;
  Received r;
  memcpy(r.mac, info->src_addr, 6);
  r.len = len;
  memcpy(r.data, data, len);
  xQueueSend(inbox, &r, 0);
}

void addPeer(const uint8_t *mac) {
  if (esp_now_is_peer_exist(mac)) return;
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, mac, 6);
  peer.ifidx = WIFI_IF_STA;
  esp_now_add_peer(&peer);
}

void send(knob::Msg type, const void *payload, size_t len, const uint8_t *secret) {
  uint8_t frame[knob::MaxFrame];
  const size_t n = knob::encodeFrame(type, sequence.next(), payload, len, secret, knob::hmacTag, frame,
                                     sizeof(frame));
  if (n) esp_now_send(settings.podMac, frame, n);
}

void acceptPairing(const uint8_t *mac) {
  memcpy(settings.podMac, mac, 6);
  memcpy(settings.secret, pairingKey.secret, sizeof(settings.secret));
  settings.paired = true;
  lastSeq = 0;
  settingsChanged();
  addPeer(mac);
  send(knob::Msg::PairAccept, &pairingKey, sizeof(pairingKey), nullptr);
}

void handle(const Received &r) {
  const uint8_t type = knob::peekType(r.data, r.len);
  if (type == static_cast<uint8_t>(knob::Msg::PairRequest)) {
    if (podPairing()) acceptPairing(r.mac);
    return;
  }
  if (!settings.paired || memcmp(r.mac, settings.podMac, 6) != 0) return;

  knob::Msg msg;
  const uint8_t *payload;
  size_t len;
  if (!knob::decodeFrame(r.data, r.len, settings.secret, knob::hmacTag, lastSeq, msg, payload, len)) return;

  if (msg == knob::Msg::Telemetry && len == sizeof(knob::Telemetry)) {
    pairingUntil = 0;  // the pod has the key: close the pairing window
    knob::Telemetry t;
    memcpy(&t, payload, sizeof(t));
    pod.everSeen = true;
    pod.seenAt = millis();
    pod.tempC = (t.flags & knob::FlagTempValid) ? t.tempCx100 / 100.0f : NAN;
    pod.humidity = (t.flags & knob::FlagTempValid) ? t.rhx100 / 100.0f : NAN;
    pod.learnedMask = t.learnedMask;
    if (t.flags & knob::FlagCo2Valid) air.addReading(t.co2ppm, millis());
  } else if (msg == knob::Msg::LearnResult && len == sizeof(knob::LearnResult)) {
    knob::LearnResult result;
    memcpy(&result, payload, sizeof(result));
    pod.learnedMask = result.learnedMask;
    learnStatus = result.ok ? 1 : 0;
  }
}

}  // namespace

void podBegin() {
  inbox = xQueueCreate(8, sizeof(Received));
  sequence.begin();
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    return;
  }
  esp_now_register_recv_cb(onReceive);
  addPeer(Broadcast);
  if (settings.paired) addPeer(settings.podMac);
}

void podTick() {
  Received r;
  while (xQueueReceive(inbox, &r, 0) == pdTRUE) handle(r);
  if (learnStatus < 0 && learnDeadline && static_cast<int32_t>(millis() - learnDeadline) > 0) {
    learnStatus = 0;
    learnDeadline = 0;
  }
}

void podStartPairing() {
  esp_fill_random(pairingKey.secret, sizeof(pairingKey.secret));
  pairingUntil = millis() + 60000;
}

bool podPairing() { return pairingUntil && static_cast<int32_t>(pairingUntil - millis()) > 0; }

void podSendKey(uint8_t key) {
  if (!settings.paired || key >= knob::KeyCount) return;
  const knob::KeyCommand command{
      key, static_cast<uint8_t>(settings.fanType == knob::FanType::RfRemote ? knob::Medium::Rf433
                                                                           : knob::Medium::Infrared)};
  send(knob::Msg::Send, &command, sizeof(command), settings.secret);
}

void podLearn(uint8_t key) {
  if (!settings.paired || key >= knob::KeyCount) {
    learnStatus = 0;
    return;
  }
  const knob::KeyCommand command{
      key, static_cast<uint8_t>(settings.fanType == knob::FanType::RfRemote ? knob::Medium::Rf433
                                                                           : knob::Medium::Infrared)};
  learnStatus = -1;
  learnDeadline = millis() + 20000;
  send(knob::Msg::Learn, &command, sizeof(command), settings.secret);
}

int podLearnStatus() { return learnStatus; }
