/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (CLK) Clock Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  SHARED
 *
 *  \brief    Clock Service source file
 */

#include "clock_service.h"

#include <sys/time.h>

#include "esp_netif_sntp.h"
#include "settings_store.h"

static constexpr time_t ValidAfter = 1735689600;  // 2025-01-01
static ClockRtc device = {};

static int offsetMin() { return static_cast<int>(settingsGet("tz", 330)); }  // default India

static void setSystem(time_t utc) {
  struct timeval tv = {};
  tv.tv_sec = utc;
  settimeofday(&tv, nullptr);
}

static void storeRtc(time_t utc) {
  struct tm parts;
  gmtime_r(&utc, &parts);
  if (device.set) device.set(parts);
}

// The system clock runs in UTC (no TZ set), so mktime() converts UTC fields correctly.
void clockInit(const ClockRtc &rtc) {
  device = rtc;
  struct tm parts;
  if (device.get && device.get(parts)) {
    const time_t utc = mktime(&parts);
    if (utc > ValidAfter) setSystem(utc);
  }
}

void clockSet(int64_t utcSeconds, int offsetMinutes) {
  if (utcSeconds <= ValidAfter || offsetMinutes < -720 || offsetMinutes > 840) return;
  if (offsetMinutes != offsetMin()) settingsSet("tz", static_cast<uint32_t>(offsetMinutes));
  setSystem(utcSeconds);
  storeRtc(utcSeconds);
}

void clockStartSync() {
  static bool started = false;
  if (started) return;
  started = true;
  esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
  config.sync_cb = [](struct timeval *tv) { storeRtc(tv->tv_sec); };
  esp_netif_sntp_init(&config);
}

bool clockLocal(struct tm &out) {
  time_t now = time(nullptr);
  if (now < ValidAfter) return false;
  now += offsetMin() * 60;
  gmtime_r(&now, &out);
  return true;
}
