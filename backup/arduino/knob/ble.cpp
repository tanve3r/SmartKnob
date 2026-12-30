/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (AKN) Arduino Knob
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  ARDUINO_BACKUP
 *
 *  \brief    Arduino Knob source file
 */

// Bluetooth LE: read the state freely, write commands only from a phone paired with the
// passkey shown on the knob. Used for Wi-Fi setup and control without a router.
#include <NimBLEDevice.h>

#include "app.h"

namespace {

#define SERVICE_UUID "7a1e0001-6c2b-4f7e-9d3a-5b1c0e9f2a10"
#define STATE_UUID "7a1e0002-6c2b-4f7e-9d3a-5b1c0e9f2a10"
#define COMMAND_UUID "7a1e0003-6c2b-4f7e-9d3a-5b1c0e9f2a10"

struct Command {
  char json[400];
};

NimBLECharacteristic *stateChar = nullptr;
QueueHandle_t commands;
volatile uint32_t passkey = 0;
volatile uint32_t passkeyAt = 0;
uint32_t updatedAt = 0;

class ServerCallbacks : public NimBLEServerCallbacks {
  uint32_t onPassKeyDisplay() override {
    passkey = esp_random() % 1000000;
    passkeyAt = millis();
    return passkey;
  }
  void onAuthenticationComplete(NimBLEConnInfo &) override { passkeyAt = 0; }
  void onDisconnect(NimBLEServer *, NimBLEConnInfo &, int) override { passkeyAt = 0; }
} serverCallbacks;

class CommandCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *characteristic, NimBLEConnInfo &) override {
    const std::string value = characteristic->getValue();
    Command command = {};
    if (value.size() >= sizeof(command.json)) return;
    memcpy(command.json, value.data(), value.size());
    xQueueSend(commands, &command, 0);  // handled on the main loop
  }
} commandCallbacks;

}  // namespace

void bleBegin() {
  commands = xQueueCreate(4, sizeof(Command));
  NimBLEDevice::init(deviceName().c_str());
  NimBLEDevice::setSecurityAuth(true, true, true);
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);

  NimBLEServer *server = NimBLEDevice::createServer();
  server->setCallbacks(&serverCallbacks, false);
  server->advertiseOnDisconnect(true);
  NimBLEService *service = server->createService(SERVICE_UUID);
  stateChar = service->createCharacteristic(STATE_UUID, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
  NimBLECharacteristic *command = service->createCharacteristic(
      COMMAND_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_ENC | NIMBLE_PROPERTY::WRITE_AUTHEN);
  command->setCallbacks(&commandCallbacks);
  service->start();

  NimBLEAdvertising *advertising = NimBLEDevice::getAdvertising();
  advertising->addServiceUUID(SERVICE_UUID);
  advertising->setName(deviceName().c_str());
  advertising->enableScanResponse(true);
  advertising->start();
}

void bleTick() {
  Command command;
  while (xQueueReceive(commands, &command, 0) == pdTRUE) {
    JsonDocument doc;
    if (!deserializeJson(doc, command.json) && doc.is<JsonObject>()) applyCommand(doc.as<JsonObjectConst>());
    updatedAt = 0;
  }
  if (millis() - updatedAt < 2000) return;
  updatedAt = millis();
  JsonDocument doc;
  describeState(doc.to<JsonObject>());
  String state;
  serializeJson(doc, state);
  stateChar->setValue(state.c_str());
  stateChar->notify();
}

bool blePasskey(uint32_t &out) {
  if (!passkeyAt || millis() - passkeyAt > 30000) return false;
  out = passkey;
  return true;
}
