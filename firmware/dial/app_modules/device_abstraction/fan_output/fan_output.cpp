/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (FOA) Fan Output
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_ABSTRACTION
 *
 *  \brief    Fan Output source file
 */

#include "fan_output.h"

#include <stdio.h>

#include "atomberg_client.h"
#include "esp_timer.h"
#include "relay_driver.h"
#include "room_pod.h"

// Remote and Wi-Fi fans get one command after the knob stops turning.
static knob::CapacitorSequencer relays;
static knob::RemoteSender remote;
static knob::FanType fanType = knob::FanType::Capacitor;
static int requested = 0, sentLevel = 0, lastSpeed = 1;  // the last two for relay and Wi-Fi fans
static uint32_t changedAt = 0;
static bool sendFailed = false;  // the last Wi-Fi command could not be sent
static char atombergIp[16] = "";

static uint32_t nowMs() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }

static bool usesKeys() {
  return fanType == knob::FanType::IrRemote || fanType == knob::FanType::RfRemote;
}

// Keys wait until the pod has reported which ones it learned.
static bool podReady() { return roomPod().online && roomPod().reported; }

void fanOutputInit(knob::FanType type, int level, int speed) {
  fanType = type;
  requested = sentLevel = level;
  lastSpeed = speed > 0 ? speed : 1;
  remote.reset(level, speed);
  atombergClientInit();
}

void fanOutputSetType(knob::FanType type) {
  fanType = type;
  requested = sentLevel = 0;
  lastSpeed = 1;
  sendFailed = false;
  remote.reset(0, 1);
}

void fanOutputSetAtombergIp(const char *ip) { snprintf(atombergIp, sizeof(atombergIp), "%s", ip); }

void fanOutputSet(int level) {
  if (level == requested) return;
  requested = level;
  changedAt = nowMs();
  remote.request(level, changedAt);
}

void fanOutputTick() {
  const uint32_t now = nowMs();
  if (fanType == knob::FanType::Capacitor) {
    relays.setLevel(requested);
    sentLevel = requested;
  } else {
    // Electronic (BLDC) fans must always get full mains; speed goes over remote or Wi-Fi.
    relays.setLevel(knob::CapacitorSequencer::MaxLevel);
    if (usesKeys()) {
      const int key = remote.next(podReady(), roomPod().learnedMask, now);
      if (key >= 0) {
        remote.sent(roomPodSendKey(key, fanType == knob::FanType::RfRemote ? knob::Medium::Rf433
                                                                          : knob::Medium::Infrared));
      }
    } else if (requested != sentLevel && now - changedAt >= knob::RemoteSender::SettleMs) {
      sendFailed = !atombergClientSend(atombergIp, requested);
      if (sendFailed) changedAt = now;  // try again shortly
      else sentLevel = requested;
    }
  }
  if (requested > 0 && sentLevel == requested) lastSpeed = requested;

  relayDriverSet(relays.update(now));
  atombergClientTick();
}

bool fanOutputWaiting() {
  if (usesKeys()) return remote.waiting(podReady());
  return fanType == knob::FanType::AtombergWifi && sendFailed && requested != sentLevel;
}

int fanOutputLastSpeed() { return usesKeys() ? remote.lastSpeed() : lastSpeed; }
