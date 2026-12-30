/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (OTA) OTA Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  SHARED
 *
 *  \brief    Public definitions and declarations for the OTA Service module
 */

#pragma once
// Firmware update into the spare app slot. The new image is checked before it is booted, and
// the bootloader rolls back if it fails to confirm itself.
#include <stddef.h>
#include <stdint.h>

/// Where an uploaded image goes; the knob's own slot, or storage for the room pod.
/// Each call returns nullptr on success, else a reason.
struct UpdateSink {
  const char *(*begin)(size_t size);
  const char *(*write)(const uint8_t *data, size_t length);
  const char *(*end)();
  void (*abort)();
};

void otaServiceInit();
/// Returns nullptr on success, else a reason.
const char *otaServiceBegin(size_t size);
const char *otaServiceWrite(const uint8_t *data, size_t length);
const char *otaServiceEnd();
void otaServiceAbort();
bool otaServiceActive();
size_t otaServiceWritten();
size_t otaServiceExpected();
void otaServiceRestartSoon();
/// Aborts a stalled upload, restarts after an update and confirms a freshly updated image
/// once it has run for 10 s and `healthy` is true.
void otaServiceTick(bool healthy = true);
const char *otaServiceVersion();
