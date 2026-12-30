/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (PST) Pod Store
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  INFRASTRUCTURE
 *
 *  \brief    Pod Store source file
 */

#include "pod_store.h"

#include <stdio.h>
#include <string.h>

#include "esp_app_desc.h"
#include "esp_app_format.h"
#include "esp_partition.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static constexpr const char *PodProject = "smartknob_pod";

static SemaphoreHandle_t lock;  // Bluetooth, web server and main loop all call in
static const esp_partition_t *partition;
static bool receiving = false, ready = false;
static size_t expected = 0, written = 0;
static int64_t lastData = 0;
static char readyVersion[32];

struct Guard {
  Guard() { xSemaphoreTake(lock, portMAX_DELAY); }
  ~Guard() { xSemaphoreGive(lock); }
};

// An upload that stopped arriving must not block later updates.
static bool stalled() { return esp_timer_get_time() - lastData > 30000000; }

void podStoreInit() {
  lock = xSemaphoreCreateMutex();
  partition = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, static_cast<esp_partition_subtype_t>(0x40), "podfw");
}

const char *podStoreBegin(size_t size) {
  Guard guard;
  if (!partition) return "no pod storage (flash once over USB)";
  if (receiving && !stalled()) return "another update is running";
  if (size < 1024 || size > partition->size) return "file does not fit";
  const size_t sectors = (size + partition->erase_size - 1) / partition->erase_size * partition->erase_size;
  if (esp_partition_erase_range(partition, 0, sectors) != ESP_OK) return "could not erase";
  receiving = true;
  ready = false;
  expected = size;
  written = 0;
  lastData = esp_timer_get_time();
  return nullptr;
}

const char *podStoreWrite(const uint8_t *data, size_t length) {
  Guard guard;
  if (!receiving) return "no update running";
  if (written + length > expected || esp_partition_write(partition, written, data, length) != ESP_OK) {
    receiving = false;
    return "write failed";
  }
  written += length;
  lastData = esp_timer_get_time();
  return nullptr;
}

const char *podStoreEnd() {
  Guard guard;
  if (!receiving) return "no update running";
  receiving = false;
  if (written != expected) return "incomplete upload";

  struct {
    esp_image_header_t image;
    esp_image_segment_header_t segment;
    esp_app_desc_t app;
  } header;
  if (esp_partition_read(partition, 0, &header, sizeof(header)) != ESP_OK ||
      header.image.magic != ESP_IMAGE_HEADER_MAGIC || header.image.chip_id != ESP_CHIP_ID_ESP32C3 ||
      header.app.magic_word != ESP_APP_DESC_MAGIC_WORD ||
      strncmp(header.app.project_name, PodProject, sizeof(header.app.project_name)) != 0) {
    return "this is not room pod firmware";
  }
  snprintf(readyVersion, sizeof(readyVersion), "%.31s", header.app.version);
  ready = true;
  return nullptr;
}

void podStoreAbort() {
  Guard guard;
  receiving = false;
}

bool podStoreReceiving() { return receiving && !stalled(); }
size_t podStoreWritten() { return written; }
size_t podStoreExpected() { return expected; }

bool podStoreTakeReady(size_t &size, char *version, size_t versionSize) {
  Guard guard;
  if (!ready) return false;
  ready = false;
  size = expected;
  snprintf(version, versionSize, "%s", readyVersion);
  return true;
}

bool podStoreRead(size_t offset, void *data, size_t length) {
  Guard guard;
  return !receiving && esp_partition_read(partition, offset, data, length) == ESP_OK;
}
