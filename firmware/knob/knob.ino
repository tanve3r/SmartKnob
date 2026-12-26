// SmartKnob: smart fan regulator on an M5Stack Dial.
// Board: "M5Dial". See docs/SETUP.md.
#include <M5Dial.h>

#include "app.h"

void setup() {
  // Relays off before anything else.
  for (int pin : {PinRelayCapA, PinRelayCapB, PinRelayBypass}) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  }
  Serial.begin(115200);
  settingsLoad();
  uiBegin();
  controlBegin();
  netBegin();
  podBegin();
  bleBegin();
}

void loop() {
  M5Dial.update();
  podTick();
  controlTick();
  netTick();
  bleTick();
  uiTick();
  settingsTick();
  delay(5);
}
