/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (BLE) BLE Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  SHARED
 *
 *  \brief    Public definitions and declarations for the BLE Service module
 */

#pragma once
#include <stddef.h>
#include <stdint.h>

/// Bluetooth LE server used by the SmartKnob Studio app (see app/README.md for the protocol).
/// Writing commands or firmware needs a paired, encrypted link; the passkey is shown on screen.
struct BleHandlers {
  void (*command)(const char *json, size_t length);
  bool (*otaData)(const uint8_t *data, size_t length);  // false rejects the write
  void (*disconnected)();
};

void bleServiceStart(const BleHandlers &handlers, const char *name = "SmartKnob-POC");
bool bleServiceConnected();
/// True while a new phone or laptop is pairing and must type `code`.
bool bleServicePasskey(uint32_t &code);
void bleServiceStatus(const char *json);
void bleServiceEvent(const char *json);
