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
 *  \brief    OTA Service source file
 */

#include "ota_service.h"

#include <string.h>

#include "esp_app_desc.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static SemaphoreHandle_t lock;  // Bluetooth, web server and main loop all call in
static esp_ota_handle_t handle;
static const esp_partition_t *target;
static volatile bool active = false;
static size_t expected = 0, written = 0;
static int64_t lastData = 0, restartAt = 0;

struct Guard {
  Guard() { xSemaphoreTake(lock, portMAX_DELAY); }
  ~Guard() { xSemaphoreGive(lock); }
};

static void abortLocked() {
  if (active) esp_ota_abort(handle);
  active = false;
}

void otaServiceInit() { lock = xSemaphoreCreateMutex(); }

const char *otaServiceBegin(size_t size) {
  Guard guard;
  if (active) return "another update is running";
  target = esp_ota_get_next_update_partition(nullptr);
  if (!target) return "no update partition (flash once over USB)";
  if (size < 1024 || size > target->size) return "file does not fit";
  if (esp_ota_begin(target, OTA_WITH_SEQUENTIAL_WRITES, &handle) != ESP_OK) return "could not start";
  active = true;
  expected = size;
  written = 0;
  lastData = esp_timer_get_time();
  return nullptr;
}

const char *otaServiceWrite(const uint8_t *data, size_t length) {
  Guard guard;
  if (!active) return "no update running";
  if (written + length > expected || esp_ota_write(handle, data, length) != ESP_OK) {
    abortLocked();
    return "write failed: not a valid firmware file?";
  }
  written += length;
  lastData = esp_timer_get_time();
  return nullptr;
}

const char *otaServiceEnd() {
  Guard guard;
  if (!active) return "no update running";
  if (written != expected) {
    abortLocked();
    return "incomplete upload";
  }
  active = false;
  if (esp_ota_end(handle) != ESP_OK) return "image failed verification";
  esp_app_desc_t description;
  if (esp_ota_get_partition_description(target, &description) != ESP_OK ||
      strcmp(description.project_name, esp_app_get_description()->project_name) != 0) {
    return "this file is for a different project";
  }
  if (esp_ota_set_boot_partition(target) != ESP_OK) return "could not select the new image";
  return nullptr;
}

void otaServiceAbort() {
  Guard guard;
  abortLocked();
}

bool otaServiceActive() { return active; }
size_t otaServiceWritten() { return written; }
size_t otaServiceExpected() { return expected; }
void otaServiceRestartSoon() { restartAt = esp_timer_get_time() + 1500000; }
const char *otaServiceVersion() { return esp_app_get_description()->version; }

void otaServiceTick(bool healthy) {
  const int64_t now = esp_timer_get_time();
  if (restartAt && now > restartAt) esp_restart();
  {
    Guard guard;
    if (active && now - lastData > 30000000) abortLocked();
  }
  // Ten seconds of normal running means the new image is good; otherwise the next reset rolls back.
  static bool confirmed = false;
  if (!confirmed && healthy && now > 10000000) {
    confirmed = true;
    esp_ota_mark_app_valid_cancel_rollback();
  }
}
