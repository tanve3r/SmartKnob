#pragma once
// Firmware update into the spare app slot. The new image is checked before it is booted, and
// the bootloader rolls back if it fails to confirm itself.
#include <stddef.h>
#include <stdint.h>

void otaServiceInit();
/// Returns nullptr on success, else a reason.
const char *otaServiceBegin(size_t size);
const char *otaServiceWrite(const uint8_t *data, size_t length);
const char *otaServiceEnd();
void otaServiceAbort();
bool otaServiceActive();
size_t otaServiceWritten();
void otaServiceRestartSoon();
/// Aborts a stalled upload, restarts after an update and confirms a freshly updated image.
void otaServiceTick();
const char *otaServiceVersion();
