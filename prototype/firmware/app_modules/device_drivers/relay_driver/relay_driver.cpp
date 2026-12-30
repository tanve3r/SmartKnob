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

#include "board_config.h"

void relayDriverWrite(uint8_t mask) {
  for (int i = 0; i < 4; i++) {
    const bool on = mask & (1 << i);
    gpio_set_level(board::Relays[i], on != board::RelayActiveLow);
  }
}

void relayDriverInit() {
  for (gpio_num_t pin : board::Relays) gpio_reset_pin(pin);
  relayDriverWrite(0);  // set the level before driving, so nothing clicks
  for (gpio_num_t pin : board::Relays) gpio_set_direction(pin, GPIO_MODE_OUTPUT);
}
