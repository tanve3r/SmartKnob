#pragma once
#include <stddef.h>
#include <stdint.h>

void settingsInit();
uint32_t settingsGet(const char *key, uint32_t fallback);
void settingsSet(const char *key, uint32_t value);
/// Returns false if `key` is missing or larger than `size`.
bool settingsGetBlob(const char *key, void *data, size_t size);
void settingsSetBlob(const char *key, const void *data, size_t size);
