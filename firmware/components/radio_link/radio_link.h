/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (RAD) Radio Link
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  SHARED
 *
 *  \brief    Public definitions and declarations for the Radio Link module
 */

#pragma once
// Signed ESP-NOW messages between the knob and the room pod. Wi-Fi must be started first.
#include <stddef.h>
#include <stdint.h>

#include "knobcore.h"

struct RadioFrame {
  uint8_t mac[6];
  uint8_t len;
  uint8_t data[knob::MaxFrame];
};

extern const uint8_t RadioBroadcast[6];

/// Returns false if ESP-NOW could not start.
bool radioInit();
bool radioReceive(RadioFrame &out);
void radioAddPeer(const uint8_t *mac);
/// Signs with `secret` unless it is null. With `attempts` above 0, waits for the peer's radio to
/// confirm, repeating the identical message (which the peer acts on only once), and returns whether
/// it arrived.
bool radioSend(const uint8_t *mac, knob::Msg type, const void *payload, size_t len, const uint8_t *secret,
               int attempts = 0);
/// Checks the signature and that the message is newer than `lastSeq` (both skipped if `secret` is null).
bool radioDecode(const RadioFrame &frame, const uint8_t *secret, uint64_t &lastSeq, knob::Msg &type,
                 const uint8_t *&payload, size_t &len);
