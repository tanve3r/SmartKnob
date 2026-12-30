/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (ENC) Encoder Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Encoder Driver source file
 */

#include "encoder_driver.h"

#include <initializer_list>
#include "board_config.h"
#include "driver/pulse_cnt.h"

static constexpr int Limit = 1000;
static pcnt_unit_handle_t unit;

static void channel(gpio_num_t edge, gpio_num_t level, pcnt_channel_edge_action_t rise,
                    pcnt_channel_edge_action_t fall) {
  pcnt_chan_config_t config = {};
  config.edge_gpio_num = edge;
  config.level_gpio_num = level;
  pcnt_channel_handle_t handle;
  ESP_ERROR_CHECK(pcnt_new_channel(unit, &config, &handle));
  ESP_ERROR_CHECK(pcnt_channel_set_edge_action(handle, rise, fall));
  ESP_ERROR_CHECK(pcnt_channel_set_level_action(handle, PCNT_CHANNEL_LEVEL_ACTION_INVERSE,
                                                PCNT_CHANNEL_LEVEL_ACTION_KEEP));
}

void encoderDriverInit() {
  pcnt_unit_config_t config = {};
  config.high_limit = Limit;
  config.low_limit = -Limit;
  config.flags.accum_count = true;  // keep counting past the limits
  ESP_ERROR_CHECK(pcnt_new_unit(&config, &unit));
  pcnt_glitch_filter_config_t filter = {};
  filter.max_glitch_ns = 1000;
  ESP_ERROR_CHECK(pcnt_unit_set_glitch_filter(unit, &filter));
  // Same counting direction as the M5Dial library.
  channel(board::EncoderA, board::EncoderB, PCNT_CHANNEL_EDGE_ACTION_DECREASE, PCNT_CHANNEL_EDGE_ACTION_INCREASE);
  channel(board::EncoderB, board::EncoderA, PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_DECREASE);
  ESP_ERROR_CHECK(pcnt_unit_add_watch_point(unit, Limit));
  ESP_ERROR_CHECK(pcnt_unit_add_watch_point(unit, -Limit));
  for (gpio_num_t pin : {board::EncoderA, board::EncoderB}) gpio_set_pull_mode(pin, GPIO_PULLUP_ONLY);
  // GPIO 42 starts as a JTAG pin: gpio_config() also switches it to a plain GPIO.
  gpio_config_t button = {};
  button.pin_bit_mask = 1ULL << board::Button;
  button.mode = GPIO_MODE_INPUT;
  button.pull_up_en = GPIO_PULLUP_ENABLE;
  ESP_ERROR_CHECK(gpio_config(&button));
  ESP_ERROR_CHECK(pcnt_unit_enable(unit));
  ESP_ERROR_CHECK(pcnt_unit_clear_count(unit));
  ESP_ERROR_CHECK(pcnt_unit_start(unit));
}

int encoderDriverCount() {
  int count = 0;
  pcnt_unit_get_count(unit, &count);
  return count;
}

bool encoderDriverPressed() { return gpio_get_level(board::Button) == 0; }
