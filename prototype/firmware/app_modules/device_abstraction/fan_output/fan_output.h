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
 *  \brief    Public definitions and declarations for the Fan Output module
 */

#pragma once
// One "fan speed 0..4" interface for both kinds of fan.
#include <stdint.h>

#include "knobcore.h"

constexpr int FanLevels = 4;

enum class FanKind : uint8_t {
  Ordinary,  // relay steps and/or TRIAC on the mains board
  IrRemote   // BLDC fan (e.g. Atomberg): full mains at the fan, speed sent by infrared
};

void fanOutputInit();
FanKind fanOutputKind();
void fanOutputSetKind(FanKind kind);
void fanOutputSet(int level);
void fanOutputStop();  // speed 0 and TRIAC off, whatever a test screen left set
int fanOutputLevel();
uint8_t fanOutputRelays();  // relay mask currently energised
void fanOutputTick();

/// IR keys (knob::RemoteKey) learned from the fan's remote, kept across restarts.
uint16_t fanOutputLearnedMask();
bool fanOutputLearn(uint8_t key, uint32_t timeoutMs);
bool fanOutputSendKey(uint8_t key);
