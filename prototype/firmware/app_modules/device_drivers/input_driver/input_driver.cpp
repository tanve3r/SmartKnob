/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (INP) Input Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Input Driver source file
 */

#include "input_driver.h"

#include <initializer_list>

#include "board_config.h"
#include "esp_attr.h"

static volatile int steps = 0;

static void IRAM_ATTR encoderIsr(void *) {
  static const int8_t table[] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
  static uint8_t state = 0;
  static int8_t sum = 0;
  state = ((state << 2) | (gpio_get_level(board::EncoderA) << 1) | gpio_get_level(board::EncoderB)) & 0x0F;
  sum += table[state];
  if (sum >= 4) {
    steps = steps + 1;
    sum = 0;
  } else if (sum <= -4) {
    steps = steps - 1;
    sum = 0;
  }
}

void inputDriverInit() {
  gpio_config_t config = {};
  config.pin_bit_mask = (1ULL << board::EncoderA) | (1ULL << board::EncoderB) | (1ULL << board::KnobSwitch) |
                        (1ULL << board::Button) | (1ULL << board::BootButton);
  config.mode = GPIO_MODE_INPUT;
  config.pull_up_en = GPIO_PULLUP_ENABLE;
  gpio_config(&config);
  gpio_install_isr_service(0);
  for (gpio_num_t pin : {board::EncoderA, board::EncoderB}) {
    gpio_set_intr_type(pin, GPIO_INTR_ANYEDGE);
    gpio_isr_handler_add(pin, encoderIsr, nullptr);
  }
}

int inputDriverEncoderSteps() { return steps; }

bool inputDriverDown(gpio_num_t button) { return gpio_get_level(button) == 0; }
