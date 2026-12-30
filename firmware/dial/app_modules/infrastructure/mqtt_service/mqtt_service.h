/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (MQT) MQTT Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  INFRASTRUCTURE
 *
 *  \brief    Public definitions and declarations for the MQTT Service module
 */

#pragma once
// MQTT with Home Assistant discovery. Topics are smartknob/<id>/...
#include <stddef.h>
#include <stdint.h>

struct MqttSettings {
  char host[64];
  uint16_t port;
  char user[32];
  char password[64];
};

/// Stops any connection and starts a new one (none if the host is empty). Call when Wi-Fi is up.
void mqttServiceStart(const MqttSettings &settings, const char *id, const char *name);
void mqttServiceStop();
/// Publishes retained state if it changed, or every 30 s. `levels` re-announces when it changes.
void mqttServiceTick(const char *stateJson, int levels);
/// Next message on a command topic: leaf such as "level/set" and its value.
bool mqttServiceTakeCommand(char *leaf, size_t leafSize, char *value, size_t valueSize);
