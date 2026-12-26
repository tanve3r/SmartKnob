#pragma once
// Bluetooth commands from the SmartKnob Studio app. Protocol: app/README.md.

/// Starts Wi-Fi, the OTA web server and Bluetooth.
void commandServiceInit();
/// Runs queued commands and sends the status once a second. Call from the main loop.
void commandServiceTick();
