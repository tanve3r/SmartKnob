/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (POD) Room Pod
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_ABSTRACTION
 *
 *  \brief    Room Pod source file
 */

#include "room_pod.h"

#include <stdio.h>
#include <string.h>

#include "esp_random.h"
#include "esp_timer.h"
#include "pod_store.h"
#include "radio_link.h"
#include "settings_store.h"

static constexpr uint32_t RestartWaitMs = 240000;  // longer than the pod's 3-minute rollback

static RoomPod pod;
static uint8_t mac[6];
static uint8_t secret[16];
static uint64_t lastSeq = 0;
static uint32_t seenAt = 0;
static uint32_t pairingUntil = 0;
static knob::PairAccept pairingKey;
static int learnStatus = -1;
static uint32_t learnDeadline = 0;

static knob::OtaSender sender;
static PodUpdate updateState = PodUpdate::Idle;
static char updateError[48];
static char wantedVersion[32];
static uint32_t restartingSince = 0;

static uint32_t nowMs() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }
static bool before(uint32_t deadline) { return static_cast<int32_t>(deadline - nowMs()) > 0; }

static void send(knob::Msg type, const void *payload, size_t len) {
  radioSend(mac, type, payload, len, secret);
}

void roomPodInit() {
  pod.paired = settingsGet("paired", 0) && settingsGetBlob("podmac", mac, sizeof(mac)) &&
               settingsGetBlob("secret", secret, sizeof(secret));
  if (!radioInit()) {
    printf("ESP-NOW init failed\n");
    return;
  }
  if (pod.paired) radioAddPeer(mac);
}

static void acceptPairing(const uint8_t *from) {
  memcpy(mac, from, 6);
  memcpy(secret, pairingKey.secret, sizeof(secret));
  pod.paired = true;
  pod.version[0] = 0;
  pod.learnedMask = 0;  // a different pod may have learned different keys
  pod.reported = false;
  lastSeq = 0;
  settingsSetBlob("podmac", mac, sizeof(mac));
  settingsSetBlob("secret", secret, sizeof(secret));
  settingsSet("paired", 1);
  radioAddPeer(mac);
  radioSend(mac, knob::Msg::PairAccept, &pairingKey, sizeof(pairingKey), nullptr);
}

static void finishUpdate(PodUpdate state, const char *error) {
  updateState = state;
  snprintf(updateError, sizeof(updateError), "%s", error);
}

static void onInfo(const knob::PodInfo &info) {
  memcpy(pod.version, info.version, sizeof(pod.version));
  pod.version[sizeof(pod.version) - 1] = 0;
  if (updateState != PodUpdate::Restarting) return;
  // A pod that rejected the new image at boot comes back with the old version.
  if (strcmp(pod.version, wantedVersion) == 0) finishUpdate(PodUpdate::Done, "");
  else finishUpdate(PodUpdate::Failed, "the pod rolled back");
}

static void handle(const RadioFrame &frame) {
  if (knob::peekType(frame.data, frame.len) == static_cast<uint8_t>(knob::Msg::PairRequest)) {
    if (roomPodPairing()) acceptPairing(frame.mac);
    return;
  }
  if (!pod.paired || memcmp(frame.mac, mac, 6) != 0) return;

  knob::Msg type;
  const uint8_t *payload;
  size_t len;
  if (!radioDecode(frame, secret, lastSeq, type, payload, len)) return;
  seenAt = nowMs();
  pod.online = true;
  pairingUntil = 0;  // the pod has the key: close the pairing window

  if (type == knob::Msg::Telemetry && len == sizeof(knob::Telemetry)) {
    knob::Telemetry t;
    memcpy(&t, payload, sizeof(t));
    pod.tempC = (t.flags & knob::FlagTempValid) ? t.tempCx100 / 100.0f : NAN;
    pod.humidity = (t.flags & knob::FlagTempValid) ? t.rhx100 / 100.0f : NAN;
    pod.learnedMask = t.learnedMask;
    pod.reported = true;
    if (t.flags & knob::FlagCo2Valid) {
      pod.co2 = t.co2ppm;
      pod.co2Count++;
    }
  } else if (type == knob::Msg::LearnResult && len == sizeof(knob::LearnResult)) {
    knob::LearnResult result;
    memcpy(&result, payload, sizeof(result));
    pod.learnedMask = result.learnedMask;
    pod.reported = true;
    learnStatus = result.ok ? 1 : 0;
    learnDeadline = 0;
  } else if (type == knob::Msg::Info && len == sizeof(knob::PodInfo)) {
    knob::PodInfo info;
    memcpy(&info, payload, sizeof(info));
    onInfo(info);
  } else if (type == knob::Msg::OtaStatus && len == sizeof(knob::OtaStatusMsg)) {
    knob::OtaStatusMsg status;
    memcpy(&status, payload, sizeof(status));
    sender.status(status, nowMs());
  }
}

