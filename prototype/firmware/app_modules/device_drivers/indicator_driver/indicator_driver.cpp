/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (IND) Indicator Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Indicator Driver source file
 */

#include "indicator_driver.h"

#include <initializer_list>

#include "board_config.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const gpio_num_t ledPins[] = {board::LedGreen, board::LedOrange, board::LedRed, board::LedWhite};

void indicatorDriverInit() {
  for (gpio_num_t pin : {board::LedGreen, board::LedOrange, board::LedRed, board::LedWhite, board::Buzzer}) {
    gpio_reset_pin(pin);
    gpio_set_level(pin, 0);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
  }
}

void indicatorDriverLed(Led led, bool on) { gpio_set_level(ledPins[static_cast<int>(led)], on); }

void indicatorDriverBeep(int times) {
  for (int i = 0; i < times; i++) {
    gpio_set_level(board::Buzzer, 1);
    vTaskDelay(pdMS_TO_TICKS(150));
    gpio_set_level(board::Buzzer, 0);
    vTaskDelay(pdMS_TO_TICKS(80));
  }
}

void indicatorDriverAllOff() {
  for (gpio_num_t pin : ledPins) gpio_set_level(pin, 0);
  gpio_set_level(board::Buzzer, 0);
}
