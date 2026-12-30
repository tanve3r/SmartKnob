/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (TRI) TRIAC Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    TRIAC Driver source file
 */

#include "triac_driver.h"

#include "board_config.h"
#include "driver/gptimer.h"
#include "esp_attr.h"
#include "esp_timer.h"

static gptimer_handle_t timer;
static volatile int level = 0;
static volatile bool gateOn = false;
static volatile uint32_t riseUs = 0, widthUs = 1000, offAfterUs = 0, crossings = 0;

static void IRAM_ATTR schedule(uint32_t delayUs) {
  uint64_t now = 0;
  gptimer_get_raw_count(timer, &now);
  gptimer_alarm_config_t alarm = {};
  alarm.alarm_count = now + delayUs;
  gptimer_set_alarm_action(timer, &alarm);
}

static bool IRAM_ATTR onAlarm(gptimer_handle_t, const gptimer_alarm_event_data_t *, void *) {
  if (!gateOn && level > 0 && level < 100) {
    gpio_set_level(board::Triac, 1);
    gateOn = true;
    schedule(offAfterUs);
  } else if (level < 100) {
    gpio_set_level(board::Triac, 0);
    gateOn = false;
  }
  return false;
}

// The H11AA1 output is high for a short time around each zero crossing.
static void IRAM_ATTR onZeroCross(void *) {
  const uint32_t now = static_cast<uint32_t>(esp_timer_get_time());
  if (gpio_get_level(board::ZeroCross)) {
    if (now - riseUs < 7000) return;  // noise
    riseUs = now;
    crossings = crossings + 1;
    if (level > 0 && level < 100) {
      // Fire 8.5 ms (slow) to 0.5 ms (fast) after the true zero; release before the next one.
      const uint32_t delay = 8500 - level * 80;
      offAfterUs = 9200 - delay;
      gpio_set_level(board::Triac, 0);
      gateOn = false;
      schedule(widthUs / 2 + delay);
    }
  } else if (now - riseUs < 4000) {
    widthUs = now - riseUs;
  }
}

void triacDriverInit() {
  gpio_reset_pin(board::Triac);
  gpio_set_level(board::Triac, 0);
  gpio_set_direction(board::Triac, GPIO_MODE_OUTPUT);

  gptimer_config_t config = {};
  config.clk_src = GPTIMER_CLK_SRC_DEFAULT;
  config.direction = GPTIMER_COUNT_UP;
  config.resolution_hz = 1000000;
  ESP_ERROR_CHECK(gptimer_new_timer(&config, &timer));
  gptimer_event_callbacks_t callbacks = {};
  callbacks.on_alarm = onAlarm;
  ESP_ERROR_CHECK(gptimer_register_event_callbacks(timer, &callbacks, nullptr));
  ESP_ERROR_CHECK(gptimer_enable(timer));
  ESP_ERROR_CHECK(gptimer_start(timer));

  gpio_reset_pin(board::ZeroCross);
  gpio_set_direction(board::ZeroCross, GPIO_MODE_INPUT);
  gpio_set_pull_mode(board::ZeroCross, GPIO_PULLUP_ONLY);
  gpio_set_intr_type(board::ZeroCross, GPIO_INTR_ANYEDGE);
  gpio_isr_handler_add(board::ZeroCross, onZeroCross, nullptr);
}

void triacDriverSet(int percent) {
  level = percent < 0 ? 0 : (percent > 100 ? 100 : percent);
  if (level == 0 || level == 100) {
    gateOn = false;
    gpio_set_level(board::Triac, level == 100);
  }
}

int triacDriverPercent() { return level; }
uint32_t triacDriverZeroCrossCount() { return crossings; }
