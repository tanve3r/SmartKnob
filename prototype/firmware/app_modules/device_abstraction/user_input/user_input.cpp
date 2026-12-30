/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (UIN) User Input
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_ABSTRACTION
 *
 *  \brief    User Input source file
 */

// Knob: turn and press. BTN: back. DevKit BOOT: short = next, long = select/back.
// Serial (115200): n/p = turn, e = select, b = back.
#include "user_input.h"

#include <stdint.h>

#include "board_config.h"
#include "driver/uart.h"
#include "esp_timer.h"
#include "input_driver.h"

void userInputInit() {
  inputDriverInit();
  uart_driver_install(UART_NUM_0, 256, 0, 0, nullptr, 0);
}

Input userInputPoll() {
  static int lastSteps = 0;
  static bool knobWas = false, buttonWas = false, bootWas = false;
  static int64_t bootAt = 0;
  Input in;

  const int steps = inputDriverEncoderSteps();
  in.turn = steps - lastSteps;
  lastSteps = steps;

  const bool knob = inputDriverDown(board::KnobSwitch);
  in.select = knob && !knobWas;
  knobWas = knob;
  const bool button = inputDriverDown(board::Button);
  in.back = button && !buttonWas;
  buttonWas = button;

  const bool boot = inputDriverDown(board::BootButton);
  if (boot && !bootWas) bootAt = esp_timer_get_time();
  if (!boot && bootWas) {
    if (esp_timer_get_time() - bootAt < 600000) in.turn += 1;
    else in.select = in.back = true;  // the menu treats it as select, a screen as back
  }
  bootWas = boot;

  uint8_t c;
  while (uart_read_bytes(UART_NUM_0, &c, 1, 0) == 1) {
    if (c == 'n') in.turn++;
    if (c == 'p') in.turn--;
    if (c == 'e') in.select = true;
    if (c == 'b') in.back = true;
  }
  return in;
}
