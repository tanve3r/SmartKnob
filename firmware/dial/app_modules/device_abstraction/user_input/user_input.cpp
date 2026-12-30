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

#include "user_input.h"

#include <stdint.h>

#include "encoder_driver.h"
#include "esp_timer.h"

static constexpr int CountsPerClick = 4;
static constexpr int64_t HoldUs = 500000, DebounceUs = 20000;
static int position = 0;
static bool down = false, held = false;
static int64_t changedAt = 0;

void userInputInit() {
  encoderDriverInit();
  position = encoderDriverCount();
}

Input userInputPoll() {
  Input input = {};
  input.turn = (encoderDriverCount() - position) / CountsPerClick;
  position += input.turn * CountsPerClick;

  const int64_t now = esp_timer_get_time();
  const bool pressed = encoderDriverPressed();
  if (pressed != down && now - changedAt > DebounceUs) {
    down = pressed;
    changedAt = now;
    if (!down && !held) input.click = true;
    held = false;
  } else if (down && !held && now - changedAt > HoldUs) {
    held = true;
    input.hold = true;
  }
  return input;
}
