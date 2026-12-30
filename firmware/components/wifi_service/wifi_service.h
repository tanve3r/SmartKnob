/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (WIF) Wi-Fi Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  SHARED
 *
 *  \brief    Public definitions and declarations for the Wi-Fi Service module
 */

#pragma once
// Station mode: scan, join a network chosen in the app, reconnect after power-off.

enum class WifiState { NotConfigured, Connecting, Connected, Failed };

struct WifiInfo {
  WifiState state;
  char ssid[33];
  char ip[16];
  int rssi;
  const char *error;  // why the last attempt failed
};

struct WifiNetwork {
  char ssid[33];
  int rssi;
  bool secure;
};

void wifiServiceInit(const char *hostname = nullptr, int retrySeconds = 30);
void wifiServiceTick();  // retries a failed connection
/// Also serves an access point for first-time setup, until the next restart.
void wifiServiceStartHotspot(const char *ssid, const char *password);
bool wifiServiceHotspot();
/// Blocking scan (about 2 s). Returns the number of networks, strongest first, without duplicates.
int wifiServiceScan(WifiNetwork *out, int max);
bool wifiServiceConnect(const char *ssid, const char *password);
void wifiServiceForget();
WifiInfo wifiServiceInfo();
