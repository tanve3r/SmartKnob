/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (REM) Remote Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Remote Driver source file
 */

#include "remote_driver.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "board_config.h"
#include "driver/rmt_rx.h"
#include "driver/rmt_tx.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "settings_store.h"

static constexpr int MaxSymbols = 128;
static constexpr int BlockSymbols = 48;  // the ESP32-C3 has one 48-symbol block per channel

struct Code {
  uint8_t medium;
  uint16_t count;
  rmt_symbol_word_t symbols[MaxSymbols];
};

struct Channel {
  rmt_channel_handle_t handle;
  QueueHandle_t received;
};

static rmt_channel_handle_t irTx, rfTx;
static Channel irRx, rfRx;
static rmt_encoder_handle_t copyEncoder;
static uint16_t learned = 0;

static bool IRAM_ATTR onReceived(rmt_channel_handle_t, const rmt_rx_done_event_data_t *event, void *queue) {
  BaseType_t woken = pdFALSE;
  const size_t count = event->num_symbols;
  xQueueSendFromISR(static_cast<QueueHandle_t>(queue), &count, &woken);
  return woken == pdTRUE;
}

static rmt_channel_handle_t makeTx(gpio_num_t pin) {
  rmt_tx_channel_config_t config = {};
  config.gpio_num = pin;
  config.clk_src = RMT_CLK_SRC_DEFAULT;
  config.resolution_hz = 1000000;  // 1 tick = 1 us
  config.mem_block_symbols = BlockSymbols;
  config.trans_queue_depth = 2;
  rmt_channel_handle_t channel = nullptr;
  ESP_ERROR_CHECK(rmt_new_tx_channel(&config, &channel));
  ESP_ERROR_CHECK(rmt_enable(channel));
  return channel;
}

static Channel makeRx(gpio_num_t pin, gpio_pull_mode_t pull) {
  Channel channel = {};
  channel.received = xQueueCreate(1, sizeof(size_t));
  rmt_rx_channel_config_t config = {};
  config.gpio_num = pin;
  config.clk_src = RMT_CLK_SRC_DEFAULT;
  config.resolution_hz = 1000000;
  config.mem_block_symbols = BlockSymbols;
  ESP_ERROR_CHECK(rmt_new_rx_channel(&config, &channel.handle));
  rmt_rx_event_callbacks_t callbacks = {};
  callbacks.on_recv_done = onReceived;
  ESP_ERROR_CHECK(rmt_rx_register_event_callbacks(channel.handle, &callbacks, channel.received));
  ESP_ERROR_CHECK(rmt_enable(channel.handle));
  gpio_set_pull_mode(pin, pull);
  return channel;
}

void remoteDriverInit() {
  irTx = makeTx(board::IrTx);
  rfTx = makeTx(board::RfTx);
  rmt_carrier_config_t carrier = {};
  carrier.frequency_hz = 38000;
  carrier.duty_cycle = 0.33f;
  ESP_ERROR_CHECK(rmt_apply_carrier(irTx, &carrier));
  irRx = makeRx(board::IrRx, GPIO_PULLUP_ONLY);
  rfRx = makeRx(board::RfRx, GPIO_PULLDOWN_ONLY);
  rmt_copy_encoder_config_t encoder = {};
  ESP_ERROR_CHECK(rmt_new_copy_encoder(&encoder, &copyEncoder));
  learned = settingsGet("mask", 0);
}

/// Waits for one frame; returns the number of symbols, or 0 on timeout.
static size_t capture(const Channel &channel, rmt_symbol_word_t *symbols, uint32_t gapNs, TickType_t wait) {
  rmt_receive_config_t config = {};
  config.signal_range_min_ns = 3000;  // the hardware glitch filter cannot go higher
  config.signal_range_max_ns = gapNs;
  xQueueReset(channel.received);
  if (rmt_receive(channel.handle, symbols, MaxSymbols * sizeof(rmt_symbol_word_t), &config) != ESP_OK) return 0;
  size_t count = 0;
  if (xQueueReceive(channel.received, &count, wait)) return count;
  // Cancel the pending receive so the next call can start a new one.
  rmt_disable(channel.handle);
  rmt_enable(channel.handle);
  return 0;
}

