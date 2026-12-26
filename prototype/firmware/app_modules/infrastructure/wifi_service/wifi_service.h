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

void wifiServiceInit();
void wifiServiceTick();  // retries a failed connection
/// Blocking scan (about 2 s). Returns the number of networks, strongest first, without duplicates.
int wifiServiceScan(WifiNetwork *out, int max);
bool wifiServiceConnect(const char *ssid, const char *password);
void wifiServiceForget();
WifiInfo wifiServiceInfo();