static void sendUpdate() {
  size_t size;
  if (podStoreTakeReady(size, wantedVersion, sizeof(wantedVersion))) {
    if (!pod.paired || !pod.online) {
      finishUpdate(PodUpdate::Failed, "the room pod is offline");
      return;
    }
    sender.begin(size, nowMs());
    finishUpdate(PodUpdate::Sending, "");
  }
  if (updateState == PodUpdate::Sending) {
    const knob::OtaSender::Step step = sender.next(nowMs());
    if (step.send) {
      if (step.type == knob::Msg::OtaBegin) {
        const knob::OtaBeginMsg begin{sender.size()};
        send(step.type, &begin, sizeof(begin));
      } else if (step.type == knob::Msg::OtaData) {
        knob::OtaDataMsg data;
        data.offset = step.offset;
        if (podStoreRead(step.offset, data.data, step.length)) {
          send(step.type, &data, sizeof(data.offset) + step.length);
        }
      } else {
        send(step.type, nullptr, 0);
      }
    }
    if (sender.done()) {
      updateState = PodUpdate::Restarting;
      restartingSince = nowMs();
      pod.version[0] = 0;
    } else if (!sender.active()) {
      finishUpdate(PodUpdate::Failed, sender.error());
    }
  } else if (updateState == PodUpdate::Restarting && nowMs() - restartingSince > RestartWaitMs) {
    finishUpdate(PodUpdate::Failed, "the pod did not come back");
  }
}

void roomPodTick() {
  RadioFrame frame;
  while (radioReceive(frame)) handle(frame);
  sendUpdate();
  if (pod.online && nowMs() - seenAt >= knob::AirMonitor::StaleMs) pod.online = false;
  if (learnStatus < 0 && learnDeadline && !before(learnDeadline)) {
    learnStatus = 0;
    learnDeadline = 0;
  }
}

const RoomPod &roomPod() { return pod; }

void roomPodStartPairing() {
  esp_fill_random(pairingKey.secret, sizeof(pairingKey.secret));
  pairingUntil = nowMs() + 60000;
}

bool roomPodPairing() { return pairingUntil && before(pairingUntil); }

bool roomPodSendKey(uint8_t key, knob::Medium medium) {
  if (!pod.paired || key >= knob::KeyCount) return false;
  const knob::KeyCommand command{key, static_cast<uint8_t>(medium)};
  return radioSend(mac, knob::Msg::Send, &command, sizeof(command), secret, 3);
}

void roomPodLearn(uint8_t key, knob::Medium medium) {
  if (!pod.paired || key >= knob::KeyCount) {
    learnStatus = 0;
    return;
  }
  const knob::KeyCommand command{key, static_cast<uint8_t>(medium)};
  learnStatus = -1;
  learnDeadline = nowMs() + 20000;
  send(knob::Msg::Learn, &command, sizeof(command));
}

int roomPodLearnStatus() { return learnStatus; }

PodUpdateState roomPodUpdate() {
  const uint32_t sent = updateState == PodUpdate::Sending ? sender.sent()
                        : updateState == PodUpdate::Idle ? 0
                                                         : sender.size();
  return {updateState, sent, sender.size(), updateError};
}

bool roomPodUpdating() { return updateState == PodUpdate::Sending; }

void roomPodUpdateReset() {
  sender.abort();
  finishUpdate(PodUpdate::Idle, "");
}
