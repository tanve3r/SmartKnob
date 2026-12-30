/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (WEB) Web Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  INFRASTRUCTURE
 *
 *  \brief    Public definitions and declarations for the Web Service module
 */

#pragma once
// Web page and JSON API (password protected) plus POST /ota for SmartKnob Studio.
// Requests are handed to the main loop, so handlers never touch the fan state directly.
#include <stddef.h>

#include "ota_service.h"

/// Start after Wi-Fi. `knobSink` updates the knob, `podSink` (?target=pod) the room pod.
void webServiceStart(const char *password, const UpdateSink &knobSink, const UpdateSink &podSink);
/// The document served by GET /api.
void webServiceSetState(const char *json);
/// Copies the next POSTed command into `out`.
bool webServiceTakeCommand(char *out, size_t size);
/// Secret needed for /ota; new on every start.
const char *webServiceOtaToken();
