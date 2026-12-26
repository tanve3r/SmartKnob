#include "settings_store.h"

#include "nvs.h"

static nvs_handle_t handle;

void settingsInit() { ESP_ERROR_CHECK(nvs_open("poc", NVS_READWRITE, &handle)); }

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
