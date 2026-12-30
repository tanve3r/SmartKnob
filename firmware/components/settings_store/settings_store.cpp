/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (SET) Settings Store
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  SHARED
 *
 *  \brief    Settings Store source file
 */

#include "settings_store.h"

#include "nvs.h"

static nvs_handle_t handle;

void settingsInit(const char *space) { ESP_ERROR_CHECK(nvs_open(space, NVS_READWRITE, &handle)); }

uint32_t settingsGet(const char *key, uint32_t fallback) {
  uint32_t value = fallback;
  nvs_get_u32(handle, key, &value);
  return value;
}

void settingsSet(const char *key, uint32_t value) {
  nvs_set_u32(handle, key, value);
  nvs_commit(handle);
}

bool settingsGetBlob(const char *key, void *data, size_t size) {
  size_t length = size;
  return nvs_get_blob(handle, key, data, &length) == ESP_OK;
}

void settingsSetBlob(const char *key, const void *data, size_t size) {
  nvs_set_blob(handle, key, data, size);
  nvs_commit(handle);
}