/// Radio receivers output noise, so require two near-identical frames.
static bool similar(const rmt_symbol_word_t *a, size_t na, const rmt_symbol_word_t *b, size_t nb) {
  if (na != nb) return false;
  auto close = [](uint32_t x, uint32_t y) { return (x > y ? x - y : y - x) <= (x + y) / 8 + 60; };
  for (size_t i = 0; i + 1 < na; i++) {
    if (!close(a[i].duration0, b[i].duration0) || !close(a[i].duration1, b[i].duration1)) return false;
  }
  return true;
}

static bool clean(const rmt_symbol_word_t *s, size_t n) {
  if (n < 12 || n >= MaxSymbols) return false;  // too short (noise, repeat code) or truncated
  for (size_t i = 0; i + 1 < n; i++) {
    if (s[i].duration0 < 100 || s[i].duration1 < 100) return false;
  }
  return true;
}

static void slot(uint8_t key, char *name) { snprintf(name, 8, "k%u", key); }

static size_t codeBytes(const Code &code) {
  return offsetof(Code, symbols) + code.count * sizeof(rmt_symbol_word_t);
}

bool remoteDriverLearn(uint8_t key, knob::Medium medium, uint32_t timeoutMs) {
  if (key >= knob::KeyCount) return false;
  const bool radio = medium == knob::Medium::Rf433;
  const Channel &channel = radio ? rfRx : irRx;

  static Code code;
  static rmt_symbol_word_t previous[MaxSymbols];
  size_t previousCount = 0;
  bool found = false;
  const TickType_t start = xTaskGetTickCount();
  const TickType_t limit = pdMS_TO_TICKS(timeoutMs);
  while (!found && xTaskGetTickCount() - start < limit) {
    const size_t n = capture(channel, code.symbols, radio ? 5000000 : 12000000,
                             limit - (xTaskGetTickCount() - start));
    if (!clean(code.symbols, n)) continue;
    if (radio && !similar(code.symbols, n, previous, previousCount)) {
      memcpy(previous, code.symbols, n * sizeof(rmt_symbol_word_t));
      previousCount = n;
      continue;
    }
    code.medium = static_cast<uint8_t>(medium);
    code.count = n;
    found = true;
  }
  if (!found) return false;

  // The IR receiver output is inverted: store "carrier on" as level 1.
  if (!radio) {
    for (size_t i = 0; i < code.count; i++) {
      code.symbols[i].level0 = !code.symbols[i].level0;
      code.symbols[i].level1 = !code.symbols[i].level1;
    }
  }
  // The final gap is reported as zero, which would end the transmission early.
  rmt_symbol_word_t &last = code.symbols[code.count - 1];
  if (last.duration1 == 0) {
    last.duration1 = radio ? 10000 : 1000;
    last.level1 = 0;
  }

  char name[8];
  slot(key, name);
  settingsSetBlob(name, &code, codeBytes(code));
  learned |= 1u << key;
  settingsSet("mask", learned);
  return true;
}

bool remoteDriverSend(uint8_t key) {
  if (key >= knob::KeyCount || !(learned & (1u << key))) return false;
  static Code code;
  code = {};
  char name[8];
  slot(key, name);
  if (!settingsGetBlob(name, &code, sizeof(code)) || !code.count || code.count > MaxSymbols) return false;

  const bool radio = code.medium == static_cast<uint8_t>(knob::Medium::Rf433);
  rmt_channel_handle_t tx = radio ? rfTx : irTx;
  rmt_transmit_config_t config = {};
  // Fixed-code radio receivers expect repeats; an IR power toggle must be sent only once.
  for (int i = 0; i < (radio ? 8 : 1); i++) {
    if (rmt_transmit(tx, copyEncoder, code.symbols, code.count * sizeof(rmt_symbol_word_t), &config) != ESP_OK) {
      return false;
    }
    rmt_tx_wait_all_done(tx, 500);
  }
  return true;
}

uint16_t remoteDriverLearnedMask() { return learned; }
