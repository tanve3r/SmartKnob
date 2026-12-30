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
 *  \brief    Public definitions and declarations for the Room Pod module
 */

#pragma once
// The room pod as seen by the knob: its readings, its remote blaster, pairing and updates.
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "knobcore.h"

struct RoomPod {
  bool paired;
  bool online;
  float tempC = NAN;
  float humidity = NAN;
  uint16_t co2;
  uint32_t co2Count;  // goes up with each new CO2 reading
  uint16_t learnedMask;
  bool reported;     // learnedMask is from the pod, not just the start-up value
  char version[32];  // empty until the pod reports it
};

enum class PodUpdate { Idle, Sending, Restarting, Done, Failed };

struct PodUpdateState {
  PodUpdate state;
  uint32_t sent, size;
  const char *error;
};

void roomPodInit();  // after Wi-Fi has started
/// Handles messages and sends a stored update (see pod_store).
void roomPodTick();
const RoomPod &roomPod();

void roomPodStartPairing();
bool roomPodPairing();
/// Returns whether the pod's radio confirmed it.
bool roomPodSendKey(uint8_t key, knob::Medium medium);
void roomPodLearn(uint8_t key, knob::Medium medium);
/// -1 while waiting, 0 failed, 1 learned.
int roomPodLearnStatus();

PodUpdateState roomPodUpdate();
bool roomPodUpdating();
/// Forgets the last result, when a new image starts arriving.
void roomPodUpdateReset();
