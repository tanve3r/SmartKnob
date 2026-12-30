/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (BUZ) Buzzer Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Buzzer Driver source file
 */

#include "buzzer_driver.h"

#include "board_config.h"
#include "driver/ledc.h"
#include "esp_timer.h"

// Channel and timer 0; M5GFX drives the backlight on channel 7.
static constexpr ledc_mode_t Mode = LEDC_LOW_SPEED_MODE;
static esp_timer_handle_t timer;
static volatile int remaining = 0;  // half-periods of beeping and silence left

static void sound(bool on) {
  ledc_set_duty(Mode, LEDC_CHANNEL_0, on ? 512 : 0);
  ledc_update_duty(Mode, LEDC_CHANNEL_0);
}

static void step(void *) {
  const int left = remaining - 1;
  remaining = left;
  if (left <= 0) {
    esp_timer_stop(timer);
    sound(false);
    return;
  }
  sound(left % 2);
}

void buzzerDriverInit() {
  ledc_timer_config_t config = {};
  config.speed_mode = Mode;
  config.duty_resolution = LEDC_TIMER_10_BIT;
  config.timer_num = LEDC_TIMER_0;
  config.freq_hz = 2200;
  config.clk_cfg = LEDC_AUTO_CLK;
  ESP_ERROR_CHECK(ledc_timer_config(&config));
  ledc_channel_config_t channel = {};
  channel.gpio_num = board::Buzzer;
  channel.speed_mode = Mode;
  channel.channel = LEDC_CHANNEL_0;
  channel.timer_sel = LEDC_TIMER_0;
  ESP_ERROR_CHECK(ledc_channel_config(&channel));
  esp_timer_create_args_t args = {};
  args.callback = step;
  args.name = "beep";
  ESP_ERROR_CHECK(esp_timer_create(&args, &timer));
}

void buzzerDriverBeep(int hz, int times) {
  esp_timer_stop(timer);
  ledc_set_freq(Mode, LEDC_TIMER_0, hz);
  remaining = times * 2 - 1;
  sound(true);
  esp_timer_start_periodic(timer, 180000);
}
