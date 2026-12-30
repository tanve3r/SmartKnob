/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (MNU) Menu Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  APPLICATION
 *
 *  \brief    Menu Service source file
 */

#include "menu_service.h"

#include <stdio.h>

#include "ble_service.h"
#include "board_config.h"
#include "clock_service.h"
#include "command_service.h"
#include "diagnostics_service.h"
#include "ds3231_driver.h"
#include "fan_controller_service.h"
#include "fan_output.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "i2c_bus.h"
#include "indicator_driver.h"
#include "room_sensors.h"
#include "screen.h"
#include "smart_mode_service.h"
#include "user_input.h"

struct Entry {
  const char *name;
  void (*run)(const Input &);
};

static const Entry entries[] = {
    {"1 Smart mode", smartModeStep},   {"2 Fan type", diagFanKind},      {"3 Fan speed", diagFanSteps},
    {"4 IR remote", diagRemote},       {"5 Sensors", diagSensors},       {"6 I2C scan", diagI2cScan},
    {"7 LEDs + buzzer", diagIndicators}, {"8 Knob + buttons", diagKnob}, {"9 TRIAC", diagTriac},
    {"10 Wi-Fi + BLE", diagRadio}};
static constexpr int Count = sizeof(entries) / sizeof(entries[0]);

// Hardware tests that drive the fan or LEDs themselves; the controller waits while they are open.
static bool ownsFan(void (*run)(const Input &)) {
  return run == diagFanSteps || run == diagTriac || run == diagIndicators;
}

void menuServiceRun() {
  i2cBusInit(board::Sda, board::Scl);
  indicatorDriverInit();
  userInputInit();  // installs the GPIO interrupt service used by the TRIAC driver
  fanOutputInit();
  screenInit();
  roomSensorsInit();
  clockInit({ds3231DriverGet, ds3231DriverSet});
  controllerInit();
  commandServiceInit();
  printf("SmartKnob POC: n/p = move, e = select, b = back\n");

  int selected = 0, running = -1;
  uint32_t shownPasskey = 0;
  while (true) {
    const Input in = userInputPoll();
    roomSensorsTick();
    commandServiceTick();
    controllerTick();
    fanOutputTick();

    uint32_t passkey;
    if (bleServicePasskey(passkey)) {
      char code[16];
      snprintf(code, sizeof(code), "%06lu", static_cast<unsigned long>(passkey));
      if (passkey != shownPasskey) printf("Bluetooth pairing code: %s\n", code);
      shownPasskey = passkey;
      const char *lines[] = {code, "type it on laptop"};
      screenShow("Pairing", lines, 2);
    } else if (running < 0) {
      selected = ((selected + in.turn) % Count + Count) % Count;
      if (in.select) {
        running = selected;
        controllerPause(ownsFan(entries[running].run));
      } else {
        const int first = selected < 5 ? 0 : selected - 4;
        char rows[5][24];
        const char *lines[5];
        for (int i = 0; i < 5; i++) {
          snprintf(rows[i], sizeof(rows[i]), "%c %s", first + i == selected ? '>' : ' ', entries[first + i].name);
          lines[i] = rows[i];
        }
        screenShow("Select a test", lines, 5);
      }
    } else if (in.back) {
      if (ownsFan(entries[running].run)) {
        indicatorDriverAllOff();
        fanOutputStop();
      }
      controllerPause(false);
      running = -1;
    } else {
      entries[running].run(in);
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}
