/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (CMD) Command Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  APPLICATION
 *
 *  \brief    Public definitions and declarations for the Command Service module
 */

#pragma once
// Everything that talks to the outside: SmartKnob Studio over Bluetooth, the web page, Home
// Assistant over MQTT, and firmware updates for the knob and the room pod.
#include <stdint.h>

void commandServiceInit();  // after Wi-Fi, the room pod and the controller
void commandServiceTick();

const char *commandServiceDeviceName();  // usable before init
const char *commandServiceWebPassword();
void commandServiceStartHotspot();
/// True while a laptop or phone is pairing and must type `code`.
bool commandServicePasskey(uint32_t &code);
/// Percentage of a knob update being received, or -1.
int commandServiceKnobUpdate();
