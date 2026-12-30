/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (RLY) Relay Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Relay Driver source file
 */

#include "relay_driver.h"

#include <initializer_list>

#include "board_config.h"
#include "knobcore.h"

static constexpr gpio_num_t Pins[] = {board::RelayCapA, board::RelayCapB, board::RelayBypass};
static constexpr uint8_t Bits[] = {knob::RelayCapA, knob::RelayCapB, knob::RelayBypass};

void relayDriverInit() {
  for (gpio_num_t pin : Pins) {
    gpio_reset_pin(pin);
    gpio_set_level(pin, 0);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
  }
}

void relayDriverSet(uint8_t mask) {
  for (int i = 0; i < 3; i++) gpio_set_level(Pins[i], (mask & Bits[i]) != 0);
}
