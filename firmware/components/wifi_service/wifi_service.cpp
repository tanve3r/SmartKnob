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
 *  \brief    Wi-Fi Service source file
 */

#include "wifi_service.h"

#include <stdio.h>
#include <string.h>

#include "esp_event.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "settings_store.h"

static char ssid[33], password[65];
static volatile WifiState state = WifiState::NotConfigured;
static const char *volatile error = "";
static char ip[16];
static int attempts = 0;
static int64_t retryAt = 0;
static int64_t retryUs = 30000000;
static bool hotspot = false;

static const char *reasonText(int reason) {
  switch (reason) {
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:
      return "wrong password";
    case WIFI_REASON_NO_AP_FOUND:
      return "network not found";
    default:
      return "connection failed";
  }
}

static void onWifi(void *, esp_event_base_t base, int32_t id, void *data) {
  if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
    const auto *event = static_cast<ip_event_got_ip_t *>(data);
    snprintf(ip, sizeof(ip), IPSTR, IP2STR(&event->ip_info.ip));
    state = WifiState::Connected;
    error = "";
    attempts = 0;
  } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
    const auto *event = static_cast<wifi_event_sta_disconnected_t *>(data);
    ip[0] = 0;
    if (!ssid[0] || event->reason == WIFI_REASON_ASSOC_LEAVE) return;  // we asked for it
    error = reasonText(event->reason);
    if (state == WifiState::Connecting && ++attempts < 3) {
      esp_wifi_connect();
    } else {
      state = WifiState::Failed;
      retryAt = esp_timer_get_time() + retryUs;
    }
  }
}

static void connectNow() {
  wifi_config_t config = {};
  memcpy(config.sta.ssid, ssid, strnlen(ssid, sizeof(config.sta.ssid)));
  memcpy(config.sta.password, password, strnlen(password, sizeof(config.sta.password)));
  esp_wifi_set_config(WIFI_IF_STA, &config);
  attempts = 0;
  state = WifiState::Connecting;
  esp_wifi_connect();
}

void wifiServiceInit(const char *hostname, int retrySeconds) {
  retryUs = retrySeconds * 1000000LL;
  ESP_ERROR_CHECK(esp_netif_init());
  ESP_ERROR_CHECK(esp_event_loop_create_default());
  esp_netif_t *station = esp_netif_create_default_wifi_sta();
  if (hostname) esp_netif_set_hostname(station, hostname);
  wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&init));
  ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, onWifi, nullptr));
  ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, onWifi, nullptr));
  ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
  ESP_ERROR_CHECK(esp_wifi_start());

  if (settingsGetBlob("ssid", ssid, sizeof(ssid)) && ssid[0]) {
    settingsGetBlob("wpass", password, sizeof(password));
    connectNow();
  }
}

void wifiServiceTick() {
  if (state == WifiState::Failed && esp_timer_get_time() > retryAt) connectNow();
}

void wifiServiceStartHotspot(const char *apSsid, const char *apPassword) {
  if (hotspot) return;
  hotspot = true;
  esp_netif_create_default_wifi_ap();
  wifi_config_t config = {};
  strlcpy(reinterpret_cast<char *>(config.ap.ssid), apSsid, sizeof(config.ap.ssid));
  strlcpy(reinterpret_cast<char *>(config.ap.password), apPassword, sizeof(config.ap.password));
  config.ap.authmode = WIFI_AUTH_WPA2_PSK;
  config.ap.max_connection = 2;
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));
  ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &config));
}

bool wifiServiceHotspot() { return hotspot; }

int wifiServiceScan(WifiNetwork *out, int max) {
  // The radio cannot scan while it is still trying to join a network.
  const bool interrupted = state == WifiState::Connecting || state == WifiState::Failed;
  if (interrupted) esp_wifi_disconnect();

  int count = 0;
  wifi_scan_config_t scan = {};
  if (esp_wifi_scan_start(&scan, true) == ESP_OK) {
    static wifi_ap_record_t records[30];
    uint16_t found = 30;
    esp_wifi_scan_get_ap_records(&found, records);  // strongest first
    for (int i = 0; i < found && count < max; i++) {
      const char *name = reinterpret_cast<const char *>(records[i].ssid);
      bool duplicate = !name[0];
      for (int j = 0; j < count && !duplicate; j++) duplicate = strcmp(out[j].ssid, name) == 0;
      if (duplicate) continue;
      snprintf(out[count].ssid, sizeof(out[count].ssid), "%s", name);
      out[count].rssi = records[i].rssi;
      out[count].secure = records[i].authmode != WIFI_AUTH_OPEN;
      count++;
    }
  }
  if (interrupted && ssid[0]) connectNow();
  return count;
}

bool wifiServiceConnect(const char *newSsid, const char *newPassword) {
  if (!newSsid[0] || strlen(newSsid) > 32 || strlen(newPassword) > 64) return false;
  memset(ssid, 0, sizeof(ssid));
  memset(password, 0, sizeof(password));
  strcpy(ssid, newSsid);
  strcpy(password, newPassword);
  settingsSetBlob("ssid", ssid, sizeof(ssid));
  settingsSetBlob("wpass", password, sizeof(password));
  esp_wifi_disconnect();
  connectNow();
  return true;
}

void wifiServiceForget() {
  memset(ssid, 0, sizeof(ssid));
  memset(password, 0, sizeof(password));
  settingsSetBlob("ssid", ssid, sizeof(ssid));
  settingsSetBlob("wpass", password, sizeof(password));
  state = WifiState::NotConfigured;
  error = "";
  esp_wifi_disconnect();
}

WifiInfo wifiServiceInfo() {
  WifiInfo info = {};
  info.state = state;
  strcpy(info.ssid, ssid);
  strcpy(info.ip, ip);
  wifi_ap_record_t ap;
  info.rssi = state == WifiState::Connected && esp_wifi_sta_get_ap_info(&ap) == ESP_OK ? ap.rssi : 0;
  info.error = error;
  return info;
}
